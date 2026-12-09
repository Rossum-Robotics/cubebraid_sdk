
# -*- coding: utf-8 -*-

"""
LoggerSDK Python Demo

功能：
1. 加载 C++ LoggerSDK 动态链接库
2. 初始化日志文件
3. 普通日志输出
4. Python 多参数格式化
5. XYZABC 六维位姿格式化
6. J1-J6 六轴关节角度格式化
7. dict / list / tuple 递归格式化
8. %% 百分号转义
9. 紧急停止日志
10. 多日志实例管理

注意：
Python 通过 C API 将最终字符串传递给 C++ SDK。
Python 对象的格式化在 Python 端完成。
"""


import os
import sys
import ctypes
import threading
from datetime import datetime

from pathlib import Path


# ============================================================
# 1. 机器人位姿结构体
# ============================================================

class Pose:
    """
    机器人 XYZABC 六维位姿

    XYZ：位置，单位 mm
    ABC：姿态，单位 °
    """

    def __init__(
        self,
        x=0.0,
        y=0.0,
        z=0.0,
        rx=0.0,
        ry=0.0,
        rz=0.0
    ):
        self.x = x
        self.y = y
        self.z = z

        self.rx = rx
        self.ry = ry
        self.rz = rz


# ============================================================
# 2. 机器人关节结构体
# ============================================================

class Joint:
    """
    机器人 J1-J6 六轴关节角度

    单位：°
    """

    def __init__(
        self,
        j1=0.0,
        j2=0.0,
        j3=0.0,
        j4=0.0,
        j5=0.0,
        j6=0.0
    ):
        self.j1 = j1
        self.j2 = j2
        self.j3 = j3

        self.j4 = j4
        self.j5 = j5
        self.j6 = j6


# ============================================================
# 3. Python 通用数据格式化
# ============================================================

def format_value(value):
    """
    将 Python 对象转换成日志可读字符串。

    支持：
    1. int / float
    2. bool
    3. str
    4. None
    5. Pose
    6. Joint
    7. dict
    8. list
    9. tuple
    """

    # --------------------------------------------------------
    # bool
    #
    # 与 C++ ostream 默认输出保持一致：
    # True  -> 1
    # False -> 0
    # --------------------------------------------------------

    if isinstance(value, bool):

        return "1" if value else "0"


    # --------------------------------------------------------
    # None
    # --------------------------------------------------------

    if value is None:

        return "None"


    # --------------------------------------------------------
    # 字符串
    # --------------------------------------------------------

    if isinstance(value, str):

        return value


    # --------------------------------------------------------
    # bytes
    # --------------------------------------------------------

    if isinstance(value, bytes):

        return value.decode(
            "utf-8",
            errors="replace"
        )


    # --------------------------------------------------------
    # Pose XYZABC 六维位姿
    # --------------------------------------------------------

    if isinstance(value, Pose):

        return (
            "Pose{"
            f"x={format_value(value.x)}, "
            f"y={format_value(value.y)}, "
            f"z={format_value(value.z)}, "
            f"rx={format_value(value.rx)}, "
            f"ry={format_value(value.ry)}, "
            f"rz={format_value(value.rz)}"
            "}"
        )


    # --------------------------------------------------------
    # Joint J1-J6 六轴关节角度
    # --------------------------------------------------------

    if isinstance(value, Joint):

        return (
            "Joint{"
            f"j1={format_value(value.j1)}, "
            f"j2={format_value(value.j2)}, "
            f"j3={format_value(value.j3)}, "
            f"j4={format_value(value.j4)}, "
            f"j5={format_value(value.j5)}, "
            f"j6={format_value(value.j6)}"
            "}"
        )


    # --------------------------------------------------------
    # 字典格式化
    #
    # 如果包含完整 XYZABC 字段：
    # 按 Pose 格式输出。
    #
    # 如果包含完整 J1-J6 字段：
    # 按 Joint 格式输出。
    #
    # 其他字典：
    # 按普通键值对格式输出。
    # --------------------------------------------------------

    if isinstance(value, dict):

        pose_keys = (
            "x", "y", "z",
            "rx", "ry", "rz"
        )

        joint_keys = (
            "j1", "j2", "j3",
            "j4", "j5", "j6"
        )


        # XYZABC 字典
        if all(key in value for key in pose_keys):

            return (
                "Pose{"
                + ", ".join(
                    f"{key}={format_value(value[key])}"
                    for key in pose_keys
                )
                + "}"
            )


        # J1-J6 字典
        if all(key in value for key in joint_keys):

            return (
                "Joint{"
                + ", ".join(
                    f"{key}={format_value(value[key])}"
                    for key in joint_keys
                )
                + "}"
            )


        # 普通字典
        items = []

        for key, item in value.items():

            items.append(
                f"{format_value(key)}: {format_value(item)}"
            )

        return "{" + ", ".join(items) + "}"


    # --------------------------------------------------------
    # list 列表递归格式化
    # --------------------------------------------------------

    if isinstance(value, list):

        return (
            "["
            + ", ".join(
                format_value(item)
                for item in value
            )
            + "]"
        )


    # --------------------------------------------------------
    # tuple 元组递归格式化
    # --------------------------------------------------------

    if isinstance(value, tuple):

        content = ", ".join(
            format_value(item)
            for item in value
        )

        # 单元素元组需要保留逗号
        if len(value) == 1:

            content += ","

        return "(" + content + ")"


    # --------------------------------------------------------
    # 其他基础类型
    # --------------------------------------------------------

    return str(value)


# ============================================================
# 4. Python 多参数格式化
# ============================================================

def format_message(format_string, *args):
    """
    实现与 C++ LoggerSDK 类似的格式化规则。

    %  ：替换一个参数
    %% ：输出百分号

    示例：

    format_message(
        "机器人速度: %，目标位姿: %，关节角度: %",
        50.5,
        pose,
        joint
    )
    """

    if format_string is None:

        return "<null format>"

    format_string = str(format_string)

    result = []

    arg_index = 0

    i = 0

    while i < len(format_string):

        char = format_string[i]

        if char == "%":

            # --------------------------------------------
            # %% 百分号转义
            # --------------------------------------------

            if (
                i + 1 < len(format_string)
                and format_string[i + 1] == "%"
            ):

                result.append("%")

                i += 2

                continue


            # --------------------------------------------
            # % 参数占位符
            # --------------------------------------------

            if arg_index < len(args):

                result.append(
                    format_value(args[arg_index])
                )

                arg_index += 1

            else:

                # 没有对应参数时保留原占位符
                result.append("%")

            i += 1

            continue


        result.append(char)

        i += 1


    return "".join(result)


# ============================================================
# 5. LoggerSDK Python 包装类
# ============================================================

class LoggerSDK:
    """
    Python 端 C++ LoggerSDK 包装类

    通过 ctypes 调用 C API。
    """

    def __init__(self, lib_path):

        self._dll_dir_handle = None

        lib_path = Path(lib_path).expanduser().resolve()

        if not lib_path.exists():

            raise FileNotFoundError(
                f"找不到动态库文件: {lib_path}"
            )


        # ----------------------------------------------------
        # Windows 动态库依赖目录
        # ----------------------------------------------------

        if (
            sys.platform.startswith("win") and
            hasattr(os, "add_dll_directory")
        ):

            self._dll_dir_handle = os.add_dll_directory(
                str(lib_path.parent)
            )


        # ----------------------------------------------------
        # 加载 C++ 动态链接库
        # ----------------------------------------------------

        self._lib = ctypes.CDLL(
            str(lib_path)
        )


        # ----------------------------------------------------
        # 设置 logger_init 函数签名
        # ----------------------------------------------------

        self._lib.logger_init.argtypes = [
            ctypes.c_char_p,
            ctypes.c_char_p
        ]

        self._lib.logger_init.restype = None


        # ----------------------------------------------------
        # 设置 logger_log 函数签名
        # ----------------------------------------------------

        self._lib.logger_log.argtypes = [
            ctypes.c_char_p,
            ctypes.c_char_p
        ]

        self._lib.logger_log.restype = None


        # ----------------------------------------------------
        # 设置 logger_emergency_stop 函数签名
        # ----------------------------------------------------

        self._lib.logger_emergency_stop.argtypes = [
            ctypes.c_char_p,
            ctypes.c_char_p
        ]

        self._lib.logger_emergency_stop.restype = None


    # ========================================================
    # 6. 初始化日志
    # ========================================================

    def init(
        self,
        log_path,
        instance_name="systemlogger"
    ):
        """
        初始化日志实例。

        参数：
        log_path：日志文件路径
        instance_name：日志实例名称
        """

        name_bytes = str(instance_name).encode("utf-8")

        path_bytes = str(log_path).encode("utf-8")

        self._lib.logger_init(
            name_bytes,
            path_bytes
        )


    # ========================================================
    # 7. 普通日志
    # ========================================================

    def log(
        self,
        msg,
        instance_name="systemlogger"
    ):
        """
        写入普通日志。

        Python 对象需要先格式化成字符串。
        """

        name_bytes = str(instance_name).encode("utf-8")

        msg_bytes = str(msg).encode("utf-8")

        self._lib.logger_log(
            name_bytes,
            msg_bytes
        )


    # ========================================================
    # 8. 格式化日志
    # ========================================================

    def log_format(
        self,
        format_string,
        *args,
        instance_name="systemlogger"
    ):
        """
        支持 Python 对象的多参数日志格式化。

        示例：

        logger.log_format(
            "机器人速度: %，目标位姿: %，关节角度: %",
            50.5,
            target_pose,
            target_joint
        )
        """

        msg = format_message(
            format_string,
            *args
        )

        self.log(
            msg,
            instance_name
        )


    # ========================================================
    # 9. 紧急停止日志
    # ========================================================

    def emergency_stop(
        self,
        reason,
        instance_name="systemlogger"
    ):
        """
        写入紧急停止日志。

        reason 为已经格式化好的字符串。
        """

        name_bytes = str(instance_name).encode("utf-8")

        reason_bytes = str(reason).encode("utf-8")

        self._lib.logger_emergency_stop(
            name_bytes,
            reason_bytes
        )


    # ========================================================
    # 10. 格式化紧急停止日志
    # ========================================================

    def emergency_stop_format(
        self,
        reason_format,
        *args,
        instance_name="systemlogger"
    ):
        """
        支持紧急停止原因的多参数格式化。

        示例：

        logger.emergency_stop_format(
            "电机过载，当前位姿: %，当前关节角度: %",
            current_pose,
            current_joint
        )
        """

        reason = format_message(
            reason_format,
            *args
        )

        self.emergency_stop(
            reason,
            instance_name
        )


# V2.3 Python 适配层：公开 C API 仍只有三个旧接口。
# 普通日志继续调用动态库；结构化日志由 Python 独立渲染和分流，
# 避免旧 C API 重复打印控制台及产生不同时间戳。
class StructuredLogger:
    LEVELS = {"DEBUG": 0, "INFO": 1, "WARN": 2, "ERROR": 3}
    MODULES = set("SYS CFG AGV ROBOT PLC CAM VIS PCD KIN GRIP SENSOR TASK".split())
    ACTIONS = set("INIT CONNECT DISCONNECT LOGIN LOAD SAVE READ WRITE SEND RECV SWITCH CHECK RESET RUN STOP TIME MOVE_POSE MOVE_JOINT HOME ARRIVE MOVE NAV LOCATE DISTANCE CAPTURE VIEW EXPOSURE INFER RECOG SELECT POSE REGISTER GENERATE FILTER SEGMENT PROJECT TRANSFORM FK IK LIMIT SINGULAR VACUUM SUPPORT CLAMP PICK PLACE UNLOAD LOAD_CARGO CYCLE".split())
    STATES = dict(START="INFO", RUNNING="DEBUG", SENT="INFO", WAIT="INFO", SUCCESS="INFO", END="INFO", FAILED="ERROR", RETRY="WARN", TIMEOUT="ERROR", SKIP="INFO", WARNING="WARN", DATA="DEBUG", TIMING="DEBUG")

    # 所有适配层实例共享锁，确保 Python 结构化记录整体写入。
    _lock = threading.RLock()
    FORMATS = {"COMPACT", "READABLE", "PRETTY", "INDUSTRIAL", "INDUSTRIAL_CONSOLE", "NOTEPAD", "ENHANCED"}
    COLORS = {"DEBUG": "90", "INFO": "32", "WARN": "33", "ERROR": "31"}

    def __init__(self, sdk, directory):
        self.sdk = sdk
        self.directory = Path(directory)
        self.min_level = "DEBUG"
        self.file_format = "NOTEPAD"
        self.console_format = "ENHANCED"
        self.color = True
        self.spacing = True
        self.tree = True
        self.split = True

    def set_min_level(self, level):
        if level not in self.LEVELS:
            raise ValueError(level)
        with self._lock:
            self.min_level = level

    def set_file_format(self, mode):
        if mode not in self.FORMATS:
            raise ValueError(mode)
        with self._lock:
            self.file_format = mode

    def set_console_format(self, mode):
        if mode not in self.FORMATS:
            raise ValueError(mode)
        with self._lock:
            self.console_format = mode

    def set_console_color(self, enabled):
        with self._lock:
            self.color = bool(enabled)

    def set_record_spacing(self, enabled):
        with self._lock:
            self.spacing = bool(enabled)

    def set_parameter_line_break(self, enabled):
        with self._lock:
            self.split = bool(enabled)

    def set_tree_style(self, enabled):
        # ASCII 树形参数标记，兼容普通文本查看器。
        with self._lock:
            self.tree = bool(enabled)

    def _render(self, fields, message, mode, stamp=None):
        # V2.3：纯文本分层，正文参数同行；保留旧模式。
        if mode in {"NOTEPAD", "ENHANCED"}:
            import re
            level, module, action, state = fields
            title = {"ERROR": "ERROR", "WARN": "WARNING"}.get(level, "")
            if not title and module == "TASK" and action == "CYCLE" and state in {"START", "END"}:
                title = "TASK " + state
            body = []
            depth = 0
            quoted = escaped = False
            i = 0
            while i < len(message):
                ch = message[i]
                match = re.match(r" \| ([A-Za-z0-9_]+) *= *", message[i:]) if self.split and not quoted and depth == 0 and message.startswith(" | ", i) else None
                if match:
                    body.append("，" + match.group(1) + " = ")
                    i += match.end()
                    continue
                if ch == '"' and not escaped:
                    quoted = not quoted
                if not quoted:
                    if ch in "{[(": depth += 1
                    elif ch in "}])" and depth: depth -= 1
                escaped = ch == "\\" and not escaped
                body.append({"\n": "\\n", "\r": "\\r"}.get(ch, f"\\x{ord(ch):02X}" if ord(ch)<32 or ord(ch)==127 else ch))
                i += 1
            record = f"[{stamp}] [{level}] {module}.{action} / {state}\n    " + "".join(body)
            if title:
                n = (52-len(title)-2)//2
                record = "="*n + " " + title + " " + "="*(52-n-len(title)-2) + "\n" + record + "\n" + "="*52
            return record + "\n" + ("\n" if self.spacing else "")
        # 与 C++ V2.3 的列宽、控制字符转义和换行规则保持一致。
        compact = mode == "COMPACT"
        header = ("" if compact else " ").join(
            f"[{v if compact else v.ljust(w)}]"
            for v, w in zip(fields, (7, 7, 12, 8)))
        industrial = mode in {"INDUSTRIAL", "INDUSTRIAL_CONSOLE"}
        if industrial:
            level, module, action, state = fields
            header = f"| {level:5} | {module + '.' + action:19} | {state:8}"
        if not compact:
            message = message.replace("\r\n", "\n")
            if self.split:
                message = message.replace(" | ", "\n+- " if industrial and self.tree else "\n")
        body = []
        for ch in message:
            if ch == "\n":
                body.append("\\n" if compact else "\n    ")
            elif ch == "\r":
                body.append("\\r")
            elif ord(ch) < 32 or ord(ch) == 127:
                body.append(f"\\x{ord(ch):02X}")
            else:
                body.append(ch)
        marker = {"ERROR": "[!] ", "WARN": "[~] "}.get(fields[0], "") if industrial else ""
        separator = " | " if mode == "INDUSTRIAL_CONSOLE" else " " if compact else "\n    "
        return header + separator + marker + "".join(body) + "\n" + ("\n" if not compact and self.spacing else "")

    def _print(self, record, level):
        # 重定向、NO_COLOR 或不支持颜色的终端自动使用纯文本。
        color = (self.color and self.console_format in {"PRETTY", "INDUSTRIAL_CONSOLE", "ENHANCED"}
                 and sys.stdout.isatty() and "NO_COLOR" not in os.environ)
        if sys.platform.startswith("win"):
            # Windows 尝试启用虚拟终端处理；失败则退化为纯文本。
            if color:
                try:
                    from ctypes import wintypes
                    kernel = ctypes.windll.kernel32
                    kernel.GetStdHandle.argtypes = [wintypes.DWORD]
                    kernel.GetStdHandle.restype = wintypes.HANDLE
                    kernel.GetConsoleMode.argtypes = [wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD)]
                    kernel.SetConsoleMode.argtypes = [wintypes.HANDLE, wintypes.DWORD]
                    handle = kernel.GetStdHandle(-11 & 0xffffffff)
                    mode = wintypes.DWORD()
                    color = bool(kernel.GetConsoleMode(handle, ctypes.byref(mode)) and
                                 kernel.SetConsoleMode(handle, mode.value | 4))
                except (OSError, AttributeError):
                    color = False
        else:
            color = color and os.environ.get("TERM", "dumb") != "dumb"
        sys.stdout.write(f"\033[{self.COLORS[level]}m{record}\033[0m" if color else record)
        sys.stdout.flush()

    def write(self, module, action, state, fmt, *args, level=None):
        if module not in self.MODULES or action not in self.ACTIONS or state not in self.STATES:
            raise ValueError("无效模块、动作或状态")
        level = self.STATES[state] if level is None else level
        with self._lock:
            if self.LEVELS[level] < self.LEVELS[self.min_level]:
                return
            msg = format_message(fmt, *args)
            now = datetime.now()
            stamp = now.strftime("%Y-%m-%d %H:%M:%S.%f")[:-3]
            def prefix(mode):
                if mode in {"NOTEPAD", "ENHANCED"}: return ""
                return stamp + " " if mode.startswith("INDUSTRIAL") else "[" + stamp + "] "
            fields = (level, module, action, state)
            record = prefix(self.file_format) + self._render(fields, msg, self.file_format, stamp)
            folder = self.directory / now.strftime("%Y%m%d")
            folder.mkdir(parents=True, exist_ok=True)
            names = ["system"]
            if module == "PLC":
                names.append("plc")
            if level == "ERROR":
                names.append("error")
            # 三路文件共用同一时间戳，控制台仅输出一次。
            for name in names:
                with (folder / (name + ".log")).open("a", encoding="utf-8") as stream:
                    stream.write(record)
            self._print(prefix(self.console_format) + self._render(fields, msg, self.console_format, stamp), level)


# ============================================================
# 11. Python Demo 主程序
# ============================================================

if __name__ == "__main__":

    try:

        # ----------------------------------------------------
        # 获取当前脚本所在目录
        # ----------------------------------------------------

        BASE_DIR = Path(__file__).resolve().parent


        # ----------------------------------------------------
        # 动态库路径配置
        #
        # 优先使用环境变量 LOGGER_SDK_LIB。
        # 未指定时根据操作系统使用默认路径。
        # ----------------------------------------------------

        custom_lib = os.environ.get(
            "LOGGER_SDK_LIB"
        )

        if custom_lib:

            dll_path = Path(
                custom_lib
            ).expanduser().resolve()

        elif sys.platform.startswith("win"):

            dll_path = (
                BASE_DIR / "../bin/LoggerSDK.dll"
            ).resolve()

        elif sys.platform.startswith("linux"):

            dll_path = (
                BASE_DIR / "../lib/linux/libLoggerSDK.so"
            ).resolve()

        else:

            raise RuntimeError(
                f"当前系统暂不支持: {sys.platform}"
            )


        # ----------------------------------------------------
        # 检查动态库
        # ----------------------------------------------------

        if not dll_path.exists():

            raise FileNotFoundError(
                f"找不到动态链接库: {dll_path}"
            )


        # ----------------------------------------------------
        # 初始化 SDK
        # ----------------------------------------------------

        logger = LoggerSDK(dll_path)


        # ====================================================
        # 11.1 初始化默认日志实例
        # ====================================================

        logger.init(
            BASE_DIR / "log/logger_demo.log"
        )

        logger.log(
            "========================================"
        )

        logger.log(
            "Python LoggerSDK V2.3 功能测试开始"
        )

        logger.log(
            "========================================"
        )


        # ====================================================
        # 11.2 普通文本日志
        # ====================================================

        logger.log(
            "Python SDK 连接成功，控制节点已启动！"
        )


        # ====================================================
        # 11.3 基础数据类型
        # ====================================================

        task_id = 1001

        robot_speed = 50.5

        robot_connected = True

        task_name = "机器人自动卸货"


        logger.log_format(
            "任务编号: %",
            task_id
        )

        logger.log_format(
            "机器人运行速度: % mm/s",
            robot_speed
        )

        logger.log_format(
            "机器人连接状态: %",
            robot_connected
        )

        logger.log_format(
            "当前任务名称: %",
            task_name
        )


        # ====================================================
        # 11.4 XYZABC 六维位姿
        # ====================================================

        current_pose = Pose(
            100.0,
            200.0,
            800.0,
            0.0,
            90.0,
            180.0
        )

        target_pose = Pose(
            58.972,
            674.047,
            1450.0,
            80.0,
            160.0,
            180.0
        )


        logger.log_format(
            "机器人当前位姿: %",
            current_pose
        )

        logger.log_format(
            "机器人先运动到顶吸转侧吸过渡点(位姿): %",
            target_pose
        )


        # ====================================================
        # 11.5 J1-J6 六轴关节角度
        # ====================================================

        current_joint = Joint(
            0.0,
            -30.0,
            60.0,
            0.0,
            45.0,
            90.0
        )

        target_joint = Joint(
            10.5,
            -45.0,
            75.0,
            20.0,
            60.0,
            180.0
        )


        logger.log_format(
            "机器人当前关节角度: %",
            current_joint
        )

        logger.log_format(
            "机器人目标关节角度: %",
            target_joint
        )


        # ====================================================
        # 11.6 Pose 与 Joint 混合输出
        # ====================================================

        logger.log_format(
            "机器人当前位姿: %，当前关节角度: %",
            current_pose,
            current_joint
        )

        logger.log_format(
            "任务编号: %，目标位姿: %，目标关节角度: %",
            task_id,
            target_pose,
            target_joint
        )


        # ====================================================
        # 11.7 Python 字符串格式化
        # ====================================================

        logger.log_format(
            "字符串字面量测试: %",
            "Hello LoggerSDK"
        )

        logger.log_format(
            "百分号字符串测试: %",
            "%"
        )


        # ====================================================
        # 11.8 list 列表
        # ====================================================

        sensor_ids = [
            101,
            102,
            105,
            208
        ]

        joint_angles = [
            10.0,
            20.0,
            30.0,
            40.0,
            50.0,
            60.0
        ]


        logger.log_format(
            "在线传感器列表: %",
            sensor_ids
        )

        logger.log_format(
            "机器人六轴关节角度数组: %",
            joint_angles
        )


        # ====================================================
        # 11.9 Pose 列表
        # ====================================================

        pose_list = [
            current_pose,
            target_pose,

            Pose(
                200.0,
                300.0,
                1200.0,
                90.0,
                0.0,
                180.0
            )
        ]

        logger.log_format(
            "机器人规划位姿列表: %",
            pose_list
        )


        # ====================================================
        # 11.10 Joint 列表
        # ====================================================

        joint_list = [
            current_joint,
            target_joint,

            Joint(
                15.0,
                -20.0,
                35.0,
                45.0,
                60.0,
                90.0
            )
        ]

        logger.log_format(
            "机器人规划关节角度列表: %",
            joint_list
        )


        # ====================================================
        # 11.11 嵌套 Joint 容器
        # ====================================================

        joint_groups = [

            [
                current_joint,
                target_joint
            ],

            [
                Joint(
                    5.0,
                    10.0,
                    15.0,
                    20.0,
                    25.0,
                    30.0
                )
            ]

        ]

        logger.log_format(
            "机器人分组关节运动数据: %",
            joint_groups
        )


        # ====================================================
        # 11.12 嵌套轨迹数据
        # ====================================================

        trajectory = [

            [100.0, 200.0, 300.0],

            [150.0, 250.0, 350.0],

            [200.0, 300.0, 400.0]

        ]

        logger.log_format(
            "机器人运动轨迹数据: %",
            trajectory
        )


        # ====================================================
        # 11.13 普通字典
        # ====================================================

        sensor_data = {
            "temperature": 24.5,
            "pressure": 1.25,
            "voltage": 24.0
        }

        logger.log_format(
            "传感器采集数据: %",
            sensor_data
        )


        # ====================================================
        # 11.14 字典形式的 Pose
        # ====================================================

        pose_dict = {
            "x": 58.972,
            "y": 674.047,
            "z": 1450.0,
            "rx": 80.0,
            "ry": 160.0,
            "rz": 180.0
        }

        logger.log_format(
            "字典形式的机器人位姿: %",
            pose_dict
        )


        # ====================================================
        # 11.15 字典形式的 Joint
        # ====================================================

        joint_dict = {
            "j1": 10.5,
            "j2": -45.0,
            "j3": 75.0,
            "j4": 20.0,
            "j5": 60.0,
            "j6": 180.0
        }

        logger.log_format(
            "字典形式的机器人关节角度: %",
            joint_dict
        )


        # ====================================================
        # 11.16 tuple 元组
        # ====================================================

        joint_tuple = (
            10.0,
            20.0,
            30.0,
            40.0,
            50.0,
            60.0
        )

        logger.log_format(
            "机器人关节角度元组: %",
            joint_tuple
        )


        # ====================================================
        # 11.17 百分号转义
        # ====================================================

        logger.log_format(
            "当前任务完成率: 100%%"
        )

        logger.log_format(
            "机器人负载率: 85%%，剩余容量: 15%%"
        )


        # ====================================================
        # 11.18 紧急停止日志
        # ====================================================

        logger.emergency_stop_format(
            "检测到机器人运行异常，当前位姿: %，当前关节角度: %",
            current_pose,
            current_joint
        )


        # ====================================================
        # 11.19 独立网络日志实例
        # ====================================================

        logger.init(
            BASE_DIR / "log/network_demo.log",
            instance_name="netlogger"
        )

        logger.log(
            "网络模块连接就绪，监听端口: 8080",
            instance_name="netlogger"
        )

        logger.log_format(
            "网络连接状态: %，延迟: % ms",
            True,
            12.5,
            instance_name="netlogger"
        )


        # ====================================================
        # 11.20 测试完成
        # ====================================================

        logger.log(
            "========================================"
        )

        logger.log(
            "Python LoggerSDK V2.3 功能测试完成"
        )

        logger.log(
            "========================================"
        )


        # 11.21 V2.3 Python 适配层示例（模拟事件）
        structured = StructuredLogger(logger, BASE_DIR / "log")
        # 显式展示推荐配置；默认值相同，可省略。
        structured.set_file_format("NOTEPAD")
        structured.set_console_format("ENHANCED")
        structured.set_console_color(True)
        structured.set_record_spacing(True)
        structured.set_parameter_line_break(True)
        structured.write("SYS", "INIT", "START", "Demo初始化开始")
        structured.write("SYS", "INIT", "SUCCESS", "Demo初始化完成")
        structured.write("TASK", "CYCLE", "START", "模拟任务开始 | task_id=%", task_id)
        structured.write("ROBOT", "MOVE_POSE", "SENT", "模拟发送 | target_pose=%", target_pose)
        structured.write("ROBOT", "MOVE_POSE", "WAIT", "模拟等待反馈")
        structured.write("ROBOT", "MOVE_POSE", "SUCCESS", "模拟到位 | pose=%", target_pose)
        structured.write("PLC", "SEND", "RETRY", "模拟重发 | attempt=%", 1)
        structured.write("PLC", "RECV", "TIMEOUT", "模拟接收超时")
        structured.write("VIS", "RECOG", "FAILED", "模拟识别失败")
        structured.write("ROBOT", "READ", "DATA", "机器人状态 | pose=% | joint=%", current_pose, current_joint)
        structured.set_min_level("INFO")
        structured.write("SYS", "CHECK", "DATA", "FILTERED_DEBUG_MARKER")
        structured.write("SYS", "CHECK", "SUCCESS", "INFO_VISIBLE_MARKER")
        structured.set_min_level("DEBUG")
        structured.write("TASK", "CYCLE", "END", "模拟任务结束 | task_id=%", task_id)
        # 11.22 历史及工业显示模式切换及参数分行开关。
        structured.set_file_format("COMPACT")
        structured.set_console_format("COMPACT")
        structured.write("SYS", "CHECK", "DATA", "COMPACT 示例 | value=%", 100)
        structured.set_file_format("READABLE")
        structured.set_console_format("READABLE")
        structured.set_console_color(False)
        structured.set_record_spacing(True)
        structured.set_parameter_line_break(False)
        structured.write("SYS", "CHECK", "SUCCESS", "保留分隔符 A | B\n显式换行示例")
        # 恢复推荐配置。
        structured.set_file_format("NOTEPAD")
        structured.set_tree_style(True)
        structured.set_console_format("ENHANCED")
        structured.set_console_color(True)
        structured.set_record_spacing(True)
        structured.set_parameter_line_break(True)
        structured.write("ROBOT", "READ", "DATA", "机器人状态 | pose=% | joint=% | speed=%",
                         current_pose, current_joint, robot_speed)

    except Exception as e:

        print(
            f"调用 LoggerSDK 过程发生错误: {e}"
        )

        sys.exit(1)
