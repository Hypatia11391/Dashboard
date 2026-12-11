#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <format>
#include <span>

#include <imgui/imgui.h>
#include <implot/implot.h>
#include <networktables/NetworkTableValue.h>
#include <raylib.h>
#include <raymath.h>
#include <rlImGui/rlImGui.h>

#ifdef PI
#undef PI
#endif

#include "src/constants.hpp"
#include "src/renderer.hpp"

#define COL32_TO_RAY_COLOR(col)                      \
    (Color)                                          \
    {                                                \
        .r = (unsigned char) (((col)) & 0xFF),       \
        .g = (unsigned char) (((col) >> 8) & 0xFF),  \
        .b = (unsigned char) (((col) >> 16) & 0xFF), \
        .a = (unsigned char) ((col >> 24) & 0xFF)    \
    }

#define VEC2_TO_IMVEC2(vec2) ImVec2((vec2).x, (vec2).y)
#define IMVEC2_TO_VEC2(imvec2) Vec2((imvec2).x, (imvec2).y)

#define VEC3_TO_VECTOR3(vec3) Vector3(vec3.x, vec3.y, vec3.z)

struct RenderTarget
{
    public:
        RenderTexture2D tex;
        Camera3D cam{};

        RenderTarget()
        {
            cam.position   = {0.0f, 0.0f, 0.0f};
            cam.target     = {1.0f, 0.0f, 0.0f};
            cam.up         = {0.0f, 1.0f, 0.0f};
            cam.fovy       = 60.0f;
            cam.projection = CAMERA_PERSPECTIVE;
        }
};

Renderer::Renderer(bool isWindowed)
{
    SetTraceLogLevel(LOG_WARNING);
    
    auto flags = FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_BORDERLESS_WINDOWED_MODE;
    if (isWindowed) {
        //flags |= FLAG_WINDOW_RESIZABLE;
        SetConfigFlags(flags);
        
        InitWindow(10, 10, "Renderer");  // small size to ensure it doesnt become fullscreen
        int monitor = GetCurrentMonitor();
        SetWindowSize(static_cast<int>(0.8f*static_cast<float>(GetMonitorWidth(monitor))), static_cast<int>(0.8f*static_cast<float>(GetMonitorHeight(monitor))));  // now GetMonitor*() will return good values after InitWindow() is called, making it 80% of screen size
    }
    else {
        flags |= FLAG_FULLSCREEN_MODE;
        SetConfigFlags(flags);
        
        InitWindow(0, 0, "Renderer");  // 0,0 will make it fullscreen
    }
    
    // Pick the default font explicitly. rlImGui's own AddFontDefault() call trips an ImGui >= 1.92.6
    // sanity check (the bitmap/vector heuristic depends on style.FontSizeBase, which changes on frame 1).
    // The vector font also scales cleanly with the GUI scale setting.
    rlImGuiSetLoadFontsCallback([]()
                                {
                                    // Explicit size is required: rlImGui merges FontAwesome into this font afterwards,
                                    // and ImGui refuses to merge into a font with an implicit reference size.
                                    ImFontConfig cfg;
                                    cfg.SizePixels = 13.0f;
                                    ImGui::GetIO().Fonts->AddFontDefaultVector(&cfg);
                                });

    rlImGuiSetup(true);

    ImPlot::CreateContext();
}

Renderer::~Renderer()
{
    for (auto& [id, img] : images)
    {
        UnloadTexture(img);
    }
    images.clear();

    for (auto& [id, renderTarget] : renderTargets)
    {
        UnloadRenderTexture(renderTarget.tex);
    }
    renderTargets.clear();

    for (auto& [id, model] : models)
    {
        UnloadModel(model);
    }
    models.clear();
}

void Renderer::beginDrawing()
{
    BeginDrawing();

    rlImGuiBegin();
}

void Renderer::endDrawing()
{
    rlImGuiEnd();

    EndDrawing();
}

bool Renderer::shouldClose()
{
    return WindowShouldClose();
}

void Renderer::beginWindow(const char* label)
{
    ImGui::Begin(label);

    curDrawList = ImGui::GetWindowDrawList();
}

void Renderer::endWindow()
{
    ImGui::End();
}

void Renderer::clearBackground()
{
    ClearBackground({25, 25, 25, 255});
}

void Renderer::drawText(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);

    ImGui::TextV(fmt, args);

    va_end(args);
}

void Renderer::drawRotatedRect(Vec2 center, Vec2 size, float rot, Col32 col)
{
    float rad = rot * Consts::PI / 180.0f;
    float c   = std::cos(rad);
    float s   = std::sin(rad);

    float hx = size.x / 2.0f;
    float hy = size.y / 2.0f;

    float dx1 = -hx * c - (-hy) * s;
    float dy1 = -hx * s + (-hy) * c;

    float dx2 = hx * c - (-hy) * s;
    float dy2 = hx * s + (-hy) * c;

    float dx3 = hx * c - hy * s;
    float dy3 = hx * s + hy * c;

    float dx4 = -hx * c - hy * s;
    float dy4 = -hx * s + hy * c;

    ImVec2 p1 = {center.x + dx1, center.y + dy1};
    ImVec2 p2 = {center.x + dx2, center.y + dy2};
    ImVec2 p3 = {center.x + dx3, center.y + dy3};
    ImVec2 p4 = {center.x + dx4, center.y + dy4};

    curDrawList->AddQuad(p1, p2, p3, p4, col);
}

void Renderer::drawCompass(const char* label, float angleRadians, float radius)
{
    ImGui::BeginGroup();
    ImGui::Text("%s", label);

    ImVec2 center = ImGui::GetCursorScreenPos();

    center.x += radius;
    center.y += radius;

    ImGui::Dummy(ImVec2(radius * 2.0f, radius * 2.0f));

    ImU32 colorNorth = ImGui::GetColorU32(ImVec4(1.0f, 0.2f, 0.2f, 1.0f));

    curDrawList->AddCircleFilled(center, radius, IM_COL32(25, 40, 60, 255), 64);

    float angleOffset = angleRadians;
    float cosA        = std::cos(angleOffset);
    float sinA        = std::sin(angleOffset);

    ImVec2 needleTip(center.x + cosA * radius * 0.85f, center.y + sinA * radius * 0.85f);

    ImVec2 needleTail(center.x - cosA * radius * 0.85f, center.y - sinA * radius * 0.85f);

    float perpCos = std::cos(angleOffset + (3.14159265f / 2.0f));
    float perpSin = std::sin(angleOffset + (3.14159265f / 2.0f));
    ImVec2 needleLeft(center.x + perpCos * radius * 0.2f, center.y + perpSin * radius * 0.2f);
    ImVec2 needleRight(center.x - perpCos * radius * 0.2f, center.y - perpSin * radius * 0.2f);

    curDrawList->AddTriangleFilled(needleRight, needleLeft, needleTip, colorNorth);

    curDrawList->AddLine({center.x - radius, center.y},
                         {center.x + 10 - radius, center.y},
                         colorNorth,
                         2);
    curDrawList->AddLine({center.x + radius, center.y},
                         {center.x - 10 + radius, center.y},
                         colorNorth,
                         2);
    curDrawList->AddLine({center.x, center.y - radius},
                         {center.x, center.y + 10 - radius},
                         colorNorth,
                         2);
    curDrawList->AddLine({center.x, center.y + radius},
                         {center.x, center.y - 10 + radius},
                         colorNorth,
                         2);

    float degrees = angleRadians * (180.0f / 3.14159265f);
    if (degrees < 0.0f)
        degrees += 360.0f;

    ImGui::EndGroup();
}

void Renderer::drawVectorArrow(Vec2 start, Vec2 end, Col32 color, float thickness, float arrowheadSize)
{
    curDrawList->AddLine(VEC2_TO_IMVEC2(start), VEC2_TO_IMVEC2(end), color, thickness);

    float dx     = end.x - start.x;
    float dy     = end.y - start.y;
    float length = sqrtf(dx * dx + dy * dy);

    if (length == 0.0f) return;

    dx /= length;
    dy /= length;

    ImVec2 arrowBase = ImVec2(end.x - dx * arrowheadSize, end.y - dy * arrowheadSize);

    float px = -dy * (arrowheadSize * 0.5f);
    float py = dx * (arrowheadSize * 0.5f);

    ImVec2 wingLeft  = ImVec2(arrowBase.x + px, arrowBase.y + py);
    ImVec2 wingRight = ImVec2(arrowBase.x - px, arrowBase.y - py);

    curDrawList->AddTriangleFilled(VEC2_TO_IMVEC2(end), wingLeft, wingRight, color);
}

std::string span_to_string(std::span<const int> s)
{
    if (s.empty()) return "";

    std::string result = std::format("[{}", s[0]);
    for (size_t i = 1; i < s.size(); ++i)
    {
        result += std::format(", {}", s[i]);
    }
    result += "]";

    return result;
}

std::string span_to_string(std::span<const double> s)
{
    if (s.empty()) return "";

    std::string result = std::format("[{}", s[0]);
    for (size_t i = 1; i < s.size(); ++i)
    {
        result += std::format(", {}", s[i]);
    }
    result += "]";

    return result;
}

std::string span_to_string(std::span<const std::string> s)
{
    if (s.empty()) return "";

    std::string result = std::format("[{}", s[0]);
    for (size_t i = 1; i < s.size(); ++i)
    {
        result += std::format(", {}", s[i]);
    }
    result += "]";

    return result;
}

void Renderer::drawGeneric(const std::string& name, const nt::Value& value)
{
    if (value.IsBoolean())
    {
        ImGui::TextUnformatted(std::format("{}: {}", name, value.GetBoolean()).c_str());
    }
    else if (value.IsDouble())
    {
        ImGui::TextUnformatted(std::format("{}: {}", name, value.GetDouble()).c_str());
    }
    else if (value.IsString())
    {
        ImGui::TextUnformatted(std::format("{}: {}", name, value.GetString()).c_str());
    }
    else if (value.IsBooleanArray())
    {
        ImGui::TextUnformatted(std::format("{}: {}", name, span_to_string(value.GetBooleanArray())).c_str());
    }
    else if (value.IsDoubleArray())
    {
        ImGui::TextUnformatted(std::format("{}: {}", name, span_to_string(value.GetDoubleArray())).c_str());
    }
    else if (value.IsStringArray())
    {
        ImGui::TextUnformatted(std::format("{}: {}", name, span_to_string(value.GetStringArray())).c_str());
    }
}

void Renderer::drawPolyLine(const Vec2* points, int num_points, Col32 col, float thickness)
{
    curDrawList->AddPolyline((ImVec2*) points, num_points, col, ImDrawFlags_None, thickness);
}

void Renderer::drawImage(ImageId id, const Vec2& min, const Vec2& max, const Vec2& uvMin, const Vec2& uvMax)
{
    auto it = images.find(id);
    if (it == images.end())
    {
        return;
    }

    ImTextureID texId = (ImTextureID) (uintptr_t) it->second.id;

    curDrawList->AddImage(texId, VEC2_TO_IMVEC2(min), VEC2_TO_IMVEC2(max), VEC2_TO_IMVEC2(uvMin), VEC2_TO_IMVEC2(uvMax));
}

bool Renderer::drawButton(const char* label)
{
    return ImGui::Button(label);
}

void Renderer::drawCheckBox(const char* label, bool& state)
{
    ImGui::Checkbox(label, &state);
}

bool Renderer::drawSelectable(const char* label, bool selected)
{
    return ImGui::Selectable(label, selected);
}

bool Renderer::drawSliderI(const char* label, int* x, int min, int max, const char* format)
{
    return ImGui::SliderInt(label, x, min, max);
}

bool Renderer::drawSliderF(const char* label, float* x, float min, float max, const char* format)
{
    return ImGui::SliderFloat(label, x, min, max);
}

bool Renderer::drawInputI(const char* label, int* x, int step, int stepFast, const char* format)
{
    static_assert(sizeof(int) == sizeof(ImS32), "ImGuiDataType_S32 requires 32-bit int");

    return ImGui::InputScalar(label, ImGuiDataType_S32, x, &step, &stepFast, format);
}

bool Renderer::drawInputF(const char* label, float* x, float step, float stepFast, const char* format)
{
    return ImGui::InputFloat(label, x, step, stepFast, format);
}

bool Renderer::inputText(const char* label, char* buf, std::size_t bufSize, const char* hint)
{
    return ImGui::InputTextWithHint(label, hint, buf, bufSize);
}

void Renderer::drawSearch(std::vector<std::string> options, std::string label, char* searchBuf, size_t bufLen, std::function<void(std::string)> fn)
{
    ImGui::Text("%s", label.c_str());

    if (ImGui::InputTextWithHint("##xx",
                                 "Type to filter...",
                                 searchBuf,
                                 bufLen))
    {
    }

    ImGui::Separator();

    ImGuiTextFilter filter(searchBuf);

    int found = 0;

    for (std::size_t i = 0; i < options.size(); i++)
    {
        const auto& option = options[i];

        if (filter.PassFilter(option.c_str()))
        {
            if (++found > 5)
            {
                break;
            }

            if (ImGui::Selectable(option.c_str()))
            {
                fn(option);
            }
        }
    }
}

void Renderer::drawRenderTarget(RenderTargetId id)
{
    auto it = renderTargets.find(id);
    if (it == renderTargets.end())
    {
        return;
    }

    const RenderTarget& renderTarget = it->second;

    rlImGuiImageRenderTexture(&renderTarget.tex);
}

void Renderer::beginRenderTarget(RenderTargetId id)
{
    auto it = renderTargets.find(id);
    if (it == renderTargets.end())
    {
        return;
    }

    const RenderTarget& renderTarget = it->second;

    BeginTextureMode(renderTarget.tex);
}

void Renderer::endRenderTarget()
{
    EndTextureMode();
}

void Renderer::begin3dMode(RenderTargetId id)
{
    auto it = renderTargets.find(id);
    if (it == renderTargets.end())
    {
        return;
    }

    const RenderTarget& renderTarget = it->second;

    BeginMode3D(renderTarget.cam);
}

void Renderer::end3dMode()
{
    EndMode3D();
}

void Renderer::clearBackground(Col32 col)
{
    ClearBackground(COL32_TO_RAY_COLOR(col));
}

void Renderer::drawLine(Vec3 p1, Vec3 p2, Col32 col)
{
    DrawLine3D(VEC3_TO_VECTOR3(p1), VEC3_TO_VECTOR3(p2), COL32_TO_RAY_COLOR(col));
}

void Renderer::drawCube(Vec3 pos, Vec3 size, Col32 col)
{
    DrawCubeV(VEC3_TO_VECTOR3(pos), VEC3_TO_VECTOR3(size), COL32_TO_RAY_COLOR(col));
}

void Renderer::drawCubeWires(Vec3 pos, Vec3 size, Col32 col)
{
    DrawCubeWiresV(VEC3_TO_VECTOR3(pos), VEC3_TO_VECTOR3(size), COL32_TO_RAY_COLOR(col));
}

void Renderer::drawSphere(Vec3 pos, float radius, Col32 col)
{
    DrawSphere(VEC3_TO_VECTOR3(pos), radius, COL32_TO_RAY_COLOR(col));
}

void Renderer::drawSphereWires(Vec3 pos, float radius, int rings, int slices, Col32 col)
{
    DrawSphereWires(VEC3_TO_VECTOR3(pos), radius, rings, slices, COL32_TO_RAY_COLOR(col));
}

bool Renderer::beginDropDown(const char* label, const char* preview)
{
    return ImGui::BeginCombo(label, preview);
}

ModelId Renderer::loadModel(const char* filename)
{
    Model model = LoadModel(filename);

    ModelId id = nextImgId++;
    models[id] = model;

    return id;
}

void Renderer::drawModel(ModelId id, Vec3 pos, float scale, Col32 tint)
{
    auto it = models.find(id);
    if (it == models.end())
    {
        return;
    }

    const Model& model = it->second;

    DrawModel(model, VEC3_TO_VECTOR3(pos), scale, COL32_TO_RAY_COLOR(tint));
}

void Renderer::endDropDown()
{
    ImGui::EndCombo();
}

bool Renderer::beginPlot(const char* label, const Vec2& size)
{
    return ImPlot::BeginPlot(label, VEC2_TO_IMVEC2(size));
}

void Renderer::endPlot()
{
    ImPlot::EndPlot();
}

void Renderer::setupPlotAxis(PlotAxes axis, const char* label, PlotAxisFlags flags)
{
    ImPlot::SetupAxis((ImAxis) axis, label, (ImPlotAxisFlags) flags);
}

void Renderer::plotLine(const char* label, const double* xs, const double* ys, int count)
{
    ImPlot::PlotLine(label, xs, ys, count);
}

void Renderer::beginDisabled(bool disabled)
{
    ImGui::BeginDisabled(disabled);
}

void Renderer::endDisabled()
{
    ImGui::EndDisabled();
}

void Renderer::setItemDefaultFocus()
{
    ImGui::SetItemDefaultFocus();
}

void Renderer::drawSeparator()
{
    ImGui::Separator();
}

void Renderer::reserveSpace(Vec2 space)
{
    ImGui::Dummy(VEC2_TO_IMVEC2(space));
}

void Renderer::pushStyleColor(StyleColors idx, Col32 col)
{
    ImGui::PushStyleColor((ImGuiCol) idx, col);
}

void Renderer::popStyleColor(int count)
{
    ImGui::PopStyleColor(count);
}

void Renderer::pushId(int id)
{
    ImGui::PushID(id);
}

void Renderer::popId()
{
    ImGui::PopID();
}

Vec2 Renderer::getTopLeft()
{
    return IMVEC2_TO_VEC2(ImGui::GetCursorScreenPos());
}

ImageId Renderer::loadImage(const char* filename)
{
    Texture2D tex = LoadTexture(filename);

    ImageId id = nextImgId++;
    images[id] = tex;
    return id;
}

void Renderer::setGuiConfig(const GuiConfig& newConfig)
{
    config = newConfig;

    updateGuiScale();
}

RenderTargetId Renderer::createRenderTarget(int width, int height)
{
    RenderTarget renderTarget{};
    renderTarget.tex = LoadRenderTexture(width, height);

    RenderTargetId id = nextImgId++;
    renderTargets[id] = renderTarget;

    return id;
}

void Renderer::updateGuiScale()
{
    float scaleFactor = config.guiScale;

    ImGui::GetStyle() = ImGuiStyle();
    ImGui::StyleColorsDark();

    ImGuiStyle& style  = ImGui::GetStyle();
    style.FontSizeBase = ImGuiStyle().FontSizeBase;
    style.FontScaleDpi = scaleFactor;
    style.ScaleAllSizes(scaleFactor);

    ImGuiIO& io        = ImGui::GetIO();
    ImFont* customFont = io.Fonts->AddFontFromFileTTF(Consts::fontPath.data(), ImGuiStyle().FontSizeBase);
}
