#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

struct Vec2
{
    public:
        float x, y;
        constexpr inline Vec2() : x(0.0f), y(0.0f) {}
        constexpr inline Vec2(float x, float y) : x(x), y(y) {}
};

struct Vec3
{
    public:
        float x, y, z;
        constexpr inline Vec3() : x(0.0f), y(0.0f), z(0.0f) {}
        constexpr inline Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
};

typedef uint32_t Col32;
#define COL32(R, G, B, A) (((Col32) (A) << 24) | ((Col32) (B) << 16) | ((Col32) (G) << 8) | ((Col32) (R) << 0))

enum class StyleColors
{
    Text,
    TextDisabled,
    WindowBg, // Background of normal windows
    ChildBg,  // Background of child windows
    PopupBg,  // Background of popups, menus, tooltips windows
    Border,
    BorderShadow,
    FrameBg, // Background of checkbox, radio button, plot, slider, text input
    FrameBgHovered,
    FrameBgActive,
    TitleBg,          // Title bar
    TitleBgActive,    // Title bar when focused
    TitleBgCollapsed, // Title bar when collapsed
    MenuBarBg,
    ScrollbarBg,
    ScrollbarGrab,
    ScrollbarGrabHovered,
    ScrollbarGrabActive,
    CheckMark,          // Checkbox tick and RadioButton circle
    CheckboxSelectedBg, // Checkbox background when Selected, otherwise use FrameBg
    SliderGrab,
    SliderGrabActive,
    Button,
    ButtonHovered,
    ButtonActive,
    Header, // Header* colors are used for CollapsingHeader, TreeNode, Selectable, MenuItem
    HeaderHovered,
    HeaderActive,
    Separator,
    SeparatorHovered,
    SeparatorActive,
    ResizeGrip, // Resize grip in lower-right and lower-left corners of windows.
    ResizeGripHovered,
    ResizeGripActive,
    InputTextCursor,           // InputText cursor/caret
    TabHovered,                // Tab background, when hovered
    Tab,                       // Tab background, when tab-bar is focused & tab is unselected
    TabSelected,               // Tab background, when tab-bar is focused & tab is selected
    TabSelectedOverline,       // Tab horizontal overline, when tab-bar is focused & tab is selected
    TabDimmed,                 // Tab background, when tab-bar is unfocused & tab is unselected
    TabDimmedSelected,         // Tab background, when tab-bar is unfocused & tab is selected
    TabDimmedSelectedOverline, //..horizontal overline, when tab-bar is unfocused & tab is selected
    PlotLines,
    PlotLinesHovered,
    PlotHistogram,
    PlotHistogramHovered,
    TableHeaderBg,         // Table header background
    TableBorderStrong,     // Table outer and header borders (prefer using Alpha=1.0 here)
    TableBorderLight,      // Table inner borders (prefer using Alpha=1.0 here)
    TableRowBg,            // Table row background (even rows)
    TableRowBgAlt,         // Table row background (odd rows)
    TextLink,              // Hyperlink color
    TextSelectedBg,        // Selected text inside an InputText
    TreeLines,             // Tree node hierarchy outlines when using ImGuiTreeNodeFlags_DrawLines
    DragDropTarget,        // Rectangle border highlighting a drop target
    DragDropTargetBg,      // Rectangle background highlighting a drop target
    UnsavedMarker,         // Unsaved Document marker (in window title and tabs)
    NavCursor,             // Color of keyboard/gamepad navigation cursor/rectangle, when visible
    NavWindowingHighlight, // Highlight window when using Ctrl+Tab
    NavWindowingDimBg,     // Darken/colorize entire screen behind the Ctrl+Tab window list, when active
    ModalWindowDimBg,      // Darken/colorize entire screen behind a modal window, when one is active
    COUNT,
};

enum class PlotAxes
{
    X1 = 0, // enabled by default
    X2,     // disabled by default
    X3,     // disabled by default
    Y1,     // enabled by default
    Y2,     // disabled by default
    Y3,     // disabled by default
    COUNT
};

enum class PlotAxisFlags
{
    None          = 0,       // default
    NoLabel       = 1 << 0,  // the axis label will not be displayed (axis labels are also hidden if the supplied string name is nullptr)
    NoGridLines   = 1 << 1,  // no grid lines will be displayed
    NoTickMarks   = 1 << 2,  // no tick marks will be displayed
    NoTickLabels  = 1 << 3,  // no text labels will be displayed
    NoInitialFit  = 1 << 4,  // axis will not be initially fit to data extents on the first rendered frame
    NoMenus       = 1 << 5,  // the user will not be able to open context menus with right-click
    NoSideSwitch  = 1 << 6,  // the user will not be able to switch the axis side by dragging it
    NoHighlight   = 1 << 7,  // the axis will not have its background highlighted when hovered or held
    Opposite      = 1 << 8,  // axis ticks and labels will be rendered on the conventionally opposite side (i.e, right or top)
    Foreground    = 1 << 9,  // grid lines will be displayed in the foreground (i.e. on top of data) instead of the background
    Invert        = 1 << 10, // the axis will be inverted
    AutoFit       = 1 << 11, // axis will be auto-fitting to data extents
    RangeFit      = 1 << 12, // axis will only fit points if the point is in the visible range of the **orthogonal** axis
    PanStretch    = 1 << 13, // panning in a locked or constrained state will cause the axis to stretch if possible
    LockMin       = 1 << 14, // the axis minimum value will be locked when panning/zooming
    LockMax       = 1 << 15, // the axis maximum value will be locked when panning/zooming
    Lock          = LockMin | LockMax,
    NoDecorations = NoLabel | NoGridLines | NoTickMarks | NoTickLabels,
    AuxDefault    = NoGridLines | Opposite
};

constexpr PlotAxisFlags operator|(PlotAxisFlags lhs, PlotAxisFlags rhs) noexcept
{
    using Underlying = std::underlying_type_t<PlotAxisFlags>;
    return static_cast<PlotAxisFlags>(static_cast<Underlying>(lhs) | static_cast<Underlying>(rhs));
}

constexpr PlotAxisFlags& operator|=(PlotAxisFlags& lhs, PlotAxisFlags rhs) noexcept
{
    lhs = lhs | rhs;
    return lhs;
}

namespace nt
{
class Value;
}

class ImDrawList;

struct Texture;
typedef struct Texture Texture2D;

struct RenderTexture;
typedef struct RenderTexture RenderTexture2D;

struct Model;

struct GuiConfig
{
    public:
        float guiScale = 1;
};

typedef uint16_t ImageId;
typedef uint16_t RenderTargetId;
typedef uint16_t ModelId;

struct RenderTarget;

class Renderer
{
    public:
        Renderer(bool isWindowed);
        ~Renderer();

        void beginDrawing();
        void endDrawing();

        bool shouldClose();

        void beginWindow(const char* label);
        void endWindow();

        void clearBackground();

        void drawText(const char* fmt, ...);
        void drawRotatedRect(Vec2 center, Vec2 size, float rot, Col32 col);
        void drawCompass(const char* label, float angleRadians, float radius);
        void drawVectorArrow(Vec2 start, Vec2 end, Col32 color, float thickness, float arrowheadSize);
        void drawGeneric(const std::string& name, const nt::Value& value);
        void drawPolyLine(const Vec2* points, int num_points, Col32 col, float thickness = 2.0);
        void drawImage(ImageId id, const Vec2& min, const Vec2& max, const Vec2& uvMin = Vec2(0, 0), const Vec2& uvMax = Vec2(1, 1));

        bool drawButton(const char* label);
        void drawCheckBox(const char* label, bool& state);
        bool drawSelectable(const char* label, bool selected);
        bool drawSliderI(const char* label, int* x, int min, int max, const char* format = "%03d");
        bool drawSliderF(const char* label, float* x, float min, float max, const char* format = "%.3f");
        bool drawInputI(const char* label, int* x, int step = 0, int stepFast = 0, const char* format = "%03d");
        bool drawInputF(const char* label, float* x, float step = 0.0, float stepFast = 0.0, const char* format = "%.3f");
        bool inputText(const char* label, char* buf, std::size_t bufSize, const char* hint = nullptr);
        void drawSearch(std::vector<std::string> options, std::string label, char* searchBuf, size_t bufLen, std::function<void(std::string)> fn);

        void drawRenderTarget(RenderTargetId id);

        void beginRenderTarget(RenderTargetId id);
        void endRenderTarget();

        void begin3dMode(RenderTargetId id);
        void end3dMode();

        void clearBackground(Col32 col);
        void drawLine(Vec3 p1, Vec3 p2, Col32 col);
        void drawCube(Vec3 pos, Vec3 size, Col32 col);
        void drawCubeWires(Vec3 pos, Vec3 size, Col32 col);
        void drawSphere(Vec3 pos, float radius, Col32 col);
        void drawSphereWires(Vec3 pos, float radius, int rings, int slices, Col32 col);
        void drawPlane(Vec3 centerPos, Vec2 size, Col32 col);

        ModelId loadModel(const char* filename);

        void drawModel(ModelId id, Vec3 pos, float scale, Col32 tint);

        bool beginDropDown(const char* label, const char* preview);
        void endDropDown();

        // For x or y in the size, negitive is fill all space, zero falls back to default and positive behaves as normal
        bool beginPlot(const char* label, const Vec2& size = Vec2(-1, 0));
        void endPlot();
        void setupPlotAxis(PlotAxes axis, const char* label, PlotAxisFlags flags = PlotAxisFlags::None);
        void plotLine(const char* label, const double* xs, const double* ys, int count);

        void beginDisabled(bool disabled = true);
        void endDisabled();

        void setItemDefaultFocus();

        void drawSeparator();
        void reserveSpace(Vec2 space);

        void pushStyleColor(StyleColors idx, Col32 col);
        void popStyleColor(int count = 1);

        void pushId(int id);
        void popId();

        Vec2 getTopLeft();

        ImageId loadImage(const char* filename);

        RenderTargetId createRenderTarget(int width, int height);

        void setGuiConfig(const GuiConfig& newConfig);

    private:
        void updateGuiScale();

    private:
        ImDrawList* curDrawList;

        std::unordered_map<ImageId, Texture2D> images;
        ImageId nextImgId = 0;

        std::unordered_map<RenderTargetId, RenderTarget> renderTargets;
        RenderTargetId nextRenderTargetId = 0;

        std::unordered_map<ModelId, Model> models;
        ModelId modelId = 0;

        GuiConfig config;
};
