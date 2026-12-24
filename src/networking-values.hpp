#pragma once

#include <chrono>
#include <string>
#include <vector>

#include <frc/geometry/Pose2d.h>

struct MotorControlConsts
{
    public:
        float kP{}, kI{}, kD{}, kS{}, kV{}, kA{}, kG{};
};

struct Values
{
    public:
        std::vector<double> appliedOutput;

        frc::Pose2d robotPose;
        std::vector<frc::Pose2d> robotTraj;
        frc::Pose2d robotVelocity;
        frc::Pose2d robotTargetVelocity;

        double v;

        std::vector<std::string> autoList;

        bool isAuto;

        std::chrono::milliseconds msTime;

        std::vector<std::string> tunableMotors;

        bool hasSelectedMotor;
        double selectedMotorPosition;
        double selectedMotorVelocity;
        double selectedMotorAppliedOutput;
};

struct SetValues
{
    public:
        std::string_view selectedAuto;

        double kp;
        double ki;
        double kd;
};
