
// ============================================================
// logger_demo.cpp
// LoggerSDK C++ 完整功能测试程序
//
// 支持：
// 1. 基础类型
// 2. 字符串
// 3. Pose XYZABC
// 4. Joint J1-J6
// 5. STL 容器递归格式化
// 6. map / pair
// 7. 枚举
// 8. 多参数混合输出
// 9. 百分号转义
// 10. 紧急停止
// 11. 多日志实例
// ============================================================

#include "CubeBraidSDK/LoggerSDK/LoggerSDK.h"

#include <iostream>
#include <vector>
#include <array>
#include <list>
#include <map>
#include <string>
#include <utility>
#include <exception>


// ============================================================
// 1. 机器人数据结构示例
//
// 如果实际项目已经包含 RobotSDK.h，
// 请删除下面的结构体定义，直接使用 RobotSDK 中的类型。
// ============================================================

namespace robot_sdk
{

    /**
     * @brief 机器人位姿结构体
     *
     * XYZABC：
     * XYZ：位置，单位 mm
     * ABC：姿态，单位 °
     */
    struct Pose
    {
        double x{0.0};
        double y{0.0};
        double z{0.0};

        double rx{0.0};
        double ry{0.0};
        double rz{0.0};
    };


    /**
     * @brief 机器人关节角度结构体
     *
     * J1-J6，单位：°
     */
    struct Joint
    {
        double j1{0.0};
        double j2{0.0};
        double j3{0.0};

        double j4{0.0};
        double j5{0.0};
        double j6{0.0};
    };

}


// ============================================================
// 2. 编译期类型识别验证
//
// 如果类型检测失败，编译阶段直接报错，
// 不再等到运行时才发现 <unprintable>。
// ============================================================

static_assert(
    logger_sdk::detail::is_pose_like<
        robot_sdk::Pose
    >::value,
    "LoggerSDK 未能识别 robot_sdk::Pose"
);


static_assert(
    logger_sdk::detail::is_joint_like<
        robot_sdk::Joint
    >::value,
    "LoggerSDK 未能识别 robot_sdk::Joint"
);


// ============================================================
// 3. 自定义枚举类型
// ============================================================

enum class RobotState
{
    Idle = 0,
    Running = 1,
    Error = 2
};


// ============================================================
// 4. 自定义可输出类型
// ============================================================

struct MotorInfo
{
    int motorId;
    double temperature;
};


// 自定义 operator<< 示例
std::ostream& operator<<(
    std::ostream& os,
    const MotorInfo& motor)
{
    os << "MotorInfo{"
       << "id=" << motor.motorId
       << ", temperature=" << motor.temperature
       << "}";

    return os;
}


// ============================================================
// 5. Demo 主程序
// ============================================================

int main()
{
    try
    {

        // ====================================================
        // 5.1 初始化默认日志实例
        // ====================================================

        auto& logger =
            logger_sdk::SystemLogger::instance();

        logger.init("log/logger_demo.log");


        logger.log("========================================");

        logger.log("C++ LoggerSDK 新版功能测试开始");

        logger.log("========================================");


        // ====================================================
        // 5.2 普通文本日志
        // ====================================================

        logger.log(
            "C++ SDK 初始化成功，开始执行机器人任务..."
        );


        // ====================================================
        // 5.3 基础数据类型
        // ====================================================

        int task_id = 1001;

        double robot_speed = 50.5;

        bool robot_connected = true;

        std::string task_name = "机器人自动卸货";


        logger.log(
            "任务编号: %",
            task_id
        );

        logger.log(
            "机器人运行速度: % mm/s",
            robot_speed
        );

        logger.log(
            "机器人连接状态: %",
            robot_connected
        );

        logger.log(
            "当前任务名称: %",
            task_name
        );


        // ====================================================
        // 5.4 字符串字面量兼容测试
        // ====================================================

        logger.log(
            "字符串字面量测试: %",
            "Hello LoggerSDK"
        );

        const char* message = "Robot Connected";

        logger.log(
            "字符串指针测试: %",
            message
        );

        logger.log(
            "百分号字符串测试: %",
            "%"
        );


        // ====================================================
        // 5.5 多参数格式化
        // ====================================================

        int current_step = 3;

        double process = 85.5;

        logger.log(
            "当前进度 [步骤 %]: % %",
            current_step,
            process,
            "%"
        );

        logger.log(
            "任务编号: %，任务名称: %，运行速度: % mm/s",
            task_id,
            task_name,
            robot_speed
        );


        // ====================================================
        // 5.6 Pose XYZABC 六维位姿格式化
        // ====================================================

        robot_sdk::Pose currentPose =
        {
            100.0,
            200.0,
            800.0,
            0.0,
            90.0,
            180.0
        };

        robot_sdk::Pose targetPose =
        {
            58.972,
            674.047,
            1450.0,
            80.0,
            160.0,
            180.0
        };


        logger.log(
            "机器人当前位姿: %",
            currentPose
        );

        logger.log(
            "机器人先运动到顶吸转侧吸过渡点(位姿): %",
            targetPose
        );

        logger.log(
            "机器人起始位姿: %，机器人目标位姿: %",
            currentPose,
            targetPose
        );


        // ====================================================
        // 5.7 Joint J1-J6 六轴关节角度格式化
        // ====================================================

        robot_sdk::Joint currentJoint =
        {
            0.0,
            -30.0,
            60.0,
            0.0,
            45.0,
            90.0
        };

        robot_sdk::Joint targetJoint =
        {
            10.5,
            -45.0,
            75.0,
            20.0,
            60.0,
            180.0
        };


        logger.log(
            "机器人当前关节角度: %",
            currentJoint
        );

        logger.log(
            "机器人目标关节角度: %",
            targetJoint
        );

        logger.log(
            "起始关节角度: %，目标关节角度: %",
            currentJoint,
            targetJoint
        );


        // ====================================================
        // 5.8 Pose 与 Joint 混合输出
        // ====================================================

        logger.log(
            "机器人当前位姿: %，当前关节角度: %",
            currentPose,
            currentJoint
        );

        logger.log(
            "任务编号: %，目标位姿: %，目标关节角度: %",
            task_id,
            targetPose,
            targetJoint
        );


        // ====================================================
        // 5.9 vector<int>
        // ====================================================

        std::vector<int> sensor_ids =
        {
            101, 102, 105, 208
        };

        logger.log(
            "在线传感器列表: %",
            sensor_ids
        );


        // ====================================================
        // 5.10 vector<double>
        // ====================================================

        std::vector<double> joint_angles =
        {
            10.0,
            20.0,
            30.0,
            40.0,
            50.0,
            60.0
        };

        logger.log(
            "机器人六轴关节角度数组: %",
            joint_angles
        );


        // ====================================================
        // 5.11 vector<bool>
        // ====================================================

        std::vector<bool> motor_status =
        {
            true,
            true,
            false,
            true,
            false,
            true
        };

        logger.log(
            "机器人电机使能状态: %",
            motor_status
        );


        // ====================================================
        // 5.12 array
        // ====================================================

        std::array<double, 3> position =
        {
            100.0,
            200.0,
            300.0
        };

        logger.log(
            "机器人 XYZ 坐标: %",
            position
        );


        // ====================================================
        // 5.13 list
        // ====================================================

        std::list<int> error_codes =
        {
            0,
            1001,
            1002
        };

        logger.log(
            "系统错误代码列表: %",
            error_codes
        );


        // ====================================================
        // 5.14 vector<Pose>
        // ====================================================

        std::vector<robot_sdk::Pose> poseList =
        {
            currentPose,

            targetPose,

            {
                200.0,
                300.0,
                1200.0,
                90.0,
                0.0,
                180.0
            }
        };

        logger.log(
            "机器人规划位姿列表: %",
            poseList
        );


        // ====================================================
        // 5.15 vector<Joint>
        // ====================================================

        std::vector<robot_sdk::Joint> jointList =
        {
            currentJoint,

            targetJoint,

            {
                15.0,
                -20.0,
                35.0,
                45.0,
                60.0,
                90.0
            }
        };

        logger.log(
            "机器人规划关节角度列表: %",
            jointList
        );


        // ====================================================
        // 5.16 嵌套 vector<double>
        // ====================================================

        std::vector<std::vector<double>> trajectory =
        {
            {100.0, 200.0, 300.0},
            {150.0, 250.0, 350.0},
            {200.0, 300.0, 400.0}
        };

        logger.log(
            "机器人运动轨迹数据: %",
            trajectory
        );


        // ====================================================
        // 5.17 嵌套 vector<Joint>
        // ====================================================

        std::vector<std::vector<robot_sdk::Joint>> jointGroups =
        {
            {
                currentJoint,
                targetJoint
            },

            {
                {
                    5.0,
                    10.0,
                    15.0,
                    20.0,
                    25.0,
                    30.0
                }
            }
        };

        logger.log(
            "机器人分组关节运动数据: %",
            jointGroups
        );


        // ====================================================
        // 5.18 map / pair
        // ====================================================

        std::map<std::string, double> sensor_data =
        {
            {"temperature", 24.5},
            {"pressure", 1.25},
            {"voltage", 24.0}
        };

        logger.log(
            "传感器采集数据: %",
            sensor_data
        );


        // ====================================================
        // 5.19 独立 pair
        // ====================================================

        std::pair<std::string, robot_sdk::Joint> jointPair =
        {
            "robot_joint",
            currentJoint
        };

        logger.log(
            "关节数据键值对: %",
            jointPair
        );


        // ====================================================
        // 5.20 枚举类型
        // ====================================================

        RobotState robot_state =
            RobotState::Running;

        logger.log(
            "机器人当前运行状态: %",
            robot_state
        );


        // ====================================================
        // 5.21 自定义 operator<< 类型
        // ====================================================

        MotorInfo motor =
        {
            1,
            42.5
        };

        logger.log(
            "电机状态: %",
            motor
        );


        // ====================================================
        // 5.22 自定义未知类型安全回退
        // ====================================================

        struct UnknownData
        {
            int value;
        };

        UnknownData unknown =
        {
            123
        };

        logger.log(
            "未知自定义类型测试: %",
            unknown
        );


        // ====================================================
        // 5.23 百分号转义
        // ====================================================

        logger.log(
            "当前任务完成率: 100%%"
        );

        logger.log(
            "机器人负载率: 85%%，剩余容量: 15%%"
        );


        // ====================================================
        // 5.24 紧急停止日志
        // ====================================================

        logger.emergencyStop(
            "检测到机器人运行异常，当前位姿: %，当前关节角度: %",
            currentPose,
            currentJoint
        );


        // ====================================================
        // 5.25 创建独立日志实例
        // ====================================================

        auto& netLogger =
            logger_sdk::SystemLogger::instance(
                "netlogger"
            );

        netLogger.init(
            "log/network_demo.log"
        );

        netLogger.log(
            "网络模块连接就绪，监听端口: 8080"
        );

        netLogger.log(
            "机器人网络状态: %，延迟: % ms",
            true,
            12.5
        );


        // ====================================================
        // 5.26 测试完成
        // ====================================================

        logger.log("========================================");

        logger.log("C++ LoggerSDK 新版功能测试完成");

        logger.log("========================================");

    }
    catch (const std::exception& e)
    {
        std::cerr
            << "LoggerSDK Demo 发生异常: "
            << e.what()
            << std::endl;

        return -1;
    }

    return 0;
}
