import can
import logging
import json
import webview
import os
import sys
import atexit
import threading
from time import monotonic
from control_state import COMMANDS as _CONTROL_CODES, fire_status as _fire_status
from queue import Queue, Empty
from data_storage import DataStorage, alarm_flags

import can.interfaces.pcan
import can.interfaces.pcan.pcan

IS_FROZEN = getattr(sys, "frozen", False)
Exe_Dir = os.path.dirname(sys.executable) if IS_FROZEN else os.path.abspath(".")
DATA_DIR_NAME = "data"
Data_Dir = os.path.join(Exe_Dir, DATA_DIR_NAME)
if IS_FROZEN:
    os.chdir(Exe_Dir)

if hasattr(os, "add_dll_directory"):
    os.add_dll_directory(Exe_Dir)
    # onefile 模式下 DLL 解压到 _MEIPASS 临时目录
    _meipass = getattr(sys, "_MEIPASS", None)
    if _meipass:
        os.add_dll_directory(_meipass)


def Resource_Path(rel_path: str) -> str:
    """只读资源（HTML/JS/图片），PyInstaller 解压到 _MEIPASS。"""
    base = getattr(sys, "_MEIPASS", os.path.abspath("."))
    return os.path.join(base, rel_path)


def ensure_data_dir() -> str:
    os.makedirs(Data_Dir, exist_ok=True)
    return Data_Dir


def Data_Path(filename: str) -> str:
    """可写数据文件，落在 exe 同级 data 子目录。"""
    return os.path.join(ensure_data_dir(), filename)


def migrate_legacy_data_files():
    """兼容旧版：将 exe 同级的数据文件迁入 data 子目录。"""
    ensure_data_dir()
    for name in ("history.json", "notes.json", "app.log"):
        old_path = os.path.join(Exe_Dir, name)
        new_path = os.path.join(Data_Dir, name)
        if os.path.isfile(old_path) and not os.path.exists(new_path):
            try:
                os.replace(old_path, new_path)
            except OSError as exc:
                logging.getLogger(__name__).warning("迁移 %s 失败: %s", name, exc)


def setup_runtime_logging():
    """打包后无控制台，写入 data/app.log 便于长期运维排查。"""
    ensure_data_dir()
    handlers = [logging.StreamHandler()]
    if IS_FROZEN:
        handlers.append(
            logging.FileHandler(Data_Path("app.log"), encoding="utf-8")
        )
    logging.basicConfig(
        level=logging.INFO,
        format="%(asctime)s [%(levelname)s] %(message)s",
        handlers=handlers,
        force=True,
    )


setup_runtime_logging()
logger = logging.getLogger(__name__)
DEBUG_CAN = not IS_FROZEN
CAN_QUEUE_MAX = 500

# 静音 python-can 的所有 backend 各种警告
logging.getLogger("can").setLevel(logging.CRITICAL)
logging.getLogger("can.interfaces").setLevel(logging.CRITICAL)
logging.getLogger("can.interfaces.pcan").setLevel(logging.CRITICAL)
logging.getLogger("can.interfaces.socketcan").setLevel(logging.CRITICAL)
logging.getLogger("can.interfaces.kvaser").setLevel(logging.CRITICAL)
logging.getLogger("can.detect_available_configs").setLevel(logging.CRITICAL)


class CANInterface:
    def __init__(self,data_storage=None):
        self.bus = None
        self.notifier = None
        self.reader = None
        self.is_connected = False    
        self.data_storage = data_storage
        self.pcan_info = {}
        self._connection_lock = threading.RLock()
        self._listener_token = None
        
        # 初始化默认值，即使没有检测到PCAN设备
        self.channel = ''
        self.device_name = ''
        self.bitrate = 250000  # 默认波特率250000   
        self.interface = ''
        self.fd = False  # 默认不使用CAN FD
        
        self.data_queue = Queue()   # 用于存放接收到的 CAN 帧（已经整理成 dict）
        self.latest_frame = None   # 用于存放最新解析的 CAN 帧
        

    def _select_pcan(self, device, devices):
        self.channel = device["Channel"]
        self.device_name = device["Device_name"]
        self.interface = device["Interface"]
        self.pcan_info = {**device, "devices": devices}

    def search_pcan_devices(self):
        """仅在未连接时扫描。通道名唯一，同型号 USB 适配器的设备名可能相同。"""
        with self._connection_lock:
            if self.is_connected:
                return self.pcan_info
            configs = can.detect_available_configs(interfaces=["pcan"])
            devices = [
                {"Channel": cfg["channel"],
                 "Device_name": cfg.get("device_name") or cfg["channel"],
                 "Interface": "pcan"}
                for cfg in configs if cfg.get("interface") == "pcan" and cfg.get("channel")
            ]
            if not devices:
                self.pcan_info = {}
                self.channel = self.device_name = self.interface = ""
                return {}
            selected = next((d for d in devices if d["Channel"] == self.channel), devices[0])
            self._select_pcan(selected, devices)
            if len(devices) > 1:
                self.pcan_info["warning"] = f"检测到 {len(devices)} 个 PCAN 通道，请核对所选通道"
            return self.pcan_info

    def connect(self, port_name=None):
        with self._connection_lock:
            if self.is_connected:
                return {"status": "Error", "error": "已经连接到 PCAN 设备"}
            if not self.pcan_info:
                try:
                    self.search_pcan_devices()
                except Exception as e:
                    return {"status": "Error", "error": f"扫描 PCAN 失败: {e}"}
            if port_name:
                devices = self.pcan_info.get("devices", [])
                device = next((d for d in devices if d["Channel"] == port_name), None)
                if not device:
                    # 兼容旧页面传设备名的方式，仅当设备名唯一时接受。
                    matches = [d for d in devices if d["Device_name"] == port_name]
                    if len(matches) != 1:
                        return {"status": "Error", "error": "请重新扫描并选择有效的 PCAN 通道"}
                    device = matches[0]
                self._select_pcan(device, devices)
            return self._open_bus()

    def _open_bus(self):
        if not self.pcan_info:
            return {"status": "Error", "error": "未检测到 PCAN 设备，无法连接"}
        try:
            self.bus = can.Bus(
                channel=self.channel, interface=self.interface, bitrate=self.bitrate, fd=self.fd
            )
            self.is_connected = True
            listener = self.start_notifier()
            if listener.get("status") != "Connected":
                raise RuntimeError(listener.get("error") or "CAN 接收监听器启动失败")
            logger.info("PCAN 已连接 %s (%s)", self.device_name, self.channel)
            return {"status": "Connected"}
        except Exception as exc:
            self.disconnect()
            return {"status": "Error", "error": str(exc)}

    def disconnect(self):
        with self._connection_lock:
            self.is_connected = False
            self._listener_token = None
            errors = []
            for instance, method in ((self.notifier, "stop"), (self.bus, "shutdown")):
                if instance is not None:
                    try:
                        getattr(instance, method)()
                    except Exception as exc:
                        errors.append(str(exc))
            self.notifier = self.bus = self.reader = None
            if self.data_storage is not None:
                self.data_storage.mark_all_boards_offline()
            if errors:
                return {"status": "Error", "error": "；".join(errors)}
            return {"status": "Disconnected"}

    def _check_receiver(self):
        """接收线程报告错误后立刻失效本会话数据，不让发送端继续使用旧状态。"""
        with self._connection_lock:
            error = getattr(self.notifier, "exception", None)
            if self.is_connected and isinstance(error, Exception):
                logger.error("PCAN 接收异常，断开连接: %s", error)
                self.disconnect()
                return str(error)
            return None

    def start_notifier(self):   # 启动通知器以接收 CAN 帧
        """启动 CAN 消息监听（异步接收线程）"""
        if not self.is_connected:
            print("PCAN 未连接，无法启动 Notifier")
            return {"status": "Error", "error": "PCAN 未连接"}
        if self.notifier is not None:
            print("Notifier 已经在运行了")
            return {"status": "Error", "error": "Notifier 已经在运行"}
        try:
            # 启动Notifier
            # self.notifier = can.Notifier(self.bus, [回调函数])
            # 回调函数在收到CAN消息时被调用
            token = self._listener_token = object()
            def receive(msg):
                if self._listener_token is token:
                    self.on_can_msg(msg)
            self.notifier = can.Notifier(self.bus, [receive])
            #----------------------------------------------第二个print-----------
            print("Notifier 已启动，开始接收 CAN 帧")
            # print(f"DEBUG: Notifier对象: {self.notifier}")
            
            # 检查Notifier的状态
            if hasattr(self.notifier, 'running'):
                print(f"DEBUG: Notifier运行状态: {self.notifier.running}")
            return {"status": "Connected"}
        except Exception as e:
            print(f"DEBUG: 启动Notifier异常: {e}")
            import traceback
            traceback.print_exc()
            return {"status": "Error", "error": str(e)}



  #------------------------------------------------------------------------------------------------------------------------------------------------      
    def on_can_msg(self, msg):# 接收层：CAN 收到一帧 msg 时自动回调
        received_at = monotonic()
        if DEBUG_CAN:
            logger.debug("收到CAN帧: %s", msg)
        parsed = self._parse_can_frame(msg)
        if parsed is not None:
            if DEBUG_CAN:
                logger.debug("解析后的CAN帧: %s", parsed)
            self.process_parsed_frame(parsed, received_at)
        elif DEBUG_CAN:
            logger.debug("CAN帧解析失败: %s", msg)

    def _parse_can_frame(self, msg):
        """只处理扩展 ID 为 cmd | board_id | F5 | ex_id 的 8 字节数据帧。"""
        if (msg.is_error_frame or msg.is_remote_frame or not msg.is_extended_id
                or msg.dlc != 8 or len(msg.data) != 8):
            return None
        can_id = msg.arbitration_id
        if ((can_id >> 8) & 0xFF) != 0xF5:
            return None
        cmd = (can_id >> 24) & 0xFF
        ex_id = can_id & 0xFF
        # 0x02 子板从 1 编号。末字节为零的是上位机控制，不参与心跳和分区报警。
        if cmd == 0x02 and ex_id == 0:
            return None
        return {
            "frame_type": cmd,
            "main_board_id": (can_id >> 16) & 0xFF,
            "sub_board_id": ex_id,
            "data": list(msg.data),
        }

    def get_all_mainboard_status(self):
        """获取所有主板状态"""
        return self.data_storage.get_all_mainboard_status()
    def get_all_subboard_status(self, main_board_id):
        """获取指定主板的子板状态"""
        try:
            print(f"正在获取主板 {main_board_id} 的子板状态")
            result = self.data_storage.get_all_subboard_status(main_board_id)
            print(f"获取到的探测器数据: {result}")
            return result
        except Exception as e:
            logging.error(f"获取探测器状态失败: {str(e)}")
            print(f"获取探测器状态失败: {str(e)}")
            return []
    def get_all_detector_status(self, main_board_id):
        """获取指定主板的探测器状态"""
        try:
            print(f"正在获取主板 {main_board_id} 的探测器状态")
            result = self.data_storage.get_all_detector_status(main_board_id)
            print(f"获取到的探测器数据: {result}")
            return result
        except Exception as e:
            logging.error(f"获取探测器状态失败: {str(e)}")
            print(f"获取探测器状态失败: {str(e)}")
            return []
    def process_parsed_frame(self, parsed, received_at=None):
        # 1）更新最新帧（应用层最重要的功能）
        self.latest_frame = parsed
        # 2）更新数据快照；帧调试信息由 on_can_msg 统一记录
        if self.data_storage is not None:
            self.data_storage.update_data(parsed, received_at)
        # 3）入队，让其他线程/UI 可以取（限制队列长度，防止长期运行内存膨胀）
        while self.data_queue.qsize() >= CAN_QUEUE_MAX:
            try:
                self.data_queue.get_nowait()
            except Empty:
                break
        self.data_queue.put(parsed)
    
    def send_can_frame(self, main_board_id, msg_type, data, revision=None):
        """只允许该版主板支持的整体控制，直接调用底层发送也要检查会话状态。"""
        if msg_type != 0x02 or not data or any(data[1:]):
            return {"status": "Error", "message": "不支持此控制帧或单路控制"}
        command = next((name for name, code in _CONTROL_CODES.items() if code == data[0]), None)
        if not command:
            return {"status": "Error", "message": "不支持此控制命令"}
        with self._connection_lock:
            self._check_receiver()
            if not self.is_connected or self.bus is None or self.data_storage is None:
                return {"status": "Error", "message": "PCAN 未连接"}
            if type(main_board_id) is not int or not 0 <= main_board_id <= 255:
                return {"status": "Error", "message": "主机编号无效"}
            try:
                can_id = (msg_type << 24) | (main_board_id << 16) | (0xF5 << 8)
                msg = can.Message(
                    arbitration_id=can_id,
                    data=[_CONTROL_CODES[command]] + [0] * 7,
                    is_extended_id=True,
                )
                blocked = self.data_storage.send_control(
                    main_board_id, command, revision, lambda: self.bus.send(msg)
                )
                if blocked:
                    return {"status": "Error", "message": blocked}
                logger.info("已向主机 %s 发送 %s 指令，等待主板上报", main_board_id, command)
                return {"status": "OK"}
            except Exception as exc:
                return {"status": "Error", "message": str(exc)}

    def send_web_control(self, main_board_id, command, param1=0, param2=0, revision=None):
        """0x02 Data[0] 选择动作，主板不会按 Data[1] 区分灭火器路号。"""
        command = str(command).lower()
        if command not in _CONTROL_CODES or param1 != 0 or param2 != 0:
            return {"status": "Error", "message": "不支持此控制命令或单路控制"}
        return self.send_can_frame(main_board_id, 0x02, [_CONTROL_CODES[command], 0], revision)


def _overall_alarm_text(value):
    """0x01 D4 / 0x03 D2 是单个等级码，与五个分项的报警位不同。"""
    if 1 <= value <= 3:
        return f"{value}级预警"
    if value == 4:
        return "4级报警"
    return f"未知报警码 0x{value:02X}"


class Can_Api():
    def __init__(self):
        migrate_legacy_data_files()
        self.history_file = Data_Path("history.json")
        self.notes_file = Data_Path("notes.json")

        self.data_storage = DataStorage()
        self.data_storage.history_file = self.history_file
        self.data_storage.load_history_from_file(self.history_file)

        self.can_interface = CANInterface(data_storage=self.data_storage)
        self.notes = self._load_notes()
        self.current_port = None
        self._shutdown_done = False
        atexit.register(self.shutdown)
        logger.info("应用启动，数据目录: %s", ensure_data_dir())

    def shutdown(self):
        """退出时落盘并释放 CAN，供窗口关闭 / atexit 调用。"""
        if self._shutdown_done:
            return
        self._shutdown_done = True
        try:
            self.data_storage.flush_history_to_file(self.history_file, min_interval_sec=0)
        except Exception as e:
            logger.error("退出时保存历史失败: %s", e)
        try:
            if self.can_interface.is_connected:
                self.can_interface.disconnect()
        except Exception as e:
            logger.error("退出时断开 CAN 失败: %s", e)
        logger.info("应用已安全退出")

    def _load_notes(self):                  #加载保存的笔记
        if os.path.exists(self.notes_file):
            try:
                with open(self.notes_file, 'r', encoding='utf-8') as f:
                    return json.load(f)
            except:
                return {"title": "", "content": ""}
        return {"title": "", "content": ""}
    def save_notes(self, title, content):
        """保存笔记"""
        try:
            notes = {"title": title, "content": content}
            with open(self.notes_file, 'w', encoding='utf-8') as f:
                json.dump(notes, f, ensure_ascii=False, indent=2)
            self.notes = notes
            return {"status": "success"}
        except Exception as e:      
            logging.error(f"保存笔记失败: {str(e)}")
            return {"status": "error", "message": str(e)}
    def get_notes(self):                    #获取保存的笔记
        return self.notes
    def search_pcan_devices(self):          #搜索可用串口
        return self.can_interface.search_pcan_devices()
    def connect_can(self, port_name=None):
        result = self.can_interface.connect(port_name)
        if result["status"] == "Connected":
           self.current_port =  self.can_interface.pcan_info['Channel']
        return {
            "status": result["status"],
            "pcan_info": self.can_interface.pcan_info,
            "is_connected": self.can_interface.is_connected,   # 新增
            "error": result.get("error"),
        }
    
    def disconnect_can(self):               #  """前端调用：断开 PCAN"""
        result = self.can_interface.disconnect()
        self.current_port = None
        return{
            "status": result["status"],
            "is_connected":self.can_interface.is_connected,
            "current_port": None,
            "error": result.get("error"),
        }


    def get_can_status(self):               #"""前端调用：查看连接状态 + 设备信息"""
        error = self.can_interface._check_receiver()
        if not self.can_interface.is_connected:
            self.current_port = None
        return {
            "is_connected": self.can_interface.is_connected,
            "pcan_info": self.can_interface.pcan_info,
            "error": error,
        }

    def getHostProblem(self, hostStatus):
        """和首页卡片共用汇总，分区触发可在主板报警等级为 0 时独立报火警。"""
        problems = []
        for host in hostStatus or []:
            offline = bool(host.get("is_offline")) or host.get("status") == "离线"
            fire = bool(host.get("is_fire_alarm")) or host.get("status") == "火警"
            faults = int(host.get("faultCount") or 0)
            alerts = int(host.get("alertCount") or 0)
            level = int(host.get("alertLevel") or 0)
            descriptions = []
            if offline:
                descriptions.append("主板离线")
                faults -= 1  # 统计内已含主板离线
            if fire and not offline:
                descriptions.append("火警")
            if level > 0:
                descriptions.append(_overall_alarm_text(level))
            if alerts > 0:
                descriptions.append(f"{alerts} 条告警")
            if faults > 0:
                descriptions.append(f"{faults} 个故障")
            if descriptions:
                problems.append({
                    **{key: host.get(key) for key in (
                        "hostname", "zhujiid", "sensorCount", "faultCount", "alertCount",
                        "alertLevel", "status",
                    )},
                    "is_offline": offline,
                    "problem": "；".join(descriptions),
                    "severity": "alert" if fire or alerts or level else "fault",
                })
        return problems

    def getFaults(self, detectors):
        """每台探测器保留总体等级，五个分项分别合并 0x03 位掩码与 0x05 标志。"""
        faults = []
        channels = (
            ("CO", "coAlarmLevel", "coRiseAlarm", "coExceedAlarm"),
            ("烟雾", "smokeAlarmLevel", "smokeDetected", "smokeExceedAlarm"),
            ("温度", "tempAlarmLevel", "tempRiseAlarm", "tempExceedAlarm"),
            ("VOC", "vocAlarmLevel", "vocRiseAlarm", "vocExceedAlarm"),
            ("氢气", "hydrogenAlarmLevel", "h2RiseAlarm", "h2ExceedAlarm"),
        )
        statuses = {
            1: ("warning", "灭火器启动"), 2: ("fault", "传感器故障"),
            3: ("fault", "硬件故障"), 4: ("info", "探测器初始化"),
        }
        for detector in detectors:
            if not detector.get("isOnline"):
                continue
            source = {"name": f'探测器{detector["detectorId"]}', "detectorId": detector["detectorId"]}
            if detector.get("hasStatus"):
                status = detector.get("faultStatus")
                if status in statuses:
                    severity, text = statuses[status]
                    faults.append({**source, "level": severity, "faultStatus": status, "description": text})
                level = detector.get("alarmLevel")
                if level:
                    faults.append({**source, "level": "warning", "alarmLevel": level,
                                   "isFire": level == 4, "description": _overall_alarm_text(level)})
            for sensor, level_key, rise_key, exceed_key in channels:
                mask = (detector.get(level_key) or 0) if detector.get("hasStatus") else 0
                exceeded = bool(detector.get("hasAlarms") and detector.get(exceed_key))
                parts = [sensor + alarm_flags(mask)] if mask else []
                if detector.get("hasAlarms") and detector.get(rise_key):
                    parts.append("检测到烟雾" if sensor == "烟雾" else sensor + "上升警报")
                if exceeded:
                    parts.append(sensor + "超标警报")
                if parts:
                    faults.append({**source, "level": "warning", "sensor": sensor, "alarmMask": mask,
                                   "exceeded": exceeded, "isFire": bool(mask) and sensor in ("温度", "烟雾"),
                                   "description": "，".join(parts)})
        return faults

    @staticmethod
    def _fault_dedupe_key(item):
        """按协议中的设备、输入、通道关联事件，避免用中文关键词猜测来源。"""
        event = item.get("type"), item.get("param0")
        if event == (1, 33):
            return "zone", item["id"]
        if "zoneInput" in item:
            return "zone", item["zoneInput"]
        detector = item.get("detectorId")
        if detector is not None:
            sensor = item.get("sensor") or {
                (1, 51): "温度", (1, 52): "烟雾", (2, 1): "CO", (2, 2): "氢气", (2, 3): "VOC",
            }.get(event)
            if sensor:
                return "sensor", detector, sensor
            if event in ((1, 53), (1, 0x53)) or "alarmLevel" in item:
                return "overall", detector
            if event == (4, 0) or "faultStatus" in item:
                return "status", detector, item.get("faultStatus", item.get("param1"))
        return "other", item.get("name"), item.get("description")

    def merge_host_faults(self, detector_faults, active_faults):
        """同源事件保留最近的时间和编码。不同的未清报警位另行标注。"""
        merged = {}
        event_values = {}
        for event in active_faults or []:
            row = dict(event)
            row["isFire"] = event.get("type") == 1 or (
                event.get("type") == 3 and event.get("id") == 0
                and event.get("param0") == 2 and event.get("param1") == 1
            )
            key = self._fault_dedupe_key(row)
            if key[0] == "sensor" and event.get("param1"):
                event_values.setdefault(key, set()).add(event["param1"])
            merged[key] = row

        for row in detector_faults or []:
            key = self._fault_dedupe_key(row)
            event = merged.get(key)
            if event is None:
                merged[key] = row
                continue
            combined = {**event, **row, "isFire": event.get("isFire") or row.get("isFire", False)}
            if key[0] == "overall" and event["isFire"] and not row["isFire"]:
                combined["description"] += "（另有主板火警事件）"
            merged[key] = combined

        for key, values in event_values.items():
            row = merged[key]
            # 氢气事件携带的是超标标志，其余四项才携带低、中、高报警位。
            if key[2] == "氢气":
                if not row.get("exceeded", row["param1"]):
                    row["description"] += "（事件上报氢气超标）"
            else:
                values.discard(row.get("alarmMask", row["param1"]))
                if values:
                    labels = "、".join(alarm_flags(value) for value in sorted(values))
                    row["description"] += f"（事件上报{labels}）"
        return list(merged.values())

    def get_all_hosts(self):
        whole = {}
        # 未连接也返回曾接入主机（离线），列表不清空
        whole['hostStatus'] = self.can_interface.data_storage.get_all_mainboard_status()
        whole['hostProblems'] = self.getHostProblem(whole['hostStatus'])
        return whole

    @staticmethod
    def _format_detector(row):
        row["name"] = f'探测器{row["detectorId"]}'
        row["signal"] = str(row["signalStrength"]) if row["hasStatus"] else "—"
        if not row["hasValues"]:
            for key in ("temperature", "co", "smoke", "voc", "hydrogen"):
                row[key] = "—"
            return

        # 沿用原倍率及单位；未收到 0x04 时不可把初始零值当作测量结果。
        row["temperature"] = f'{max(row["temperature"] - 40, 0)}℃'
        row["co"] = f'{row["coValue"] / 10:.1f}ppm'
        row["smoke"] = f'{row["smokeValue"] / 1000:.3f}dbm'
        row["voc"] = f'{row["vocValue"] * 10}ppm'
        row["hydrogen"] = f'{row["hydrogenValue"] * 10}ppm'

    @staticmethod
    def _add_board_summary(board, problems):
        """补齐主板尚无明细的上报，不让预警、初始化或灭火器启动掩盖独立火警。"""
        if not board["has_board_status"]:
            return
        level = board["boardAlertLevel"]
        if board["outputs"][2] and level != 4 and not any(p.get("isFire") for p in problems):
            problems.append({"name": "主板火警", "level": "warning", "isFire": True,
                             "description": "主板火警指示有效，触发来源未上报"})

        # 板端总数包含启动和初始化，按与首页相同的口径只补尚未解释的部分。
        missing = board["unexplainedFaultCount"]
        if missing:
            problems.append({"name": "主板汇总", "level": "fault",
                             "description": f"尚缺 {missing} 台探测器的故障明细"})

        known = {p["detectorId"] for p in problems if p["level"] == "warning"
                 and p.get("detectorId") is not None and p.get("faultStatus") != 1}
        count = board["boardAlertCount"]
        parts = []
        if count > len(known):
            parts.append(f"主板上报 {count} 台探测器告警，尚缺 {count - len(known)} 台明细")
        if level and not any(p.get("alarmLevel") == level for p in problems):
            parts.append("主板上报" + _overall_alarm_text(level))
        if parts:
            problems.append({"name": "主板汇总", "level": "warning", "isFire": level == 4,
                             "description": "，".join(parts)})

    def get_host_data(self, hid):
        """按主机返回同一份快照，模式和输出只采用未过期的主板数据。"""
        if isinstance(hid, str) and hid.isdecimal():
            hid = int(hid)
        if type(hid) is not int or not 0 <= hid <= 255:
            return {}
        rows, detectors, subboards, active = self.data_storage.get_host_snapshot(hid, self.can_interface.is_connected)
        if not rows or rows[0]["status"] == "未知":
            return {}
        board = rows[0]

        realtime = self.getFaults(detectors)
        for row in detectors:
            self._format_detector(row)
        for row in subboards:
            row["id"] = f'分区控制器{row["subboardId"]}'
            row["signal"] = str(row["signalStrength"]) if row["hasStatus"] else "—"
            if row["hasStatus"]:
                for index, triggered in enumerate(row["inputs"], start=1):
                    if triggered:
                        # 0x10 分区事件的 ID 为分区号 * 3 + 从 0 开始的输入编号。
                        realtime.append({
                            "name": "警报", "level": "warning", "isFire": True,
                            "zoneInput": row["subboardId"] * 3 + index - 1,
                            "description": f'{row["subboardId"]}号分区{index}号警报',
                        })

        problems = self.merge_host_faults(realtime, active)
        self._add_board_summary(board, problems)
        info = {
            "hostId": hid,
            "hostname": board["hostname"],
            "status": board["status"],
            "isOnline": board["is_online"],
            "hasBoardStatus": board["has_board_status"],
            "lastUpdateTime": board["last_update_time"],
            "lastFrameTime": board["last_frame_time"],
            "onlineSensors": board["sensorCount"],
            "onlineSubboards": board["subboardCount"],
            "faultCount": board["faultCount"],
            "alertCount": board["alertCount"],
            "problemCount": sum(p["level"] != "info" for p in problems),
            "alertLevel": board["alertLevel"],
            **board["control"],
        }
        return {
            "selectedHostInfo": info,
            "detectors": detectors,
            "subboards": subboards,
            "currentHostFaults": problems,
            "outputsStatus": board["outputs"],
            "inputsStatus": board["inputs"],
            "isAutoMode": board["is_auto_mode"],
            "fireStatus": _fire_status(board),
            "fireExtinguishers": [],  # 保留旧字段，固件不提供分路控制
        }

    def get_mainboard_status(self):
        """获取所有主板状态"""
        return self.can_interface.get_all_mainboard_status()
    def get_subboard_status(self, main_board_id):
        """获取所有子板状态"""
        return self.can_interface.get_all_subboard_status(main_board_id)
    def get_detector_status(self, main_board_id):
        """获取所有探测器状态"""
        return self.can_interface.get_all_detector_status(main_board_id)

    def send_host_control(self, hostid, command, param1=0, param2=0, revision=None):
        """发送结果只反映提交到 CAN 的状态，不提前更改模式、输出或操作历史。"""
        try:
            if isinstance(hostid, str) and hostid.isdecimal():
                hostid = int(hostid)
            command = str(command).lower()
            if command not in _CONTROL_CODES or param1 != 0 or param2 != 0:
                return {"status": "error", "message": "不支持此控制命令或单路控制"}
            result = self.can_interface.send_web_control(hostid, command, param1, param2, revision)
            if result.get("status") != "OK":
                return {"status": "error", "message": result.get("message") or "发送 CAN 控制命令失败"}
            return {"status": "success", "message": "命令已发送，请等待主板回读确认"}
        except Exception as exc:
            logger.error("主机控制失败: %s", exc)
            return {"status": "error", "message": str(exc)}

    def get_latest_frame(self):
        """
        前端调用：拿一帧最新数据。
        优先从队列里取一帧；如果没有，就返回 None
        """
        try:
            frame = self.can_interface.data_queue.get_nowait()
            return {
                "has_frame": True,
                "frame": frame
            }
        except Empty:
            # 队列空
            return {
                "has_frame": False,
                "frame": None
            }
    
    # === 如果要用 pywebview + Vue，就这样写 main ===
    
    
    def get_history(self, main_board_id=0, limit=50):
        """
        给前端用：返回最近 limit 条 history
        """
        if not self.data_storage:
            return []

        records = self.data_storage.get_history(main_board_id, limit)

        # 确保可 JSON 序列化：time/level/message/raw 都是基础类型即可
        return records

    def load_history_file(self, main_board_id, limit=200):
        """前端读取本地历史缓存（实际由后端 data_storage 统一管理）。"""
        return self.data_storage.get_history(main_board_id, limit)

    def save_history_file(self, main_board_id, records):
        """前端合并历史后回写：更新内存并落盘到 exe 目录。"""
        try:
            self.data_storage.replace_history_records(main_board_id, records)
            return {"status": "success"}
        except Exception as e:
            logger.error("save_history_file 失败: %s", e)
            return {"status": "error", "message": str(e)}

    def search_serial_ports(self):
        # Vue 还是叫 search_serial_ports，其实内部去查 PCAN
        return self.search_pcan_devices()
    def connect_serial_port(self, port_name=None):
        return self.connect_can(port_name)

    def disconnect_serial_port(self):
        return self.disconnect_can()

    def get_connection_status(self):
        return self.get_can_status()

if __name__ == "__main__":
    api = Can_Api()
    html_path = Resource_Path(os.path.join("base", "www", "index.html"))
    if not os.path.exists(html_path):
        logger.error("前端资源缺失: %s", html_path)
        raise SystemExit(1)

    window = webview.create_window(
        '百安消防主站控制系统',
        html_path,
        js_api=api,
        width=1200,
        height=800,
        resizable=True,
    )

    def on_closed():
        api.shutdown()

    window.events.closed += on_closed

    # 打包 exe 长期运行：使用 Edge 内核、关闭调试端口
    webview.start(debug=not IS_FROZEN, gui='edgechromium')
