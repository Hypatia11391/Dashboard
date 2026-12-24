#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>

#include "networktables/Topic.h"
#include "src/networking-server.hpp"
#include "src/networking-values.hpp"
#include "src/recording-manager.hpp"

#include <frc/geometry/Pose2d.h>
#include <networktables/DoubleArrayTopic.h>
#include <networktables/DoubleTopic.h>
#include <networktables/GenericEntry.h>
#include <networktables/NetworkTable.h>
#include <networktables/NetworkTableInstance.h>
#include <networktables/StringTopic.h>
#include <wpi/json.h>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

#include "src/constants.hpp"
#include "src/dashboard.hpp"
#include "src/renderer.hpp"

Dashboard::Dashboard(const DashboardCreateInfo& createInfo) : createInfo(createInfo)
{
}

void Dashboard::run()
{
    init();
    mainLoop();
    cleanUp();
}

void Dashboard::init()
{
    NetworkingServerCreateInfo networkServerInfo{};
    networkServerInfo.isSimulation = createInfo.isSimulation;

    networkingServer = std::make_shared<NetworkingServer>(networkServerInfo);

    recordingManager = std::make_shared<RecordingManager>("output.jsonl");

    renderer = std::make_shared<Renderer>(createInfo.isWindowed);

    fieldImg = renderer->loadImage("field26.png");

    std::chrono::duration<double, std::milli> currentTime(nt::Now());

    startTime = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime);

    loadConfigFile();

    fieldRenderTarget = renderer->createRenderTarget(400, 400);
}

void Dashboard::mainLoop()
{
    while (!renderer->shouldClose())
    {
        Values values = networkingServer->getValues();

        SetValues setValues{};
        setValues.selectedAuto = selectedAuto;
        // setValues.kp           = kp;
        // setValues.ki           = ki;
        // setValues.kd           = kd;

        networkingServer->setPubs(setValues);

        if (values.isAuto)
        {
            autoData.append(values.robotPose, values.robotVelocity, values.robotTargetVelocity, values.msTime - startTime);
        }

        applyPendingGuiChange();

        render(values);
    }
}

void Dashboard::render(const Values& values)
{
    renderer->beginDrawing();

    renderer->clearBackground();

    drawWindows(values);

    renderer->endDrawing();
}

void Dashboard::drawWindows(const Values& values)
{
    drawTelemetryWindow(values);
    drawAutosWindow(values);
    drawMiscWindow(values);
    drawPlotsWindow(values);
    drawRecordingWindow(values);
    drawCustomViewerWindow(values);
    drawConfigWindow();
    drawMotorControlTuning(values);

    // renderer->beginRenderTarget(fieldRenderTarget);
    // renderer->begin3dMode(fieldRenderTarget);

    // renderer->clearBackground(COL32(255, 255, 255, 255));
    // renderer->drawCube({3.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, COL32(0, 0, 0, 255));
    // renderer->drawSphere({3.0f, 1.0f, 0.0f}, 1.0f, COL32(0, 0, 0, 255));
    // renderer->drawSphereWires({3.0f, 1.0f, 0.0f}, 1.0f, 16, 16, COL32(255, 0, 0, 255));

    // renderer->end3dMode();
    // renderer->endRenderTarget();

    // renderer->beginWindow("Field");

    // renderer->drawRenderTarget(fieldRenderTarget);

    // renderer->endWindow();
}

void Dashboard::drawTelemetryWindow(const Values& values)
{
    renderer->beginWindow("Telemetry Data");

    renderer->drawText("X Position:    %.3f", (float) values.robotPose.X());
    renderer->drawText("Y Position:    %.3f", (float) values.robotPose.Y());

    renderer->drawSeparator();

    renderer->drawText("DX Value:      %.3f", (float) values.robotTargetVelocity.X());
    renderer->drawText("DY Value:      %.3f", (float) values.robotTargetVelocity.Y());
    renderer->drawText("Omega Value:   %.3f", (float) values.robotTargetVelocity.Rotation().Radians());

    renderer->drawSeparator();

    renderer->drawText("Heading Value: %.3f", (float) values.robotPose.Rotation().Degrees());

    Vec2 topLeft = renderer->getTopLeft();

    renderer->reserveSpace({Consts::fieldW * fieldScaleFactor, Consts::fieldH * fieldScaleFactor + Consts::robotH * fieldScaleFactor});

    renderer->drawImage(fieldImg,
                        {topLeft.x, topLeft.y + Consts::robotH * fieldScaleFactor / 2},
                        {topLeft.x + Consts::fieldW * fieldScaleFactor,
                         topLeft.y + Consts::fieldH * fieldScaleFactor + Consts::robotH * fieldScaleFactor / 2},
                        {(float) 90 / 3508, (float) 90 / 1814},
                        {1 - (float) 90 / 3508, 1 - (float) 90 / 1814});

    renderer->drawRotatedRect(
        {topLeft.x + (float) values.robotPose.X() * fieldScaleFactor,
         topLeft.y + Consts::fieldH * fieldScaleFactor - (float) values.robotPose.Y() * fieldScaleFactor + Consts::robotH * fieldScaleFactor / 2},
        {Consts::robotH * fieldScaleFactor, Consts::robotW * fieldScaleFactor},
        -(float) values.robotPose.Rotation().Degrees(),
        COL32(100, 125, 200, 255));

    for (const auto& customFieldSub : customFieldSubs)
    {
        nt::Value data = networkingServer->getCustomSub(customFieldSub);

        if (data && data.IsDoubleArray())
        {
            if (data.GetDoubleArray().size() == 3)
            {
                renderer->drawRotatedRect(
                    {topLeft.x + (float) data.GetDoubleArray()[0] * fieldScaleFactor,
                     topLeft.y + Consts::fieldH * fieldScaleFactor - (float) data.GetDoubleArray()[1] * fieldScaleFactor + Consts::robotH * fieldScaleFactor / 2},
                    {Consts::robotH * fieldScaleFactor, Consts::robotW * fieldScaleFactor},
                    -(float) data.GetDoubleArray()[2],
                    COL32(255, 125, 200, 255));
            }
        }
    }

    std::vector<Vec2> trajPointsToDraw;
    trajPointsToDraw.resize(values.robotTraj.size());

    for (int i = 0; i < values.robotTraj.size(); i++)
    {
        trajPointsToDraw[i] = {topLeft.x + (float) values.robotTraj[i].X() * fieldScaleFactor,
                               topLeft.y + Consts::fieldH * fieldScaleFactor - (float) values.robotTraj[i].Y() * fieldScaleFactor};
    }

    renderer->drawPolyLine(
        trajPointsToDraw.data(),
        trajPointsToDraw.size(),
        COL32(0, 0, 255, 255));

    if (showHistory)
    {

        std::vector<Vec2> historyPoints;
        historyPoints.resize(poseHistory.pose.size());

        for (int i = 0; i < poseHistory.pose.size(); i++)
        {
            historyPoints[i] = {topLeft.x + (float) poseHistory.pose[i].X() * fieldScaleFactor,
                                topLeft.y + Consts::fieldH * fieldScaleFactor - (float) poseHistory.pose[i].Y() * fieldScaleFactor};
        }

        int numPoints = std::min<int>(historyPoints.size(), Consts::numHistoryPointsShown);

        renderer->drawPolyLine(historyPoints.data() + historyPoints.size() - numPoints,
                               numPoints,
                               COL32(0, 255, 0, 255));
    }

    renderer->drawCheckBox("Append History", appendHistory);

    if (appendHistory)
    {
        poseHistory.append(values.robotPose);

        if (poseHistory.pose.size() > Consts::numHistoryPointsShown * 2)
        {
            poseHistory.pose.erase(poseHistory.pose.begin(), poseHistory.pose.begin() + Consts::numHistoryPointsShown);
        }
    }

    renderer->drawCheckBox("Show History", showHistory);
    if (renderer->drawButton("Clear History"))
    {
        poseHistory.clear();
    }

    renderer->drawSeparator();
    std::vector<nt::Topic> fieldTopics = networkingServer->getFieldTable()->GetTopics();
    std::vector<std::string> fieldTopicKeys;
    fieldTopicKeys.reserve(fieldTopics.size());

    for (const auto& topic : fieldTopics)
    {
        std::string name = topic.GetName();

        if (name.starts_with(Consts::fieldPrefix))
        {
            name.erase(0, Consts::fieldPrefix.length());
        }

        fieldTopicKeys.push_back(name);
    }

    renderer->drawSearch(fieldTopicKeys,
                         "Search for objects to add to field",
                         fieldSearchBuffer,
                         sizeof(fieldSearchBuffer) / sizeof(fieldSearchBuffer[0]),
                         [this](std::string option) mutable
                         { customFieldSubs.push_back(networkingServer->addFieldCustomSub(option)); });

    renderer->drawSeparator();

    renderer->drawCompass("Heading:", -(float) values.robotPose.Rotation().Degrees() * Consts::PI / 180, 200 * config.guiScale);

    renderer->endWindow();
}

void Dashboard::drawAutosWindow(const Values& values)
{
    renderer->beginWindow("Autos");

    if (currentAutoIdx >= static_cast<int>(values.autoList.size()))
    {
        currentAutoIdx = 0;
    }

    std::string combo_preview_value;

    if (values.autoList.size())
    {
        combo_preview_value = values.autoList[currentAutoIdx];
    }
    else
    {
        combo_preview_value = "";
    }

    if (renderer->beginDropDown("Autos", combo_preview_value.c_str()))
    {
        for (int n = 0; n < values.autoList.size(); n++)
        {
            const bool is_selected = (currentAutoIdx == n);

            if (renderer->drawSelectable(values.autoList[n].c_str(), is_selected))
            {
                currentAutoIdx = n;
            }

            if (is_selected)
            {
                renderer->setItemDefaultFocus();
                selectedAuto = values.autoList[n];
            }
        }
        renderer->endDropDown();
    }

    renderer->endWindow();
}

void Dashboard::drawMiscWindow(const Values& values)
{
    renderer->beginWindow("Misc");

    renderer->beginDisabled(true);

    if (values.v < 12)
    {
        renderer->pushStyleColor(StyleColors::SliderGrab, COL32(255, 0, 0, 255));
    }
    else if (values.v < 12.4)
    {
        renderer->pushStyleColor(StyleColors::SliderGrab, COL32(255, 255, 0, 255));
    }
    else
    {
        renderer->pushStyleColor(StyleColors::SliderGrab, COL32(0, 255, 0, 255));
    }

    float vFloat = values.v;

    renderer->drawSliderF("Voltage", &vFloat, 0, 14, "%.3f");

    renderer->endDisabled();

    renderer->drawText("NetworkTables Status: %s", networkingServer->isConnected() ? "Connected" : "Disconnected");

    renderer->popStyleColor();

    renderer->endWindow();
}

void Dashboard::drawPlotsWindow(const Values& values)
{
    renderer->beginWindow("Plots");

    float plotHeight = Consts::plotDefualtHeight * config.guiScale;

    Vec2 plotSize{-1, plotHeight};

    if (renderer->beginPlot("DX", plotSize))
    {
        renderer->setupPlotAxis(PlotAxes::X1, "Time", PlotAxisFlags::AutoFit);
        renderer->setupPlotAxis(PlotAxes::Y1, "Meters/Second", PlotAxisFlags::AutoFit);

        renderer->plotLine("DX", autoData.times.data(), autoData.dx.data(), autoData.dx.size());

        renderer->plotLine("Target DX", autoData.times.data(), autoData.dxTarget.data(), autoData.dxTarget.size());
        renderer->endPlot();
    }

    if (renderer->beginPlot("DY", plotSize))
    {
        renderer->setupPlotAxis(PlotAxes::X1, "Time", PlotAxisFlags::AutoFit);
        renderer->setupPlotAxis(PlotAxes::Y1, "Meters/Second", PlotAxisFlags::AutoFit);

        renderer->plotLine("DY", autoData.times.data(), autoData.dy.data(), autoData.dy.size());

        renderer->plotLine("Target DY", autoData.times.data(), autoData.dyTarget.data(), autoData.dyTarget.size());
        renderer->endPlot();
    }

    if (renderer->beginPlot("Angular Velocity", plotSize))
    {
        renderer->setupPlotAxis(PlotAxes::X1, "Time", PlotAxisFlags::AutoFit);
        renderer->setupPlotAxis(PlotAxes::Y1, "Degs/Second", PlotAxisFlags::AutoFit);

        renderer->plotLine("Angular Velocity", autoData.times.data(), autoData.omega.data(), autoData.omegaTarget.size());

        renderer->plotLine("Target Angular Velocity", autoData.times.data(), autoData.omegaTarget.data(), autoData.omegaTarget.size());
        renderer->endPlot();
    }

    renderer->drawSeparator();

    int customPlotIdx = 0;

    for (auto& customPlot : customPlotInfo)
    {
        renderer->pushId(customPlotIdx);

        std::string name = networkingServer->getCustomSubName(customPlot.subId);

        if (name.starts_with(Consts::datatablePrefix))
        {
            name.erase(0, Consts::datatablePrefix.length());
        }

        if (renderer->beginPlot(name.c_str(), plotSize))
        {
            renderer->setupPlotAxis(PlotAxes::X1, "Time", PlotAxisFlags::AutoFit);
            renderer->setupPlotAxis(PlotAxes::Y1, name.c_str(), PlotAxisFlags::AutoFit);

            renderer->plotLine(name.c_str(), customPlot.times.data(), customPlot.data.data(), customPlot.data.size());

            renderer->endPlot();
        }

        renderer->popId();

        customPlotIdx++;
    }

    if (renderer->drawButton("Clear Graphs"))
    {
        autoData.clear();
        for (auto& customPlot : customPlotInfo)
        {
            customPlot.clear();
        }
    }
    renderer->drawCheckBox("Appending Custom Plots", appendingCustomPlots);

    if (appendingCustomPlots)
    {
        for (auto& customPlot : customPlotInfo)
        {
            customPlot.update(networkingServer, (values.msTime - startTime).count());
        }
    }

    renderer->drawSeparator();
    std::vector<nt::Topic> plotTopics = networkingServer->getTable()->GetTopics();
    std::vector<std::string> plotTopicKeys;
    plotTopicKeys.reserve(plotTopics.size());

    for (const auto& topic : plotTopics)
    {
        std::string name = topic.GetName();

        if (name.starts_with(Consts::datatablePrefix))
        {
            name.erase(0, Consts::datatablePrefix.length());
        }

        plotTopicKeys.push_back(name);
    }

    renderer->drawSearch(plotTopicKeys,
                         "Search for values to plot",
                         plotSearchBuffer,
                         sizeof(plotSearchBuffer) / sizeof(plotSearchBuffer[0]),
                         [this](std::string option) mutable
                         { customPlotInfo.push_back({{}, {}, networkingServer->addCustomSub(option)}); });

    renderer->endWindow();
}

void Dashboard::drawRecordingWindow(const Values& values)
{
    renderer->beginWindow("Recording");
    renderer->drawCheckBox("Is Recording", recording);

    if (renderer->drawButton("Clear recording"))
    {
        recordingManager->clearFile();
    }

    renderer->drawSeparator();

    renderer->drawText("Output Filename:");

    if (renderer->inputText("Type to set file name", fileNameBuffer, sizeof(fileNameBuffer) / sizeof(fileNameBuffer[0])))
    {
        recordingManager->setFilePath(fileNameBuffer);
    }
    std::vector<nt::Topic> recordingTopics = networkingServer->getTable()->GetTopics();
    std::vector<std::string> recordingTopicKeys;
    recordingTopicKeys.reserve(recordingTopics.size());

    for (const auto& topic : recordingTopics)
    {
        std::string name = topic.GetName();

        if (name.starts_with(Consts::datatablePrefix))
        {
            name.erase(0, Consts::datatablePrefix.length());
        }

        recordingTopicKeys.push_back(name);
    }

    renderer->drawSearch(recordingTopicKeys,
                         "Search for values to record",
                         recordingSearchBuffer,
                         sizeof(recordingSearchBuffer) / sizeof(recordingSearchBuffer[0]),
                         [this](std::string option) mutable
                         { customRecordingSubs.push_back(networkingServer->addCustomSub(option)); });

    renderer->endWindow();

    if (recording)
    {
        std::vector<nt::Value> customValues{};
        std::vector<std::string> customValuesKeys{};

        for (const auto& customRecordingSub : customRecordingSubs)
        {
            customValues.push_back(networkingServer->getCustomSub(customRecordingSub));
            customValuesKeys.push_back(networkingServer->getCustomSubName(customRecordingSub));
        }

        recordingManager->update(values, customValues, customValuesKeys);
    }
}

void Dashboard::drawCustomViewerWindow(const Values& values)
{
    std::vector<nt::Topic> topics = networkingServer->getTable()->GetTopics();
    std::vector<std::string> topicKeys;
    topicKeys.reserve(topics.size());

    for (const auto& topic : topics)
    {
        std::string name = topic.GetName();

        if (name.starts_with(Consts::datatablePrefix))
        {
            name.erase(0, Consts::datatablePrefix.length());
        }

        topicKeys.push_back(name);
    }

    renderer->beginWindow("Custom Viewer");

    renderer->drawSearch(topicKeys,
                         "Search for values to view",
                         searchBuffer,
                         sizeof(searchBuffer) / sizeof(searchBuffer[0]),
                         [this](std::string option) mutable
                         { customSubs.push_back(networkingServer->addCustomSub(option)); });

    renderer->drawSeparator();

    for (const auto& customSub : customSubs)
    {
        std::string name = networkingServer->getCustomSubName(customSub);

        if (name.starts_with(Consts::datatablePrefix))
        {
            name.erase(0, Consts::datatablePrefix.length());
        }

        renderer->drawGeneric(name, networkingServer->getCustomSub(customSub));
    }

    renderer->endWindow();
}

void Dashboard::drawConfigWindow()
{
    renderer->beginWindow("Config");

    if (renderer->drawInputF("GUI Scale", &config.guiScale, 0.01, 0.1))
    {
        config.guiScale = std::min(Consts::maxGuiScale, std::max(Consts::minGuiScale, config.guiScale));

        pendingGuiChange = true;
    }

    if (renderer->drawButton("Save Config To File"))
    {
        saveConfigFile();
    }

    renderer->endWindow();
}

void Dashboard::drawMotorControlTuning(const Values& values)
{

    renderer->beginWindow("Motor Control Tuning");

    if (currentMotorIdx >= static_cast<int>(values.tunableMotors.size()))
    {
        currentMotorIdx = 0;
    }

    std::string comboPreviewValue;

    if (values.tunableMotors.size() && currentMotorIdx >= 0)
    {
        comboPreviewValue = values.tunableMotors[currentMotorIdx];
    }
    else
    {
        comboPreviewValue = "";
    }

    if (renderer->beginDropDown("Motor", comboPreviewValue.c_str()))
    {
        for (int n = 0; n < values.tunableMotors.size(); n++)
        {
            bool isSelected = (currentMotorIdx == n);

            if (renderer->drawSelectable(values.tunableMotors[n].c_str(), isSelected))
            {
                motorConsts     = networkingServer->selectMotor(values.tunableMotors[n], dashboardMotorConstsVerNum);
                currentMotorIdx = n;
            }

            isSelected = (currentMotorIdx == n);

            if (isSelected)
            {
                renderer->setItemDefaultFocus();
                selectedMotor = values.tunableMotors[n];
            }
        }
        renderer->endDropDown();
    }

    if (selectedMotor == "" || !values.hasSelectedMotor)
    {
        renderer->endWindow();
        return;
    }

    bool changed = false;

    changed |= renderer->drawInputF("kP", &motorConsts.kP, 0.001f, 1.0f, "%.4f");
    changed |= renderer->drawInputF("kI", &motorConsts.kI, 0.001f, 1.0f, "%.4f");
    changed |= renderer->drawInputF("kD", &motorConsts.kD, 0.001f, 1.0f, "%.4f");
    changed |= renderer->drawInputF("kS", &motorConsts.kS, 0.001f, 1.0f, "%.4f");
    changed |= renderer->drawInputF("kV", &motorConsts.kV, 0.001f, 1.0f, "%.4f");
    changed |= renderer->drawInputF("kA", &motorConsts.kA, 0.001f, 1.0f, "%.4f");
    changed |= renderer->drawInputF("kG", &motorConsts.kG, 0.001f, 1.0f, "%.4f");

    renderer->drawSeparator();

    renderer->drawText("Motor Position       = %.4f", values.selectedMotorPosition);
    renderer->drawText("Motor Velocity       = %.4f", values.selectedMotorVelocity);
    renderer->drawText("Motor Applied Output = %.4f", values.selectedMotorAppliedOutput);

    renderer->endWindow();

    if (changed)
    {
        networkingServer->setMotorControlConsts(motorConsts, ++dashboardMotorConstsVerNum);
    }
}

void Dashboard::cleanUp()
{
}

void Dashboard::applyPendingGuiChange()
{
    if (pendingGuiChange)
    {
        renderer->setGuiConfig(config);
        fieldScaleFactor = Consts::defaultFieldScaleValue * config.guiScale;

        pendingGuiChange = false;
    }
}

void Dashboard::saveConfigFile()
{
    wpi::json j{};

    j["gui"]["scale"] = config.guiScale;

    std::ofstream configFile(Consts::configFilePath.data());
    if (configFile.is_open())
    {
        configFile << j.dump(4) << std::endl;
        configFile.close();
    }
}

void Dashboard::loadConfigFile()
{
    std::ifstream file(Consts::configFilePath.data());
    if (!file.is_open())
    {
        std::cerr << "WARNING: Failed to open config file, NOTE: Will always happen if just deleted config file or first time running and config file doesn't exist yet, try saving config to file and restarting dashboard" << std::endl;
        return;
    }

    try
    {
        wpi::json j = wpi::json::parse(file);

        config.guiScale  = j["gui"]["scale"];
        pendingGuiChange = true;
    }
    catch (const wpi::json::parse_error& e)
    {
        std::cerr << "WARNING: Failed to parse config file, JSON Parse Error: " << e.what() << std::endl;
    }
}
