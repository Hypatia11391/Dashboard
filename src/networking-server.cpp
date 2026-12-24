#include "src/networking-server.hpp"
#include "networktables/NetworkTableValue.h"
#include "src/constants.hpp"
#include "src/networking-values.hpp"

#include <frc/geometry/Pose2d.h>
#include <networktables/BooleanTopic.h>
#include <networktables/DoubleArrayTopic.h>
#include <networktables/DoubleTopic.h>
#include <networktables/GenericEntry.h>
#include <networktables/MultiSubscriber.h>
#include <networktables/NetworkTable.h>
#include <networktables/NetworkTableInstance.h>
#include <networktables/StringArrayTopic.h>
#include <networktables/StringTopic.h>

#include <iostream>
#include <string>
#include <vector>

NetworkingServer::NetworkingServer(const NetworkingServerCreateInfo& createInfo) : createInfo(createInfo)
{
    inst = nt::NetworkTableInstance::GetDefault();

    inst.SetServerTeam(Consts::teamNum);
    inst.StartClient4("Dashboard Client");

    if (createInfo.isSimulation)
    {
        inst.SetServer("127.0.0.1");
    }
    else
    {
        inst.StartDSClient();
    }

    table = inst.GetTable("datatable");

    tableSub = nt::MultiSubscriber(inst, std::vector<std::string_view>{"/datatable/"});

    appliedOutputSub = table->GetDoubleArrayTopic("drive-applied-output").Subscribe({}, createInfo.options);

    fieldTable             = table->GetSubTable("field");
    robotPoseSub           = fieldTable->GetDoubleArrayTopic("robot").Subscribe({}, createInfo.options);
    robotVelocitySub       = fieldTable->GetDoubleArrayTopic("velocity").Subscribe({}, createInfo.options);
    robotTargetVelocitySub = fieldTable->GetDoubleArrayTopic("target-velocity").Subscribe({}, createInfo.options);
    robotTrajSub           = fieldTable->GetDoubleArrayTopic("trajectory").Subscribe({}, createInfo.options);

    vSub = table->GetDoubleTopic("v").Subscribe({}, createInfo.options);

    autoPub     = table->GetStringTopic("selected-auto").Publish(createInfo.options);
    autoListSub = table->GetStringArrayTopic("auto-list").Subscribe({}, createInfo.options);

    isAutoSub = table->GetBooleanTopic("is-in-auto").Subscribe({}, createInfo.options);

    kpPub = table->GetDoubleTopic("pid-kp").Publish(createInfo.options);
    kiPub = table->GetDoubleTopic("pid-ki").Publish(createInfo.options);
    kdPub = table->GetDoubleTopic("pid-kd").Publish(createInfo.options);

    tunableMotorTable = table->GetSubTable("motors");
}

Values NetworkingServer::getValues() const
{
    Values values{};

    values.appliedOutput = appliedOutputSub.Get();

    values.robotPose           = getRobotPose();
    values.robotTraj           = getRobotTraj();
    values.robotVelocity       = getRobotVelocity();
    values.robotTargetVelocity = getRobotTargetVelocity();

    values.v = vSub.Get();

    values.autoList = std::move(autoListSub.Get());
    values.isAuto   = isAutoSub.Get();

    std::chrono::duration<double, std::milli> double_ms(nt::Now());

    values.msTime = std::chrono::duration_cast<std::chrono::milliseconds>(double_ms);

    values.tunableMotors = tunableMotorTable->GetSubTables();

    values.hasSelectedMotor = hasSelectedMotor;

    if (hasSelectedMotor)
    {
        values.selectedMotorPosition      = motorPositionSub.Get();
        values.selectedMotorVelocity      = motorVelocitySub.Get();
        values.selectedMotorAppliedOutput = motorAppliedOutputSub.Get();
    }

    return values;
}

void NetworkingServer::setPubs(const SetValues& setValues)
{
    autoPub.Set(setValues.selectedAuto);

    kpPub.Set(setValues.kp);
    kiPub.Set(setValues.ki);
    kdPub.Set(setValues.kd);
}

int NetworkingServer::addCustomSub(std::string key)
{
    customSubs.push_back(table->GetEntry(key).GetTopic().GenericSubscribe(createInfo.options));

    return customSubs.size() - 1;
}

int NetworkingServer::addFieldCustomSub(std::string key)
{
    customSubs.push_back(fieldTable->GetEntry(key).GetTopic().GenericSubscribe(createInfo.options));

    return customSubs.size() - 1;
}

nt::Value NetworkingServer::getCustomSub(int id) const
{
    if (id >= 0 && id < customSubs.size())
    {
        return customSubs[id].Get();
    }
    return nt::Value();
}

const std::string NetworkingServer::getCustomSubName(int id) const
{
    if (id >= 0 && id < customSubs.size())
    {
        return customSubs[id].GetTopic().GetName();
    }
    return {};
}

frc::Pose2d NetworkingServer::getRobotPose() const
{
    std::vector<double> data = robotPoseSub.Get();

    if (data.size() == 3)
    {
        return {units::meter_t(data[0]),
                units::meter_t(data[1]),
                {units::degree_t(data[2])}};
    }
    else
    {
        return {};
    }
}

frc::Pose2d NetworkingServer::getRobotVelocity() const
{
    std::vector<double> data = robotVelocitySub.Get();

    if (data.size() == 3)
    {
        return {units::meter_t(data[0]),
                units::meter_t(data[1]),
                {units::degree_t(data[2])}};
    }
    else
    {
        return {};
    }
}

std::vector<frc::Pose2d> NetworkingServer::getRobotTraj() const
{
    std::vector<double> data = robotTrajSub.Get();

    if (data.size() % 3 == 0)
    {
        std::vector<frc::Pose2d> traj;
        traj.reserve(data.size() / 3);

        for (int i = 0; i < data.size() / 3; i++)
        {
            traj.push_back({units::meter_t(data[i * 3 + 0]),
                            units::meter_t(data[i * 3 + 1]),
                            {units::degree_t(data[i * 3 + 2])}});
        }

        return traj;
    }

    else
    {
        return {};
    }
}

frc::Pose2d NetworkingServer::getRobotTargetVelocity() const
{
    std::vector<double> data = robotTargetVelocitySub.Get();

    if (data.size() == 3)
    {
        return {units::meter_t(data[0]),
                units::meter_t(data[1]),
                {units::degree_t(data[2])}};
    }
    else
    {
        return {};
    }
}

MotorControlConsts NetworkingServer::selectMotor(std::string motorName, int& curVerNum)
{
    selectedMotorTable = tunableMotorTable->GetSubTable(motorName);

    motorConstsSub        = selectedMotorTable->GetDoubleArrayTopic("consts").Subscribe({});
    motorConstsPub        = selectedMotorTable->GetDoubleArrayTopic("consts").Publish({});
    dashboardVerNumSub    = selectedMotorTable->GetIntegerTopic("dashboard-ver-num").Subscribe(0);
    dashboardVerNumPub    = selectedMotorTable->GetIntegerTopic("dashboard-ver-num").Publish();
    supportedModesSub     = selectedMotorTable->GetIntegerArrayTopic("supported-control-modes").Subscribe({});
    motorPositionSub      = selectedMotorTable->GetDoubleTopic("position").Subscribe(0);
    motorVelocitySub      = selectedMotorTable->GetDoubleTopic("velocity").Subscribe(0);
    motorAppliedOutputSub = selectedMotorTable->GetDoubleTopic("applied-output").Subscribe(0);

    curVerNum = dashboardVerNumSub.Get();

    hasSelectedMotor = true;

    std::vector<double> motorConstsData = motorConstsSub.Get();

    if (motorConstsData.size() == 7)
    {
        MotorControlConsts motorConsts;
        motorConsts.kP = motorConstsData[0];
        motorConsts.kI = motorConstsData[1];
        motorConsts.kD = motorConstsData[2];
        motorConsts.kS = motorConstsData[3];
        motorConsts.kV = motorConstsData[4];
        motorConsts.kA = motorConstsData[5];
        motorConsts.kG = motorConstsData[6];

        return motorConsts;
    }

    return MotorControlConsts{};
}

void NetworkingServer::setMotorControlConsts(const MotorControlConsts& motorConsts, int verNum)
{
    if (!hasSelectedMotor)
    {
        std::cerr << "Attempted to set motor control consts without select motor failed\n";
        return;
    }

    std::vector<double> motorConstsData = {
        motorConsts.kP,
        motorConsts.kI,
        motorConsts.kD,
        motorConsts.kS,
        motorConsts.kV,
        motorConsts.kA,
        motorConsts.kG,
    };

    motorConstsPub.Set(motorConstsData);
    dashboardVerNumPub.Set(verNum);
}
