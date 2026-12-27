import json
import os
import threading
import time
from time import monotonic
from dataclasses import dataclass, field
from control_state import ControlState

# MCU 主板约每秒上报，200 个探测器和 40 个分区各约 2 秒扫一轮。
# 分帧判断，允许连续漏掉几轮；其他帧不能延长某一组旧数据的有效期。
FRAME_TIMEOUT_SECONDS = 10


def _fresh(timestamp, now):
    return timestamp > 0 and 0 <= now - timestamp <= FRAME_TIMEOUT_SECONDS


def alarm_flags(value):
    """A7 21 15 各通道分别用三个位表示低、中、高报警，可同时置位。"""
    if not value:
        return ""
    labels = [label for bit, label in enumerate(("低", "中", "高")) if value & (1 << bit)]
    parts = ["、".join(labels) + "报警"] if labels else []
    if value & ~0x07:
        parts.append(f"未定义报警位 0x{value & ~0x07:02X}")
    return "，".join(parts)


@dataclass
class MainBoard:
    # 主板数据 (0x01帧)
    detector_online_count: int = 0    # 探测器在线数量
    subboard_online_count: int = 0    # 子板在线数量
    fault_count: int = 0              # 故障数量
    alarm_count: int = 0              # 警报数量
    max_alarm_level: int = 0          # 警报最高级别
    outputs: list = field(default_factory=lambda: [False] * 8)  # 8个输出状态 (Data[5])
    inputs: list = field(default_factory=lambda: [False] * 8)   # 8个输入状态 (Data[6])
    # MCU: zhuban_status[7] = auto_mode_signal；1=自动，0=手动（不是输出锁）
    is_auto_mode: bool = True
    last_update_time: float = 0.0  # 最后收到该机 CAN 帧的时间；0 表示当前离线/未见帧
    status_time: float = 0.0  # 最近一次主板 0x01，其他设备帧不能用作模式和 IO 回读
    ever_seen: bool = False  # 曾接入过（本会话收过帧，或从 history 恢复），列表保留不丢

    def update_from_data(self, frame_type, data):
        """更新主板数据
        Args:
            frame_type: 帧类型
            data: 数据内容
        """
        if frame_type == 0x01:  # 主板数据帧
            self.detector_online_count = data[0]
            self.subboard_online_count = data[1]
            self.fault_count = data[2]
            self.alarm_count = data[3]
            self.max_alarm_level = data[4]
            
            # 将字节转换为8位二进制，并转换为布尔值列表
            output_byte = data[5]
            self.outputs = [bool(output_byte & (1 << i)) for i in range(8)]  # 从低位到高位
            
            # 同样处理输入状态
            input_byte = data[6]
            self.inputs = [bool(input_byte & (1 << i)) for i in range(8)]  # 从低位到高位

            # Data[7]：整机自动/手动（MCU get_auto_mode_signal，非 0 为自动）
            self.is_auto_mode = bool(data[7])
            
            self.last_update_time = time.time()
            self.status_time = self.last_update_time

            # 打印更新后的状态
            '''
            print(f"\n主板数据更新:")
            print(f"探测器在线数量: {self.detector_online_count}")
            print(f"子板在线数量: {self.subboard_online_count}")
            print(f"故障数量: {self.fault_count}")
            print(f"警报数量: {self.alarm_count}")
            print(f"警报最高级别: {self.max_alarm_level}")
            print(f"输出状态: {self.outputs}")
            print(f"输入状态: {self.inputs}")
            print(f"自动模式: {self.is_auto_mode}")
            print(f"更新时间: {time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(self.last_update_time))}\n")
            '''

@dataclass
class SubBoard:
    # 子板数据 (0x02帧)
    signal_strength: int = 0          # 兼容原字段，实际是 MCU alive 倒计数
    outputs: list = field(default_factory=lambda: [False] * 2)  # 2个输出状态
    inputs: list = field(default_factory=lambda: [False] * 3)   # 3个输入状态
    last_update_time: float = 0.0

    def invalidate(self):
        self.signal_strength = 0

    def is_online(self, now):
        return self.signal_strength > 0 and _fresh(self.last_update_time, now)

    def update_from_data(self, frame_type, data):
        """更新子板数据
        Args:
            frame_type: 帧类型
            data: 数据内容
        """
        if frame_type == 0x02:  # 子板数据帧
            self.last_update_time = time.time()
            self.signal_strength = data[0]
            self.outputs = [bool(data[1]), bool(data[2])]  # 2个输出状态
            self.inputs = [bool(data[3]), bool(data[4]), bool(data[5])]  # 3个输入状态

@dataclass
class Detector:
    # 状态数据 (0x03帧)
    signal_strength: int = 0          # MCU alive 倒计数
    fault_status: int = 0             # 故障情况
    alarm_level: int = 0              # 警报级别
    co_alarm_level: int = 0           # 一氧化碳警报级别
    smoke_alarm_level: int = 0        # smoke警报级别
    temp_alarm_level: int = 0         # 温度警报级别
    voc_alarm_level: int = 0          # voc警报级别
    hydrogen_alarm_level: int = 0     # 氢气警报级别

    # 数值数据 (0x04帧)
    sensor_enable: int = 0            # 传感器启用状态
    voc_enable: int = 0              # VOC传感器启用状态
    temperature: int = 0             # 温度值
    co_value: int = 0               # 一氧化碳浓度值
    smoke_value: int = 0            # 烟雾值
    hydrogen_value: int = 0         # 氢气值
    voc_value: int = 0              # VOC值

    # 警报数据 (0x05帧)
    temp_rise_alarm: int = 0          # 温度上升警报
    temp_exceed_alarm: int = 0        # 温度超标警报
    smoke_detected: int = 0           # 烟雾检测
    smoke_exceed_alarm: int = 0       # 烟雾超标警报
    co_rise_alarm: int = 0           # 一氧化碳上升警报
    co_exceed_alarm: int = 0         # 一氧化碳超标警报
    h2_rise_alarm: int = 0           # 氢气上升警报
    h2_exceed_alarm: int = 0         # 氢气超标警报
    voc_rise_alarm: int = 0          # VOC上升警报
    voc_exceed_alarm: int = 0        # VOC超标警报
    last_update_time: float = 0.0
    status_time: float = 0.0
    values_time: float = 0.0
    alarms_time: float = 0.0

    def invalidate(self):
        self.status_time = self.values_time = self.alarms_time = 0.0

    def has_alarm_flags(self, now):
        """0x05 独立于 0x03；汇总和设备行必须使用同一组有效报警位。"""
        return _fresh(self.alarms_time, now) and any((
            self.temp_rise_alarm, self.temp_exceed_alarm, self.smoke_detected,
            self.smoke_exceed_alarm, self.co_rise_alarm, self.co_exceed_alarm,
            self.h2_rise_alarm, self.h2_exceed_alarm, self.voc_rise_alarm, self.voc_exceed_alarm,
        ))

    def update_from_data(self, frame_type, data):
        self.last_update_time = time.time()
        if frame_type == 0x03:  # 探测器状态帧
            self.signal_strength = data[0]
            if not self.signal_strength:
                self.invalidate()
                return
            self.status_time = self.last_update_time
            self.fault_status = data[1]
            self.alarm_level = data[2]
            self.co_alarm_level = data[3]
            self.smoke_alarm_level = data[4]
            self.temp_alarm_level = data[5]
            self.voc_alarm_level = data[6]
            self.hydrogen_alarm_level = data[7]

        elif frame_type == 0x04:  # 探测器数值帧
            self.values_time = self.last_update_time
            self.sensor_enable = data[0]
            self.voc_enable = data[1]
            self.temperature = data[2]
            self.co_value = data[3]
            self.smoke_value = data[4]
            self.hydrogen_value = data[5]
            self.voc_value = data[6]

        elif frame_type == 0x05:  # 探测器警报帧
            self.alarms_time = self.last_update_time
            self.temp_rise_alarm = data[0]
            self.temp_exceed_alarm = data[1]
            self.smoke_detected = data[2]
            self.smoke_exceed_alarm = data[3]
            self.co_rise_alarm = data[4]
            self.co_exceed_alarm = data[5]
            h2_byte = data[6]   
            # 如果底层只是 0/1，这样解就行；以后他们要扩展成 0~15 也兼容
            self.h2_rise_alarm      = (h2_byte >> 4) & 0x0F   # 高 4 位
            self.h2_exceed_alarm    = h2_byte & 0x0F          # 低 4 位
            voc_byte = data[7]
            self.voc_rise_alarm   = (voc_byte >> 4) & 0x0F  # 高 4 位
            self.voc_exceed_alarm  = voc_byte & 0x0F         # 低 4 位  


# —-----------------------------------------------------历史数据处理---------  void store_history_record  -------------------------
@dataclass
class History_data:
    Warning_Type = 1
    Sensor_Type  = 2
    Control_Type = 3
    Fault_Type   = 4
    Trig_Type    = 5
    Out_Type     = 6
    
     # -------- 0x00：严格视为异常（不要误判成 fault）--------
    
    # 保证每个 History_data 实例都有自己独立的空列表
    records: list = field(default_factory=list)  # 存历史记录列表
    def _new_record(self, data):
        """0x10 的载荷顺序是 p0、p1、事件 ID、事件类型。"""
        p0, p1, event_id, event_type = map(int, data[:4])
        level, message = self._decode_message(event_type, event_id, p0, p1)
        return {
            "time": time.time(), "type": event_type, "id": event_id,
            "param0": p0, "param1": p1, "level": level, "message": message,
            "raw": list(data),
        }

    def update_from_data(self, data):
        """仅写入主板实际上报的操作。连续两次按键可能产生不同的物理效果。"""
        rec = self._new_record(data)
        if rec["level"] != "null":
            self.records.append(rec)
            del self.records[:-2000]

    def _display_record(self, record):
        """只替换旧版自动生成的兜底文案，保留用户原始记录和恢复说明。"""
        if not isinstance(record, dict):
            return record
        row = dict(record)
        text = row.get("message")
        if not isinstance(text, str) or not text.startswith((
            "故障事件 id=", "控制事件 id=", "用户点击未知功能键", "未知类型记录 type=",
        )):
            return row

        raw = row.get("raw")
        keys = ("param0", "param1", "id", "type")
        values = raw[:4] if isinstance(raw, list) and len(raw) >= 4 else [row.get(k) for k in keys]
        if not all(type(v) is int and 0 <= v <= 255 for v in values):
            return row
        if any(k in row and row[k] != v for k, v in zip(keys, values)):
            return row
        p0, p1, event_id, kind = values
        args = f"id=0x{event_id:02X}（p0=0x{p0:02X}, p1=0x{p1:02X}）"
        templates = [f"未知类型记录 type=0x{kind:02X} id=0x{event_id:02X} p0=0x{p0:02X} p1=0x{p1:02X}"]
        if kind == self.Fault_Type:
            templates.append("故障事件 " + args)
        elif kind == self.Control_Type:
            templates.append("控制事件 " + args)
            if p0 == 1:
                templates.append(f"用户点击未知功能键（p1=0x{p1:02X}）")
        for template in templates:
            if not text.lower().startswith(template.lower()):
                continue
            suffix = text[len(template):]
            if suffix not in ("", "（已恢复）", "（复位清除）", "（已清除）", "（已解决）"):
                continue
            level, message = self._decode_message(kind, event_id, p0, p1)
            if level not in ("unknown", "null") and "0x" not in message:
                row["message"] = message + suffix
                row["level"] = level
            break
        return row

    def _decode_message(self, event_type, event_id, param0, param1):
         # -------- 0x00：严格视为异常（不要误判成 fault）--------
        if event_type == 0x00:
            return (
                "unknown",
                f"type=0x00(非法/未定义) id=0x{event_id:02X} p0=0x{param0:02X} p1=0x{param1:02X}"
            )
        # ===================== Warning (1) =====================
        if event_type == self.Warning_Type:
            # 手动报警：id=0x40, p0=0x40, p1=0x40
            if event_id == 0x40 and param0 == 0x40 and param1 == 0x40:
                return ("warning", "手动报警触发")

            # 五合一触发：p0=0x53
            if param0 == 0x53:
                return ("warning", f"五合一触发：编号{event_id}")
            # 主板触发
            if param0 == 0x0B:
                display_id = (event_id - 31) & 0xFF
                return ("warning", f"主机{display_id}号出现火情")
            if param0 ==0x28:
                return ("warning", "手动报警触发")
            # 子板触发：p0=33（十进制）
            if param0 == 0x21:
                board_id = event_id // 3
                input_id = event_id % 3
                return ("warning", f"{board_id}号分区{input_id + 1}号警报")
            if param0 in (51, 52):
                channel = "温度" if param0 == 51 else "烟雾"
                return ("warning", f"探测器{event_id}{channel}{alarm_flags(param1) or '报警'}")
            # 探测器报警：data0==53
            if param0 == 0x35:  # 53
                return ("warning", f"探测器{event_id}报警")

            return ("warning", f"探测器{event_id} 预警/报警（code=0x{param0:02X}, level=0x{param1:02X}）")
        # ===================== Sensor (2) =====================
        if event_type == self.Sensor_Type:
            # MCU: data0==1 CO, data0==2 H2, data0==3 VOC
            if param0 in (1, 3):
                channel = "CO" if param0 == 1 else "VOC"
                return ("warning", f"探测器{event_id}{channel}{alarm_flags(param1) or '报警'}")
            if param0 == 0x02:
                # 固件填的是 H2_exceed_alarm，不能按 H2_alarm_level 解码。
                return ("warning", f"探测器{event_id}氢气{'超标' if param1 else ''}报警")
            return ("warning", f"{event_id}号气体报警（code=0x{param0:02X}）")
        # ===================== Control (3) =====================
        if event_type == self.Control_Type:
            if 0 <= event_id <= 31 and param0 == 1 and param1 == 0:
                # web_trig 开和关均上报 {1,0}，不能据此区分方向。
                return ("info", f"网页触发（编号 {event_id}）")
            # data0 == 1：自检/消音/复位
            if param0 ==0x01:
                if param1 ==0x01:
                    return ("info", f"用户点击自检")
                if param1 == 0x02:
                    return ("info", f"用户点击消音")
                if param1 ==0x03:
                    return ("info", f"用户点击复位")
                return ("info", f"用户点击未知功能键（p1=0x{param1:02X}）")
            # data0 == 2：手动报警/紧急启动/紧急停止/主机紧急启动/主机紧急停止/模式切换
            if param0 ==0x02:
                if param1 ==0x01:
                    return ("info", "手动报警按键触发")
                if param1 ==0x02:
                    return ("info", "紧急启动按键触发")
                if param1 ==0x03:
                    return ("info", "用户点击紧急停止")
                if param1 == 0x04:
                    return ("info", "主机紧急启动按键触发")
                if param1 == 0x05:
                    return ("info", "用户点击主机上紧急停止")
                if param1 == 0x06:
                     # MCU: if(ID==1) 自动模式; else if(ID==0) 手动模式
                    if event_id == 0x01:
                        return ("info", "自动模式")
                    if event_id == 0x00:
                        return ("info", "手动模式")
                    return ("info", f"模式切换（id=0x{event_id:02X}）")
                return ("info", "用户点击未知按钮操作")
            # 主板以 ID 0 上报整组输出的动作，不以事件编号推断独立路数。
            if param0 == 0x03:
                if param1 == 0x01:
                    return ("info", "灭火器开启")
                if param1 == 0x00:
                    return ("info", "灭火器关闭")
                return ("info", f"灭火器控制（p1=0x{param1:02X}）")
            # data0 == 4：分区输出开关（ID=分区号，data1=输出动作码）
            if param0 == 0x04:
                zone = event_id  # MCU: snprintf(..., record->ID)

                if param1 == 0x0B:  # 11 -> 分区1输出开启
                    return ("info", f"{zone}号分区1号输出开启")
                if param1 == 0x0A:  # 10 -> 分区1输出关闭
                    return ("info", f"{zone}号分区1号输出关闭")
                if param1 == 0x15:  # 21 -> 分区2输出开启
                    return ("info", f"{zone}号分区2号输出开启")
                if param1 == 0x14:  # 20 -> 分区2输出关闭
                    return ("info", f"{zone}号分区2号输出关闭")

                return ("info", f"{zone}号分区输出控制（code=0x{param1:02X}）")
            if 0 <= event_id <= 31 and param0 == 0 and param1 == 0:
                return ("info", f"网页触发（编号 {event_id}）")

            return ("info", f"控制事件 id=0x{event_id:02X}（p0=0x{param0:02X}, p1=0x{param1:02X}）")
        
        
        
            # ===================== Fault (4) =====================
        if event_type == self.Fault_Type:
            # 电源故障：id=0x29, p0=0x29, p1=0x29/0x2A
            if event_id == 41 and param0 == 41 :
                if param1 == 41:
                    return ("fault", "主电故障")
                if param1 == 42:
                    return ("fault", "备电故障")
                if param1 == 40:
                    return ("info", "恢复主电工作")
            # 探测器故障：id=探测器号, p0=0x00, p1=故障码  
            if 1 <= event_id <= 200 and param0 == 0x00: # 探测器故障：id=探测器号, p0=0x00, p1=故障码
                if param1 == 0x01:
                    return ("warning", f"探测器{event_id}号灭火器启动")
                if param1 ==0x02:
                    return ("fault", f"探测器{event_id}号故障")
                if param1==0x03:
                    return ("fault", f"探测器{event_id}号硬件故障")
                if param1==0x04:
                    # return ("fault", f"探测器{event_id}号初始化")
                    return ("null", "Null")  # 忽略初始化；须为二元组，供 level, msg = ... 解包
                return ("unknown", f"探测器{event_id}号事件未知(type=0x00, code=0x{param1:02X})")
            # 探测器、控制器离线
            if 1 <= event_id <= 200 and param0 == 0x01:
                return ("fault", f"探测器{event_id}号离线")    
            if 1 <= event_id < 200 and param0 == 0x02:
                return ("fault", f"控制器{event_id} 离线")


            # CAN 总线错误：id=0x00, p0=0x02, p1=0x01/0x02
            if event_id == 0 and param0 == 0x02:
                if param1 == 0x01:
                    return ("fault", "CAN1 总线错误")
                if param1 == 0x02:
                    return ("fault", "CAN2 总线错误")
                return ("fault", f"CAN 总线错误（通道=0x{param1:02X}）")
            # # 探测器离线：p0=0x01, p1=探测器号（你MCU里也写成 i），event_id=探测器号
            # if param0 == 0x01:
            #     # 常见一致性：event_id 和 param1 都等于探测器编号 i
            #     if event_id == param1:
            #         return ("fault", f"探测器{event_id} 未在线")
            #     # 不一致也给出可读信息，便于抓包定位
            #     return ("fault", f"探测器离线（id={event_id}, p1={param1}）")

            # 其他故障兜底
            return ("fault", f"故障事件 id=0x{event_id:02X}（p0=0x{param0:02X}, p1=0x{param1:02X}）")
        # ===================== Trig (5) =====================
        if event_type == self.Trig_Type:
            # MCU: data0==1 ? "触发" : "触发消失"
            suffix = "触发" if param0 == 0x01 else "触发消失"
            return ("info", f"{event_id}号{suffix}")

        # ===================== Out (6) =====================
        if event_type == self.Out_Type:
            # MCU: data1==1 ? "开启" : "关闭"
            suffix = "开启" if param1 == 0x01 else "关闭"
            return ("info", f"{event_id}号输出{suffix}")
        return ("unknown", f"未知类型记录 type=0x{event_type:02X} id=0x{event_id:02X} p0=0x{param0:02X} p1=0x{param1:02X}")

    
    def get_records(self, limit=50):
        """旧版历史可能倒序或混排。按发生时间取最近记录，仅读取时翻译旧文案。"""
        ordered = sorted(self.records, key=lambda row: float(row.get("time") or 0))
        return [self._display_record(row) for row in ordered[-limit:]]
# ----  --------------------------------------------------------------------------------------------------------


# // 历史记录类型定义
#define warning_type    1   //火灾报警类型
#define sensor_type     2   //气体报警类型
#define control_type    3   //联动类型
#define fault_type      4   //故障类型
#define trig_type       5   //触发类型
#define out_type        6   //输出类型


# void store_history_record(uint8_t type, uint8_t id, uint8_t* data) {
# 		uint8_t data_can2_send[8]={0};
# 		data_can2_send[0]=data[0];
# 		data_can2_send[1]=data[1];
# 		data_can2_send[2]=id;
# 		data_can2_send[3]=type;
#           
# 		can2_web_upload(0x10,data_can2_send,8,type);
#       
#     04 29 29 2A
# ------------------------------------------------------------------------------------------------------------


class DataStorage:
    def __init__(self):
        self.main_boards = {}  # 存储所有主板数据
        self._session_hosts = set()  # 本次连接实际收到过帧的主板，超时不移除
        # CAN 回调 / UI 读 / 落盘共用；RLock 避免 update→flush 重入死锁
        self._lock = threading.RLock()
        # ===== 历史落盘配置 =====
        self.history_file = "history.json"
        self._history_dirty = False
        self._history_last_flush = None
        self._history_timer = None

    def _ensure_main_board(self, main_board_id):
        """调用方须已持有 self._lock。"""
        if main_board_id not in self.main_boards:
            self.main_boards[main_board_id] = {
                'board': MainBoard(),
                'control': ControlState(),
                'subboards': {},
                'detectors': {},
                'history': History_data(),
                'active_faults': {},
            }
        return self.main_boards[main_board_id]

    @staticmethod
    def _event_classification(item):
        """区分周期统计覆盖的探测器事件和独立事件，供列表与详情共用。"""
        rec = item.get('pending_history') or {}
        event_type, code = rec.get('type'), rec.get('param0')
        if (event_type, code, rec.get('param1'), rec.get('id')) == (3, 2, 1, 0):
            return "warning", None  # 实体手报的原始记录是控制操作，同时锁存当前火警
        level = rec.get('level') or ('fault' if item.get('name') == '故障' else 'warning')
        # 0x01 仅统计在线探测器，不包含设备离线、电源、总线及分区事件。
        detector_event = (
            (event_type == History_data.Warning_Type and code in (51, 52, 53, 0x53))
            or event_type == History_data.Sensor_Type
            or (event_type == History_data.Fault_Type and code == 0)
        )
        return level, (rec.get('id') or None) if detector_event else None

    def get_active_faults_list(self, hostid):
        """返回当前故障列表（仅 UI 字段），不含内部 pending_history。"""
        with self._lock:
            mb = self.main_boards.get(hostid)
            if mb is None:
                return []
            out = []
            for item in (mb.get("active_faults") or {}).values():
                if not isinstance(item, dict):
                    continue
                level, detector_id = self._event_classification(item)
                rec = item.get("pending_history") or {}
                out.append({
                    "name": item.get("name", "故障"),
                    "description": item.get("description", ""),
                    "level": level,
                    "detectorId": detector_id,
                    **{k: rec.get(k) for k in ("type", "id", "param0", "param1", "time")},
                })
            return out

    def replace_history_records(self, hostid, records):
        """整表替换某机历史（兼容旧 save_history_file）。"""
        with self._lock:
            mb = self._ensure_main_board(hostid)
            mb['history'].records = list(records or [])
            self._history_dirty = True
        self.flush_history_to_file(min_interval_sec=0)

    def _history_append_record(self, main_board_id, rec):
        """活动项引用同一条记录，恢复时只补解决信息。调用方须已持锁。"""
        records = self.main_boards[main_board_id]["history"].records
        records.append(rec)
        del records[:-2000]
        self._history_dirty = True

    def _flush_active_fault_to_history(self, main_board_id, fault_key, resolve_note="已恢复"):
        item = self.main_boards[main_board_id]["active_faults"].pop(fault_key, None)
        if not item or item.get("transient"):
            return
        record = item["pending_history"]
        record["resolvedTime"] = time.time()
        record["message"] += f"（{resolve_note}）"
        self._history_dirty = True

    @staticmethod
    def _classify_active_fault(rec):
        """按协议字段识别事件。设备 41、主电与备电不能共享故障槽位。"""
        kind, device = rec["type"], rec["id"]
        p0, p1 = rec["param0"], rec["param1"]
        message = rec["message"]
        if ((kind, device, p0, p1) == (3, 0, 2, 1)
                or (kind == 1 and (p0 == 40 or (device, p0, p1) == (64, 64, 64)))):
            return "manual", "主机", "手动报警触发"
        if kind == History_data.Fault_Type:
            if device == 41 and p0 == 41 and p1 in (41, 42):
                return ("power_main" if p1 == 41 else "power_backup"), "故障", message
            if p0 == 1 and 1 <= device <= 200:
                return f"detector_{device}", "故障", message
            if p0 == 2 and 1 <= device < 200:
                return f"controller_{device}", "故障", message
        key = (kind, device, p0, p1)
        return key, ("故障" if rec["level"] == "fault" else "警报"), message

    def _receive_event(self, main_board_id, data):
        """故障初次发生就进入历史。重复上报沿用首次时间，复位和恢复只更新原条。"""
        mb = self.main_boards[main_board_id]
        active = mb["active_faults"]
        rec = mb["history"]._new_record(data)
        if rec["level"] == "null":
            return
        event = (rec["param0"], rec["param1"], rec["id"], rec["type"])
        if event == (1, 3, 0, 3):
            for key in list(active):
                self._flush_active_fault_to_history(main_board_id, key, "复位清除")
        elif event == (41, 40, 41, 4):
            # 固件兼容恢复码只针对主电，不能替代备电恢复报告。
            self._flush_active_fault_to_history(main_board_id, "power_main")
            self._flush_history_to_file_locked()
            return
        elif rec["level"] in ("fault", "warning") or event == (2, 1, 0, 3):
            key, name, desc = self._classify_active_fault(rec)
            if key in active:
                return
            if key == f'detector_{rec["id"]}':
                mb["detectors"].setdefault(rec["id"], Detector()).invalidate()
            elif key == f'controller_{rec["id"]}':
                mb["subboards"].setdefault(rec["id"], SubBoard()).invalidate()
            active[key] = {"name": name, "description": desc, "pending_history": rec}

        self._history_append_record(main_board_id, rec)
        self._flush_history_to_file_locked()

    def update_data(self, frame, received_at=None):
        """更新数据存储"""
        if received_at is None:
            received_at = monotonic()
        with self._lock:
            main_board_id = frame['main_board_id']
            sub_board_id = frame['sub_board_id']
            frame_type = frame['frame_type']
            data = frame['data']

            # 分区按 1 开始编号，0x02 + EX_ID 0 是上位机的下行命令。
            # 不能据此创建分区、主机或刷新会话心跳。
            if frame_type == 0x02 and sub_board_id == 0:
                return
            if frame_type == 0x01 and (sub_board_id != 0 or data[7] not in (0, 1)):
                return

            mb = self._ensure_main_board(main_board_id)

            # 任意该机帧都刷新心跳（原先只刷 0x01，仅有子板/探测器帧时会误判离线）
            if frame_type in (0x01, 0x02, 0x03, 0x04, 0x05, 0x10):
                board = mb['board']
                board.last_update_time = time.time()
                board.ever_seen = True
                if main_board_id not in self._session_hosts:
                    self._session_hosts.add(main_board_id)
                    if len(self._session_hosts) == 2:
                        for hid in self._session_hosts:
                            self.main_boards[hid]['control'].interrupt("多机总线，无法确认此前操作。")

            # 根据帧类型更新相应数据
            if frame_type == 0x01:  # 主板数据
                mb['board'].update_from_data(frame_type, data)
                mb['control'].on_status(data, received_at)
            elif frame_type == 0x02:  # 子板数据
                if sub_board_id not in mb['subboards']:
                    mb['subboards'][sub_board_id] = SubBoard()
                mb['subboards'][sub_board_id].update_from_data(frame_type, data)
                # 控制器恢复在线 → 中间栏清除并写入历史
                offline_key = "controller_" + str(sub_board_id)
                if data[0] and offline_key in mb['active_faults']:
                    self._flush_active_fault_to_history(main_board_id, offline_key, resolve_note="已恢复")
                    self._flush_history_to_file_locked()
                
            elif frame_type in [0x03, 0x04, 0x05]:  # 探测器数据
                if sub_board_id not in mb['detectors']:
                    mb['detectors'][sub_board_id] = Detector()
                mb['detectors'][sub_board_id].update_from_data(frame_type, data)
                # 探测器恢复在线 → 中间栏清除并写入历史
                offline_key = "detector_" + str(sub_board_id)
                if (frame_type != 0x03 or data[0]) and offline_key in mb['active_faults']:
                    self._flush_active_fault_to_history(main_board_id, offline_key, resolve_note="已恢复")
                    self._flush_history_to_file_locked()

            elif frame_type == 0x10:
                mb['control'].on_key_event(data)
                self._receive_event(main_board_id, data)

    def send_control(self, hid, command, revision, transmit):
        """在接收锁下复核并提交单帧。连接锁由 CANInterface 先取得。"""
        with self._lock:
            if type(hid) is not int or not 0 <= hid <= 255 or hid not in self.main_boards:
                return "未找到目标主机"
            state = self.main_boards[hid]['control']
            board = self._get_all_mainboard_status_unlocked(hid, time.time())[0]
            limits = state.describe(board, True, monotonic())
            if revision is not None and (type(revision) is not int or revision != state.revision):
                return "主机状态已变化，请重新核实后再操作。"
            reason = limits['controlReasons'][command]
            if reason:
                return reason
            transmit()
            state.submitted(command, monotonic(), board)
            return ""

    def get_host_snapshot(self, hid, connected=False):
        """详情页在同一批 CAN 数据、同一时刻判断主机和外设状态。"""
        with self._lock:
            now = time.time()
            rows = self._get_all_mainboard_status_unlocked(hid, now)
            if hid in self.main_boards:
                rows[0]['control'] = self.main_boards[hid]['control'].describe(rows[0], connected, monotonic())
            return (
                rows,
                self._get_all_detector_status_unlocked(hid, now),
                self._get_all_subboard_status_unlocked(hid, now),
                self.get_active_faults_list(hid),
            )

    def get_all_detector_status(self, main_board_id=None):
        with self._lock:
            return self._get_all_detector_status_unlocked(main_board_id, time.time())

    def _device_rows(self, main_board_id, group, now):
        for host_id, mb in self.main_boards.items():
            if main_board_id is not None and host_id != main_board_id:
                continue
            online = _fresh(mb['board'].last_update_time, now)
            for device_id, device in sorted(mb[group].items(), key=lambda item: int(item[0])):
                yield host_id, device_id, device, online

    def _get_all_detector_status_unlocked(self, main_board_id, now):
        rows = []
        for hid, device_id, det, online in self._device_rows(main_board_id, 'detectors', now):
            has_status = online and _fresh(det.status_time, now)
            has_values = online and _fresh(det.values_time, now)
            has_alarms = online and _fresh(det.alarms_time, now)
            rows.append({
                'hostname': f'主机{hid}',
                'zhujiid': hid,
                'detectorId': device_id,
                'isOnline': has_status or has_values or has_alarms,
                'lastUpdateTime': det.last_update_time,
                'hasStatus': has_status,
                'hasValues': has_values,
                'hasAlarms': has_alarms,
                'alarmFlagsActive': online and det.has_alarm_flags(now),
                'signalStrength': det.signal_strength if has_status else None,
                'faultStatus': det.fault_status if has_status else None,
                'alarmLevel': det.alarm_level if has_status else None,
                'coAlarmLevel': det.co_alarm_level if has_status else None,
                'smokeAlarmLevel': det.smoke_alarm_level if has_status else None,
                'tempAlarmLevel': det.temp_alarm_level if has_status else None,
                'vocAlarmLevel': det.voc_alarm_level if has_status else None,
                'hydrogenAlarmLevel': det.hydrogen_alarm_level if has_status else None,
                'sensorEnable': det.sensor_enable if has_values else None,
                'vocEnable': det.voc_enable if has_values else None,
                'temperature': det.temperature if has_values else None,
                'coValue': det.co_value if has_values else None,
                'smokeValue': det.smoke_value if has_values else None,
                'hydrogenValue': det.hydrogen_value if has_values else None,
                'vocValue': det.voc_value if has_values else None,
                'tempRiseAlarm': det.temp_rise_alarm if has_alarms else None,
                'tempExceedAlarm': det.temp_exceed_alarm if has_alarms else None,
                'smokeDetected': det.smoke_detected if has_alarms else None,
                'smokeExceedAlarm': det.smoke_exceed_alarm if has_alarms else None,
                'coRiseAlarm': det.co_rise_alarm if has_alarms else None,
                'coExceedAlarm': det.co_exceed_alarm if has_alarms else None,
                'h2RiseAlarm': det.h2_rise_alarm if has_alarms else None,
                'h2ExceedAlarm': det.h2_exceed_alarm if has_alarms else None,
                'vocRiseAlarm': det.voc_rise_alarm if has_alarms else None,
                'vocExceedAlarm': det.voc_exceed_alarm if has_alarms else None,
            })
        return rows

    def get_all_subboard_status(self, main_board_id=None):
        with self._lock:
            return self._get_all_subboard_status_unlocked(main_board_id, time.time())

    def _get_all_subboard_status_unlocked(self, main_board_id, now):
        rows = []
        for hid, device_id, sub, online in self._device_rows(main_board_id, 'subboards', now):
            valid = online and sub.is_online(now)
            rows.append({
                'hostname': f'主机{hid}',
                'zhujiid': hid,
                'subboardId': device_id,
                'isOnline': valid,
                'hasStatus': valid,
                'lastUpdateTime': sub.last_update_time,
                'signalStrength': sub.signal_strength if valid else None,
                'outputs': list(sub.outputs) if valid else [],
                'inputs': list(sub.inputs) if valid else [],
            })
        return rows
    
    # 故障/警报计数
    def count_from_active_faults(self, main_board_id):
        """从 active_faults 统计故障数、预警/报警数"""
        main_board = self.main_boards.get(main_board_id)
        if not main_board:
            return 0, 0
        fault_count = 0
        alert_count = 0
        active_faults = main_board.get("active_faults") or {}
        for item in active_faults.values():
            name = item.get("name", "")
            if name == "故障":
                fault_count += 1
            elif name == "警报" or name == "主机":
                alert_count += 1
        return fault_count, alert_count

    def get_all_mainboard_status(self, main_board_id=None):
        with self._lock:
            return self._get_all_mainboard_status_unlocked(main_board_id, time.time())

    def _sync_mainboard_offline_fault(self, board_id, board, is_online):
        """历史主机未连接时只显示离线，本次连接心跳中断才记录真实离线时间。"""
        mb = self.main_boards.get(board_id)
        if not mb:
            return
        active = mb.setdefault("active_faults", {})
        key = "mainboard_offline"
        if board.ever_seen and not is_online:
            if key not in active:
                active[key] = {
                    "name": "故障",
                    "description": "主板离线",
                    "transient": board_id not in self._session_hosts,
                    "pending_history": {
                        "time": time.time(),
                        "type": 4,
                        "id": 0,
                        "param0": 0,
                        "param1": 0,
                        "level": "fault",
                        "message": "主板离线",
                        "raw": [],
                    },
                }
                if not active[key]["transient"]:
                    self._history_append_record(board_id, active[key]["pending_history"])
                    self._flush_history_to_file_locked()
        elif key in active:
            self._flush_active_fault_to_history(board_id, key, resolve_note="已恢复")
            self._flush_history_to_file_locked()

    @classmethod
    def _alarm_summary(cls, mb, online, has_board_status, now):
        """主板 0x01 统计的是探测器台数。按设备、分区输入合并实时帧与未清事件。"""
        board = mb['board']
        level = board.max_alarm_level if has_board_status else 0
        detector_faults = set()
        detector_alerts = set()
        # 固件将所有非零 faults 都计入 0x01，包括启动(1)和初始化(4)。
        # 只减去有效的 0x03 里已解释的设备，不能把未知台数直接抹掉。
        nonfault_codes = set()
        initializing = False
        channel_alarm = False
        zone_inputs = set()
        other_faults = other_alerts = 0
        fire = False

        for key, item in mb['active_faults'].items():
            rec = item.get('pending_history') or {}
            severity, detector_id = cls._event_classification(item)
            if key == "manual" or rec.get('type') == History_data.Warning_Type:
                fire = True
                if rec.get('param0') == 33:  # 固件分区事件 ID = 分区号 * 3 + 输入下标
                    zone_inputs.add(divmod(rec['id'], 3))
                    continue
            if detector_id is not None:
                target = detector_faults if severity == 'fault' else detector_alerts
                target.add(detector_id)
                if severity == 'warning':
                    channel_alarm = True
            elif severity == 'fault':
                other_faults += 1
            else:
                other_alerts += 1

        if online:
            for device_id, sub in mb['subboards'].items():
                if sub.is_online(now):
                    zone_inputs.update((device_id, i) for i, active in enumerate(sub.inputs) if active)
            for device_id, det in mb['detectors'].items():
                if _fresh(det.status_time, now):
                    level = max(level, det.alarm_level)
                    if det.fault_status in (2, 3):
                        detector_faults.add(device_id)
                    elif det.fault_status in (1, 4):
                        nonfault_codes.add(device_id)
                        initializing |= det.fault_status == 4
                    if det.temp_alarm_level or det.smoke_alarm_level:
                        fire = True
                    if (det.temp_alarm_level or det.smoke_alarm_level
                            or det.co_alarm_level or det.voc_alarm_level or det.hydrogen_alarm_level
                            or det.fault_status == 1):
                        channel_alarm = True
                        detector_alerts.add(device_id)
                    elif det.alarm_level:
                        detector_alerts.add(device_id)
                if det.has_alarm_flags(now):
                    channel_alarm = True
                    detector_alerts.add(device_id)

        # 周期数只有总数，没有 ID。用它托底，避免晚连接漏掉边沿事件或反复叠加。
        unmatched = max(0, board.fault_count - len(detector_faults | nonfault_codes)) if has_board_status else 0
        faults = len(detector_faults) + unmatched + other_faults
        alerts = max(len(detector_alerts), board.alarm_count if has_board_status else 0, int(level > 0))
        # 此版 signal.c 的 BIT2 随总火警锁存。上位机晚接入时，分区输入
        # 可能已经恢复，0x10 也已错过。只用它托底，不能据此推断分区号。
        # 总体 1~3 级是预警。分区、明确的火警事件和主板火警位均可独立报火警。
        fire = fire or bool(zone_inputs) or level == 4 or (has_board_status and board.outputs[2])
        total_alerts = max(int(fire), alerts + len(zone_inputs) + other_alerts)
        status = (
            '离线' if not online else
            '火警' if fire else
            '异常' if faults or channel_alarm or other_alerts else
            '预警' if 1 <= level <= 3 else
            '异常' if total_alerts else
            '初始化' if initializing else
            '正常' if has_board_status else '待同步'
        )
        return {
            'status': status, 'is_fire_alarm': fire, 'alertLevel': level,
            'alertCount': total_alerts, 'faultCount': faults, 'unexplainedFaultCount': unmatched,
        }

    def _build_mainboard_status(self, board_id, board, now):
        online = _fresh(board.last_update_time, now)
        has_status = online and _fresh(board.status_time, now)
        self._sync_mainboard_offline_fault(board_id, board, online)
        mb = self.main_boards.get(board_id)
        if mb is None:
            summary = dict(status='未知', is_fire_alarm=False, alertLevel=0,
                           alertCount=0, faultCount=0, unexplainedFaultCount=0)
        else:
            summary = self._alarm_summary(mb, online, has_status, now)
        return {
            'hostname': f'主机{board_id}',
            'zhujiid': board_id,
            'sensorCount': board.detector_online_count if has_status else None,
            'subboardCount': board.subboard_online_count if has_status else None,
            'boardFaultCount': board.fault_count if has_status else None,
            'boardAlertCount': board.alarm_count if has_status else None,
            'boardAlertLevel': board.max_alarm_level if has_status else None,
            **summary,
            'inputs': list(board.inputs) if has_status else [],
            'outputs': list(board.outputs) if has_status else [],
            'is_auto_mode': board.is_auto_mode if has_status else None,
            'has_board_status': has_status,
            'last_update_time': board.status_time,
            'last_frame_time': board.last_update_time,
            'seen_this_session': board_id in self._session_hosts,
            'session_host_count': len(self._session_hosts),
            'is_online': online,
            'is_offline': not online,
        }

    def _get_all_mainboard_status_unlocked(self, main_board_id, now):
        """曾接入过的主机（ever_seen）一律保留在列表，离线不删。"""
        if main_board_id is not None:
            mb = self.main_boards.get(main_board_id)
            board = mb['board'] if mb else MainBoard()
            return [self._build_mainboard_status(main_board_id, board, now)]

        return [
            self._build_mainboard_status(board_id, mb['board'], now)
            for board_id, mb in sorted(self.main_boards.items())
            if mb['board'].ever_seen
        ]

    def is_board_online(self, board):
        """检查主板是否在线；从未收到帧视为离线。"""
        return _fresh(board.last_update_time, time.time())
    
    def get_history(self, main_board_id, limit=50):
        with self._lock:
            mb = self.main_boards.get(main_board_id)
            if not mb:
                return []
            return list(mb['history'].get_records(limit))
    
    def load_history_from_file(self, filepath=None):
        """
        启动时恢复历史：从 history.json 读出每个主机的 records，塞回 History_data.records
        文件格式：{"1":[rec,...], "2":[rec,...]}
        """
        path = filepath or self.history_file
        if not os.path.exists(path):
            return

        try:
            with open(path, "r", encoding="utf-8") as f:
                obj = json.load(f)
            if not isinstance(obj, dict):
                return

            with self._lock:
                for k, records in obj.items():
                    try:
                        main_id = int(k)
                    except Exception:
                        continue
                    if not isinstance(records, list):
                        continue
                    mb = self._ensure_main_board(main_id)
                    mb['history'].records = list(records)
                    # 有历史 = 接入过，列表保留；本会话未见帧 → 显示离线
                    mb['board'].ever_seen = True
                    mb['board'].last_update_time = 0.0
        except Exception as e:
            print(f"[HISTORY] load_history_from_file failed: {e}")

    def mark_all_boards_offline(self):
        """断开 CAN：全部标离线，但保留 ever_seen，控制系统列表不清空。"""
        with self._lock:
            self._session_hosts.clear()
            for mb in self.main_boards.values():
                # 已收到的事件已经入历史，断开本身不能证明故障恢复。
                mb['control'].interrupt("")
                mb['active_faults'].clear()
                mb['board'].last_update_time = 0.0
                mb['board'].status_time = 0.0
                for device in mb['detectors'].values():
                    device.invalidate()
                for device in mb['subboards'].values():
                    device.invalidate()

    # 兼容旧名
    def mark_all_boards_unseen(self):
        self.mark_all_boards_offline()

    def mark_history_dirty(self):
        with self._lock:
            self._history_dirty = True

    def flush_history_to_file(self, filepath=None, min_interval_sec=1.0):
        """
        把所有主机的历史 records 落盘到 history.json
        - min_interval_sec 用于限速，避免每帧都写盘
        - 先写临时文件再 os.replace，避免截断写中途掉电留下半截 JSON
        """
        with self._lock:
            self._flush_history_to_file_locked(filepath, min_interval_sec)

    def _flush_history_to_file_locked(self, filepath=None, min_interval_sec=1.0):
        """调用方须已持有 self._lock（或经 flush_history_to_file 进入）。"""
        if not self._history_dirty:
            return

        now = time.time()
        elapsed = now - self._history_last_flush if self._history_last_flush is not None else None
        if elapsed is not None and 0 <= elapsed < min_interval_sec:
            # 一个时间窗内只排一次尾部写盘，即使没有后续事件也会保存。
            if self._history_timer is None:
                def flush_pending():
                    with self._lock:
                        if self._history_timer is timer:
                            self._history_timer = None
                            self._flush_history_to_file_locked(filepath, min_interval_sec=0)

                timer = threading.Timer(min_interval_sec - elapsed, flush_pending)
                self._history_timer = timer
                timer.daemon = True
                timer.start()
            return
        if self._history_timer is not None:
            self._history_timer.cancel()
            self._history_timer = None

        path = filepath or self.history_file
        out = {}
        for main_id, mb in self.main_boards.items():
            hist = mb.get("history")
            if hist is None:
                continue
            out[str(main_id)] = list(hist.records)

        tmp_path = f"{path}.tmp"
        try:
            parent = os.path.dirname(os.path.abspath(path))
            if parent:
                os.makedirs(parent, exist_ok=True)
            with open(tmp_path, "w", encoding="utf-8") as f:
                json.dump(out, f, ensure_ascii=False, indent=2)
                f.flush()
                os.fsync(f.fileno())
            os.replace(tmp_path, path)
            self._history_dirty = False
            self._history_last_flush = now
        except Exception as e:
            try:
                if os.path.exists(tmp_path):
                    os.remove(tmp_path)
            except OSError:
                pass
            print(f"[HISTORY] flush_history_to_file failed: {e}")
