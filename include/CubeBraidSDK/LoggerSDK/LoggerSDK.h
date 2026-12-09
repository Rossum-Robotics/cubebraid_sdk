
#pragma once

// ============================================================
// LoggerSDK.h
// 通用日志 SDK
//
// 支持：
// 1. C++14 / Visual Studio 2019
// 2. 基础类型和字符串
// 3. Pose XYZABC 六维位姿
// 4. Joint J1-J6 六轴关节角度
// 5. STL 容器递归格式化
// 6. map / pair / enum
// 7. 自定义 operator<<
// 8. 自定义格式化器扩展
// 9. % 参数占位符和 %% 百分号转义
// ============================================================


// ============================================================
// 1. DLL 导出宏
// ============================================================

#ifndef LOGGER_API

    #if defined(_WIN32) || defined(_WIN64)

        #ifdef LOGGER_EXPORTS
            #define LOGGER_API __declspec(dllexport)
        #else
            #define LOGGER_API __declspec(dllimport)
        #endif

    #else

        #if __GNUC__ >= 4
            #define LOGGER_API __attribute__((visibility("default")))
        #else
            #define LOGGER_API
        #endif

    #endif

#endif


// ============================================================
// 2. 标准库头文件
// ============================================================

#include <string>
#include <fstream>
#include <unordered_map>
#include <memory>
#include <mutex>
#include <sstream>
#include <ostream>
#include <type_traits>
#include <utility>
#include <cstddef>


namespace logger_sdk
{

    // ========================================================
    // 3. 基础类型 Traits
    // ========================================================

    namespace detail
    {

        // C++14 兼容 void_t
        template<typename...>
        using void_t = void;

        // 类型衰减
        template<typename T>
        using decay_t = typename std::decay<T>::type;

    }


    // --------------------------------------------------------
    // 判断是否为 std::string
    // --------------------------------------------------------

    template<typename T>
    struct is_string
        : std::is_same<
            detail::decay_t<T>,
            std::string
        >
    {
    };


    // --------------------------------------------------------
    // 判断是否为 STL 容器
    //
    // 通过 const_iterator、value_type、begin、end 判断。
    // std::string 不作为普通容器处理。
    // --------------------------------------------------------

    template<typename T, typename = void>
    struct is_container : std::false_type
    {
    };

    template<typename T>
    struct is_container<
        T,
        detail::void_t<
            typename detail::decay_t<T>::const_iterator,
            typename detail::decay_t<T>::value_type,

            decltype(
                std::declval<
                    const detail::decay_t<T>&
                >().begin()
            ),

            decltype(
                std::declval<
                    const detail::decay_t<T>&
                >().end()
            )
        >
    >
        : std::integral_constant<
            bool,
            !is_string<T>::value
        >
    {
    };


    // ========================================================
    // 4. 自定义类型检测
    // ========================================================

    namespace detail
    {

        // ----------------------------------------------------
        // 检测是否支持 ostream << 输出
        // ----------------------------------------------------

        template<typename T, typename = void>
        struct has_ostream_operator : std::false_type
        {
        };

        template<typename T>
        struct has_ostream_operator<
            T,
            void_t<
                decltype(
                    std::declval<std::ostream&>()
                    <<
                    std::declval<const T&>()
                )
            >
        > : std::true_type
        {
        };


        // ----------------------------------------------------
        // 检测 XYZABC 六维位姿结构体
        //
        // struct Pose
        // {
        //     double x, y, z;
        //     double rx, ry, rz;
        // };
        //
        // 不依赖具体 SDK、命名空间或结构体名称。
        // ----------------------------------------------------

        template<typename T, typename = void>
        struct is_pose_like : std::false_type
        {
        };

        template<typename T>
        struct is_pose_like<
            T,
            void_t<
                decltype(std::declval<const T&>().x),
                decltype(std::declval<const T&>().y),
                decltype(std::declval<const T&>().z),

                decltype(std::declval<const T&>().rx),
                decltype(std::declval<const T&>().ry),
                decltype(std::declval<const T&>().rz)
            >
        >
            : std::integral_constant<
                bool,

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().x
                    )>
                >::value &&

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().y
                    )>
                >::value &&

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().z
                    )>
                >::value &&

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().rx
                    )>
                >::value &&

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().ry
                    )>
                >::value &&

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().rz
                    )>
                >::value
            >
        {
        };


        // ----------------------------------------------------
        // 检测 J1-J6 六轴关节结构体
        //
        // struct Joint
        // {
        //     double j1, j2, j3;
        //     double j4, j5, j6;
        // };
        //
        // 不依赖具体 SDK、命名空间或结构体名称。
        // ----------------------------------------------------

        template<typename T, typename = void>
        struct is_joint_like : std::false_type
        {
        };

        template<typename T>
        struct is_joint_like<
            T,
            void_t<
                decltype(std::declval<const T&>().j1),
                decltype(std::declval<const T&>().j2),
                decltype(std::declval<const T&>().j3),

                decltype(std::declval<const T&>().j4),
                decltype(std::declval<const T&>().j5),
                decltype(std::declval<const T&>().j6)
            >
        >
            : std::integral_constant<
                bool,

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().j1
                    )>
                >::value &&

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().j2
                    )>
                >::value &&

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().j3
                    )>
                >::value &&

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().j4
                    )>
                >::value &&

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().j5
                    )>
                >::value &&

                std::is_arithmetic<
                    decay_t<decltype(
                        std::declval<const T&>().j6
                    )>
                >::value
            >
        {
        };

    }


    // ========================================================
    // 5. 通用格式化器定义
    // ========================================================

    /*
     * @brief 通用日志格式化器
     *
     * 优先级：
     *
     * 1. STL 容器
     * 2. Pose 位姿结构体
     * 3. Joint 关节结构体
     * 4. std::pair
     * 5. 枚举
     * 6. 普通 operator<< 类型
     * 7. 未知类型安全回退
     *
     * 用户可以通过特化 LogValueFormatter 扩展其他类型。
     */

    template<typename T, typename Enable = void>
    struct LogValueFormatter
    {
        static void format(
            std::ostream& os,
            const T&)
        {
            os << "<unprintable>";
        }
    };


    // 前置声明：容器内部递归使用
    template<typename T>
    void formatValue(
        std::ostream& os,
        const T& value
    );


    // ========================================================
    // 6. STL 容器格式化
    // ========================================================

    template<typename T>
    struct LogValueFormatter<
        T,
        typename std::enable_if<
            is_container<T>::value
        >::type
    >
    {
        static void format(
            std::ostream& os,
            const T& container)
        {
            os << "[";

            bool first = true;

            auto it = container.begin();
            const auto end = container.end();

            for (; it != end; ++it)
            {
                if (!first)
                {
                    os << ", ";
                }

                first = false;

                // 所有容器元素统一递归格式化。
                // 同时支持：
                // vector<Pose>
                // vector<Joint>
                // vector<vector<Joint>>
                // map<string, double>
                // vector<bool>
                formatValue(os, *it);
            }

            os << "]";
        }
    };


    // ========================================================
    // 7. Pose 位姿格式化
    // ========================================================

    template<typename T>
    struct LogValueFormatter<
        T,
        typename std::enable_if<
            !is_container<T>::value &&
            detail::is_pose_like<T>::value
        >::type
    >
    {
        static void format(
            std::ostream& os,
            const T& pose)
        {
            os << "Pose{"
               << "x=" << pose.x
               << ", y=" << pose.y
               << ", z=" << pose.z
               << ", rx=" << pose.rx
               << ", ry=" << pose.ry
               << ", rz=" << pose.rz
               << "}";
        }
    };


    // ========================================================
    // 8. Joint 关节格式化
    // ========================================================

    template<typename T>
    struct LogValueFormatter<
        T,
        typename std::enable_if<
            !is_container<T>::value &&
            !detail::is_pose_like<T>::value &&
            detail::is_joint_like<T>::value
        >::type
    >
    {
        static void format(
            std::ostream& os,
            const T& joint)
        {
            os << "Joint{"
               << "j1=" << joint.j1
               << ", j2=" << joint.j2
               << ", j3=" << joint.j3
               << ", j4=" << joint.j4
               << ", j5=" << joint.j5
               << ", j6=" << joint.j6
               << "}";
        }
    };


    // ========================================================
    // 9. std::pair 格式化
    // ========================================================

    template<typename First, typename Second>
    struct LogValueFormatter<
        std::pair<First, Second>,
        void
    >
    {
        static void format(
            std::ostream& os,
            const std::pair<First, Second>& value)
        {
            os << "(";

            formatValue(os, value.first);

            os << ", ";

            formatValue(os, value.second);

            os << ")";
        }
    };


    // ========================================================
    // 10. 枚举类型格式化
    // ========================================================

    template<typename T>
    struct LogValueFormatter<
        T,
        typename std::enable_if<
            std::is_enum<T>::value &&
            !detail::has_ostream_operator<T>::value
        >::type
    >
    {
        static void format(
            std::ostream& os,
            const T& value)
        {
            typedef typename std::underlying_type<T>::type UnderlyingType;

            os << static_cast<UnderlyingType>(value);
        }
    };


    // ========================================================
    // 11. 普通可输出类型格式化
    // ========================================================

    template<typename T>
    struct LogValueFormatter<
        T,
        typename std::enable_if<
            !is_container<T>::value &&
            !detail::is_pose_like<T>::value &&
            !detail::is_joint_like<T>::value &&
            !std::is_enum<T>::value &&
            detail::has_ostream_operator<T>::value
        >::type
    >
    {
        static void format(
            std::ostream& os,
            const T& value)
        {
            os << value;
        }
    };


    // ========================================================
    // 12. 通用格式化调用入口
    // ========================================================

    template<typename T>
    void formatValue(
        std::ostream& os,
        const T& value)
    {
        /*
         * 重要修复：
         *
         * 使用 decltype(value) 进行类型衰减，
         * 确保字符串字面量 const char[N]
         * 能正确转换为 const char*。
         *
         * 解决 MSVC C2664 字符串字面量模板推导问题。
         */

        typedef typename std::decay<
            decltype(value)
        >::type ValueType;

        LogValueFormatter<ValueType>::format(
            os,
            value
        );
    }


    // ========================================================
    // 13. SystemLogger 类定义
    // ========================================================

    class LOGGER_API SystemLogger
    {
    public:

        // 获取指定名称的日志实例
        static SystemLogger& instance(
            const std::string& name = "systemlogger"
        );

        // 析构函数
        virtual ~SystemLogger();

        // 初始化日志文件
        void init(const std::string& logPath);

        // 仅写文件（结构化日志分流，避免重复控制台输出）
        void logFileOnly(const std::string& formattedLine);
        void logStructuredLine(const std::string& msg, SystemLogger* plc, SystemLogger* error);

        // 普通字符串日志接口
        void log(const std::string& msg);


        // ----------------------------------------------------
        // 通用模板日志接口
        //
        // 示例：
        // log("机器人位姿: %", pose);
        // log("关节角度: %", joint);
        // log("速度: %，位姿: %", speed, pose);
        // ----------------------------------------------------

        template<typename... Args>
        void log(
            const char* format,
            Args&&... args)
        {
            log(
                formatMessage(
                    format,
                    std::forward<Args>(args)...
                )
            );
        }


        // ----------------------------------------------------
        // 紧急停止日志接口
        // ----------------------------------------------------

        template<typename... Args>
        void emergencyStop(
            const char* reasonFormat,
            Args&&... args)
        {
            log(
                "紧急停止！原因：" +
                formatMessage(
                    reasonFormat,
                    std::forward<Args>(args)...
                )
            );
        }


        // V2.1：分别渲染文件与控制台，保持同一时间戳和分流顺序。
        void logRenderedRecord(const std::string& fileBody, const std::string& consoleBody, int colorLevel, SystemLogger* plc, SystemLogger* error);

    private:

        // 构造函数私有化
        SystemLogger() = default;

        // 禁止拷贝
        SystemLogger(const SystemLogger&) = delete;

        SystemLogger& operator=(
            const SystemLogger&
        ) = delete;


        // 获取当前时间
        std::string getCurrentTime();


        // ----------------------------------------------------
        // 统一数据格式化接口
        // ----------------------------------------------------

        template<typename T>
        void printValue(
            std::ostream& os,
            const T& value)
        {
            formatValue(os, value);
        }


        // ----------------------------------------------------
        // 多参数递归格式化
        //
        // %  ：替换一个参数
        // %% ：输出百分号
        // ----------------------------------------------------

        template<typename T, typename... Args>
        void formatRecursive(
            std::ostream& os,
            const char* format,
            T&& value,
            Args&&... args)
        {
            for (; *format != '\0'; ++format)
            {
                // 百分号转义
                if (
                    *format == '%' &&
                    *(format + 1) == '%'
                )
                {
                    os << '%';

                    ++format;

                    continue;
                }

                // 参数占位符
                if (*format == '%')
                {
                    printValue(os, value);

                    formatRecursive(
                        os,
                        format + 1,
                        std::forward<Args>(args)...
                    );

                    return;
                }

                os << *format;
            }
        }


        // ----------------------------------------------------
        // 递归终止条件：无剩余参数
        // ----------------------------------------------------

        void formatRecursive(
            std::ostream& os,
            const char* format)
        {
            if (format == nullptr)
            {
                return;
            }

            for (; *format != '\0'; ++format)
            {
                if (
                    *format == '%' &&
                    *(format + 1) == '%'
                )
                {
                    os << '%';

                    ++format;
                }
                else
                {
                    os << *format;
                }
            }
        }


        // ----------------------------------------------------
        // 消息格式化拼接
        // ----------------------------------------------------

    public:
        // 复用原有格式化器，结构化日志只格式化一次
        template<typename... Args>
        std::string formatMessage(
            const char* format,
            Args&&... args)
        {
            if (format == nullptr)
            {
                return "<null format>";
            }

            std::ostringstream oss;

            formatRecursive(
                oss,
                format,
                std::forward<Args>(args)...
            );

            return oss.str();
        }


    private:

        // 日志文件
        std::ofstream logFile;

        // 日志线程锁
        std::mutex logMutex;

    };

}


// ============================================================
// 14. C API 导出声明
// ============================================================

#ifdef __cplusplus
extern "C" {
#endif

    /**
     * @brief 初始化指定名称的日志组件
     * @param instance_name 日志实例名称
     * @param log_path 日志文件路径
     */
    LOGGER_API void logger_init(
        const char* instance_name,
        const char* log_path
    );


    /**
     * @brief 写入一条普通日志
     * @param instance_name 日志实例名称
     * @param msg 日志内容
     */
    LOGGER_API void logger_log(
        const char* instance_name,
        const char* msg
    );


    /**
     * @brief 写入紧急停止日志
     * @param instance_name 日志实例名称
     * @param reason 紧急停止原因
     */
    LOGGER_API void logger_emergency_stop(
        const char* instance_name,
        const char* reason
    );

#ifdef __cplusplus
}
#endif

// ============================================================
// V2.0 结构化日志：保留原接口，新增类型安全的便捷接口
// ============================================================
#include <chrono>
#include <atomic>
namespace logger_sdk {
enum class Level { DEBUG, INFO, WARN, ERROR_LEVEL };
inline const char* name(Level v) { switch(v) { case Level::DEBUG: return "DEBUG"; case Level::INFO: return "INFO"; case Level::WARN: return "WARN"; case Level::ERROR_LEVEL: return "ERROR"; } return "UNKNOWN"; }
enum class Module { SYS, CFG, AGV, ROBOT, PLC, CAM, VIS, PCD, KIN, GRIP, SENSOR, TASK };
inline const char* name(Module v) { switch(v) { case Module::SYS: return "SYS"; case Module::CFG: return "CFG"; case Module::AGV: return "AGV"; case Module::ROBOT: return "ROBOT"; case Module::PLC: return "PLC"; case Module::CAM: return "CAM"; case Module::VIS: return "VIS"; case Module::PCD: return "PCD"; case Module::KIN: return "KIN"; case Module::GRIP: return "GRIP"; case Module::SENSOR: return "SENSOR"; case Module::TASK: return "TASK"; } return "UNKNOWN"; }
enum class Action { INIT, CONNECT, DISCONNECT, LOGIN, LOAD, SAVE, READ, WRITE, SEND, RECV, SWITCH, CHECK, RESET, RUN, STOP, TIME, MOVE_POSE, MOVE_JOINT, HOME, ARRIVE, MOVE, NAV, LOCATE, DISTANCE, CAPTURE, VIEW, EXPOSURE, INFER, RECOG, SELECT, POSE, REGISTER, GENERATE, FILTER, SEGMENT, PROJECT, TRANSFORM, FK, IK, LIMIT, SINGULAR, VACUUM, SUPPORT, CLAMP, PICK, PLACE, UNLOAD, LOAD_CARGO, CYCLE };
inline const char* name(Action v) { switch(v) { case Action::INIT: return "INIT"; case Action::CONNECT: return "CONNECT"; case Action::DISCONNECT: return "DISCONNECT"; case Action::LOGIN: return "LOGIN"; case Action::LOAD: return "LOAD"; case Action::SAVE: return "SAVE"; case Action::READ: return "READ"; case Action::WRITE: return "WRITE"; case Action::SEND: return "SEND"; case Action::RECV: return "RECV"; case Action::SWITCH: return "SWITCH"; case Action::CHECK: return "CHECK"; case Action::RESET: return "RESET"; case Action::RUN: return "RUN"; case Action::STOP: return "STOP"; case Action::TIME: return "TIME"; case Action::MOVE_POSE: return "MOVE_POSE"; case Action::MOVE_JOINT: return "MOVE_JOINT"; case Action::HOME: return "HOME"; case Action::ARRIVE: return "ARRIVE"; case Action::MOVE: return "MOVE"; case Action::NAV: return "NAV"; case Action::LOCATE: return "LOCATE"; case Action::DISTANCE: return "DISTANCE"; case Action::CAPTURE: return "CAPTURE"; case Action::VIEW: return "VIEW"; case Action::EXPOSURE: return "EXPOSURE"; case Action::INFER: return "INFER"; case Action::RECOG: return "RECOG"; case Action::SELECT: return "SELECT"; case Action::POSE: return "POSE"; case Action::REGISTER: return "REGISTER"; case Action::GENERATE: return "GENERATE"; case Action::FILTER: return "FILTER"; case Action::SEGMENT: return "SEGMENT"; case Action::PROJECT: return "PROJECT"; case Action::TRANSFORM: return "TRANSFORM"; case Action::FK: return "FK"; case Action::IK: return "IK"; case Action::LIMIT: return "LIMIT"; case Action::SINGULAR: return "SINGULAR"; case Action::VACUUM: return "VACUUM"; case Action::SUPPORT: return "SUPPORT"; case Action::CLAMP: return "CLAMP"; case Action::PICK: return "PICK"; case Action::PLACE: return "PLACE"; case Action::UNLOAD: return "UNLOAD"; case Action::LOAD_CARGO: return "LOAD_CARGO"; case Action::CYCLE: return "CYCLE"; } return "UNKNOWN"; }
enum class State { START, RUNNING, SENT, WAIT, SUCCESS, END, FAILED, RETRY, TIMEOUT, SKIP, WARNING, DATA, TIMING };
inline const char* name(State v) { switch(v) { case State::START: return "START"; case State::RUNNING: return "RUNNING"; case State::SENT: return "SENT"; case State::WAIT: return "WAIT"; case State::SUCCESS: return "SUCCESS"; case State::END: return "END"; case State::FAILED: return "FAILED"; case State::RETRY: return "RETRY"; case State::TIMEOUT: return "TIMEOUT"; case State::SKIP: return "SKIP"; case State::WARNING: return "WARNING"; case State::DATA: return "DATA"; case State::TIMING: return "TIMING"; } return "UNKNOWN"; }
// V2.1 显示模式：文件始终为纯文本；PRETTY 仅在控制台启用颜色。
enum class LogFormat { COMPACT, READABLE, PRETTY, INDUSTRIAL, INDUSTRIAL_CONSOLE, NOTEPAD, ENHANCED };
// V2.2：工业分层文件模式及紧凑彩色控制台模式。
LOGGER_API void setTreeStyle(bool enabled); // 参数树形缩进

LOGGER_API void setFileFormat(LogFormat format);
LOGGER_API void setConsoleFormat(LogFormat format);
LOGGER_API void setConsoleColor(bool enabled);
LOGGER_API void setRecordSpacing(bool enabled);
// 参数分行默认开启：自由文本与参数值中的分隔符无法可靠区分。
// 如需保留分隔符可关闭，并在格式字符串中显式使用 \n；开启后将所有 " | " 视为分行标记。
LOGGER_API void setParameterLineBreak(bool enabled);
// 默认输出全部等级；仅影响结构化日志，不改变旧接口。
LOGGER_API void setMinLevel(Level level);
LOGGER_API bool enabled(Level level);
// 使用原有命名实例；默认 system / plc / error。
LOGGER_API void configureRouting(const std::string& systemName = "system", const std::string& plcName = "plc", const std::string& errorName = "error");
LOGGER_API void writeStructured(Level level, Module module, Action action, State state, const std::string& message);
class ScopeTimer;
class ModuleLogger {
    Module module_;
public:
    explicit ModuleLogger(Module m): module_(m) {}
    template<class... Args> void write(Level l, Action a, State s, const char* fmt, Args&&... args) const {
        if (!enabled(l)) return;
        // 参数仅格式化一次；复用旧版格式化逻辑。
        writeStructured(l, module_, a, s, SystemLogger::instance().formatMessage(fmt, std::forward<Args>(args)...));
    }
    template<class... Args> void start(Action a, const char* fmt, Args&&... args) const { write(Level::INFO, a, State::START, fmt, std::forward<Args>(args)...); }
    template<class... Args> void run(Action a, const char* fmt, Args&&... args) const { write(Level::DEBUG, a, State::RUNNING, fmt, std::forward<Args>(args)...); }
    template<class... Args> void sent(Action a, const char* fmt, Args&&... args) const { write(Level::INFO, a, State::SENT, fmt, std::forward<Args>(args)...); }
    template<class... Args> void wait(Action a, const char* fmt, Args&&... args) const { write(Level::INFO, a, State::WAIT, fmt, std::forward<Args>(args)...); }
    template<class... Args> void ok(Action a, const char* fmt, Args&&... args) const { write(Level::INFO, a, State::SUCCESS, fmt, std::forward<Args>(args)...); }
    template<class... Args> void end(Action a, const char* fmt, Args&&... args) const { write(Level::INFO, a, State::END, fmt, std::forward<Args>(args)...); }
    template<class... Args> void fail(Action a, const char* fmt, Args&&... args) const { write(Level::ERROR_LEVEL, a, State::FAILED, fmt, std::forward<Args>(args)...); }
    template<class... Args> void retry(Action a, const char* fmt, Args&&... args) const { write(Level::WARN, a, State::RETRY, fmt, std::forward<Args>(args)...); }
    template<class... Args> void timeout(Action a, const char* fmt, Args&&... args) const { write(Level::ERROR_LEVEL, a, State::TIMEOUT, fmt, std::forward<Args>(args)...); }
    template<class... Args> void skip(Action a, const char* fmt, Args&&... args) const { write(Level::INFO, a, State::SKIP, fmt, std::forward<Args>(args)...); }
    template<class... Args> void warn(Action a, const char* fmt, Args&&... args) const { write(Level::WARN, a, State::WARNING, fmt, std::forward<Args>(args)...); }
    template<class... Args> void data(Action a, const char* fmt, Args&&... args) const { write(Level::DEBUG, a, State::DATA, fmt, std::forward<Args>(args)...); }
    template<class... Args> void time(Action a, const char* fmt, Args&&... args) const { write(Level::DEBUG, a, State::TIMING, fmt, std::forward<Args>(args)...); }
    ScopeTimer scopedTime(Action a, std::string label) const;
};
// 作用域计时：仅记录耗时，不代表动作成功；析构不抛异常。
class ScopeTimer {
    ModuleLogger logger_; Action action_; std::string label_;
    std::chrono::steady_clock::time_point begin_; bool active_ = true;
public:
    ScopeTimer(ModuleLogger l, Action a, std::string label): logger_(l), action_(a), label_(std::move(label)), begin_(std::chrono::steady_clock::now()) {}
    ScopeTimer(const ScopeTimer&) = delete;
    ScopeTimer& operator=(const ScopeTimer&) = delete;
    ScopeTimer(ScopeTimer&& o) noexcept: logger_(o.logger_), action_(o.action_), label_(std::move(o.label_)), begin_(o.begin_), active_(o.active_) { o.active_ = false; }
    ~ScopeTimer() noexcept { if (active_) { try { logger_.time(action_, "% | elapsed_ms=%", label_, std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin_).count()); } catch (...) {} } }
};
inline ScopeTimer ModuleLogger::scopedTime(Action a, std::string label) const { return ScopeTimer(*this,a,std::move(label)); }
struct LogHelper { static ModuleLogger module(Module m) { return ModuleLogger(m); } };
} // namespace logger_sdk
// 宏仅作为快捷入口；如项目已有同名宏，可禁用后使用对象接口。
#ifndef LOGGER_DISABLE_SHORT_MACROS
#define LOG_START(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::INFO)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).start(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_RUN(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::DEBUG)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).run(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_SENT(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::INFO)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).sent(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_WAIT(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::INFO)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).wait(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_OK(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::INFO)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).ok(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_END(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::INFO)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).end(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_FAIL(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::ERROR_LEVEL)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).fail(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_RETRY(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::WARN)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).retry(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_TIMEOUT(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::ERROR_LEVEL)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).timeout(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_SKIP(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::INFO)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).skip(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_WARN(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::WARN)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).warn(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_DATA(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::DEBUG)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).data(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG_TIME(mod, act, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::DEBUG)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).time(::logger_sdk::Action::act, __VA_ARGS__); } while (0)
#define LOG(level, mod, act, state, ...) do { if (::logger_sdk::enabled(::logger_sdk::Level::level)) ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).write(::logger_sdk::Level::level, ::logger_sdk::Action::act, ::logger_sdk::State::state, __VA_ARGS__); } while (0)
#define LOGGER_JOIN_IMPL(a,b) a##b
#define LOGGER_JOIN(a,b) LOGGER_JOIN_IMPL(a,b)
#define LOG_SCOPE_TIME(mod, act, label) auto LOGGER_JOIN(logger_scope_, __LINE__) = ::logger_sdk::LogHelper::module(::logger_sdk::Module::mod).scopedTime(::logger_sdk::Action::act, label)
#endif
