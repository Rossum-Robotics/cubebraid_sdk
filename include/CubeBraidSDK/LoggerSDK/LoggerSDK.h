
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
