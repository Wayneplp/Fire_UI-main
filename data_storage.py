import json
import os
import threading
import time
from dataclasses import dataclass, field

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
    # 子版数据 (0x02帧)
    signal_strength: int = 0          # 在线信号强度
    outputs: list = field(default_factory=lambda: [False] * 2)  # 2个输出状态
    inputs: list = field(default_factory=lambda: [False] * 3)   # 3个输入状态

    def update_from_data(self, frame_type, data):
        """更新子板数据
        Args:
            frame_type: 帧类型
            data: 数据内容
        """
        if frame_type == 0x02:  # 子板数据帧
            self.signal_strength = data[0]
            self.outputs = [bool(data[1]), bool(data[2])]  # 2个输出状态
            self.inputs = [bool(data[3]), bool(data[4]), bool(data[5])]  # 3个输入状态

@dataclass
class Detector:
    # 状态数据 (0x03帧)
    signal_strength: int = 0          # 在线信号强度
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


    def update_from_data(self, frame_type, data):
        if frame_type == 0x03:  # 探测器状态帧
            self.signal_strength = data[0]
            self.fault_status = data[1]
            self.alarm_level = data[2]
            self.co_alarm_level = data[3]
            self.smoke_alarm_level = data[4]
            self.temp_alarm_level = data[5]
            self.voc_alarm_level = data[6]
            self.hydrogen_alarm_level = data[7]

        elif frame_type == 0x04:  # 探测器数值帧
            self.sensor_enable = data[0]
            self.voc_enable = data[1]
            self.temperature = data[2]
            self.co_value = data[3]
            self.smoke_value = data[4]
            self.hydrogen_value = data[5]
            self.voc_value = data[6]

        elif frame_type == 0x05:  # 探测器警报帧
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
    Event_Map = {
        () : ("fault_type","0")
    }

    def update_from_data(self, data):
        # data: 8 bytes payload，里面的数值你视为“码值”（0x..）
        param0 = int(data[0])
        param1 = int(data[1])
        event_id = int(data[2])
        event_type = int(data[3])

        level, msg = self._decode_message(event_type, event_id, param0, param1)

        rec = {
            "time": time.time(),
            "type": event_type,
            "id": event_id,
            "param0": param0,
            "param1": param1,
            "level": level,
            "message": msg,
            "raw": list(data),
        }

        # 十六进制方式打印，符合你“全是16进制”的习惯
        print(
            "[HISTORY 0x10] "
            f"type=0x{event_type:02X} id=0x{event_id:02X} "
            f"p0=0x{param0:02X} p1=0x{param1:02X} "
            f"level={level} msg={msg} raw={[f'0x{x:02X}' for x in rec['raw']]}"
        )

        # 网页补写 + MCU 0x10 常在短时间内各来一条，按关键字段去重
        if self.records:
            last = self.records[-1]
            same_key = (
                last.get("type") == event_type
                and last.get("id") == event_id
                and last.get("param0") == param0
                and last.get("param1") == param1
            )
            if same_key and (rec["time"] - float(last.get("time") or 0)) < 2.0:
                return

        self.records.append(rec)
        if len(self.records) > 2000:
            self.records = self.records[-2000:]

        # print(
        #     "DBG",
        #     "data=", data,
        #     "list=", list(data),
        #     "hex=", [f"0x{x:02X}" for x in data],
        #     "mapped:",
        #     f"type=0x{event_type:02X}",
        #     f"id=0x{event_id:02X}",
        #     f"p0=0x{param0:02X}",
        #     f"p1=0x{param1:02X}",
        #     "types:",
        #     type(data[0]), type(event_id)
        # )
   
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
            # 子板触发：p0=0x33
            if param0 == 0x21:
                board_id = event_id // 3
                input_id = event_id % 3
                return ("warning", f"{board_id}号分区{input_id + 1}号警报")
            # 探测器温度报警：data0==51
            if param0 == 0x33:  # 51
                return ("warning", f"探测器{event_id}温度报警")
            # # 温度报警：p0=0x51
            # if param0 == 0x51:
            #     return ("warning", f"探测器{event_id} 温度报警（等级=0x{param1:02X}）")
            # 探测器烟雾报警：data0==52
            if param0 == 0x34:  # 52
                return ("warning", f"探测器{event_id}烟雾报警")
            # # 烟雾报警：p0=0x52
            # if param0 == 0x52:
            #     return ("warning", f"探测器{event_id} 烟雾报警（等级=0x{param1:02X}）")
            # 探测器报警：data0==53
            if param0 == 0x35:  # 53
                return ("warning", f"探测器{event_id}报警")

            return ("warning", f"探测器{event_id} 预警/报警（code=0x{param0:02X}, level=0x{param1:02X}）")
        # ===================== Sensor (2) =====================
        if event_type == self.Sensor_Type:
            # MCU: data0==1 CO, data0==2 H2, data0==3 VOC
            if param0 == 0x01:
                return ("warning", f"{event_id}号CO报警")
            if param0 == 0x02:
                return ("warning", f"{event_id}号H2报警")
            if param0 == 0x03:
                return ("warning", f"{event_id}号VOC报警")
            return ("warning", f"{event_id}号气体报警（code=0x{param0:02X}）")
        # ===================== Control (3) =====================
        if event_type == self.Control_Type:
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
                    return ("info", f"用户点击手动报警")
                if param1 ==0x02:
                    return ("info", f"用户点击紧急启动")
                if param1 ==0x03:
                    return ("info", "用户点击紧急停止")
                if param1 == 0x04:
                    return ("info", "用户点击主机上紧急启动")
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
            # data0 == 3：灭火器开启/关闭；id=1/2 表示灭火器1/2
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
            # 按键长按5秒紧急启动：id=0x00, p0=0x02, p1=0x02/0x04
            if event_id == 0x00 and param0 == 0x02:
                if param1 == 0x02:
                    return ("info", "按键1长按5秒：紧急启动触发")
                if param1 == 0x04:
                    return ("info", "按键3长按5秒：紧急启动触发")
                return ("info", f"紧急启动触发（p1=0x{param1:02X}）")

            # 网页触发：event_id=0x00~0x1F, p1==0x00, p0==0/1
            if 0x00 <= event_id <= 0x1F and param1 == 0x00:
                if param0 == 0x01:
                    return ("info", f"网页触发：{event_id}号触发")
                if param0 == 0x00:
                    return ("info", f"网页触发：{event_id}号触发消失")
                return ("info", f"网页触发：{event_id}号（p0=0x{param0:02X}）")

            return ("info", f"控制事件 id=0x{event_id:02X}（p0=0x{param0:02X}, p1=0x{param1:02X}）")
        
        
        
            # ===================== Fault (4) =====================
        if event_type == self.Fault_Type:
            # 电源故障：id=0x29, p0=0x29, p1=0x29/0x2A
            if event_id == 41 and param0 == 41 :
                if param1 == 41:
                    return ("fault", "主电故障，备电工作")
                if param1 == 42:
                    return ("fault", "备电故障")
                if param1 == 40:
                    return ("fault", "恢复主电工作")     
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
            if param0 == 0x02:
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
            return ("info", f"{event_id}号触发{suffix}")

        # ===================== Out (6) =====================
        if event_type == self.Out_Type:
            # MCU: data1==1 ? "开启" : "关闭"
            suffix = "开启" if param1 == 0x01 else "关闭"
            return ("info", f"{event_id}号输出{suffix}")
        return ("unknown", f"未知类型记录 type=0x{event_type:02X} id=0x{event_id:02X} p0=0x{param0:02X} p1=0x{param1:02X}")

    
    def get_records(self, limit=50):
        """
        返回最近 limit 条历史记录
        """
        return self.records[-limit:]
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
        # CAN 回调 / UI 读 / 落盘共用；RLock 避免 update→flush 重入死锁
        self._lock = threading.RLock()
        # ===== 历史落盘配置 =====
        self.history_file = "history.json"
        self._history_dirty = False
        self._history_last_flush = 0.0

    def _ensure_main_board(self, main_board_id):
        """调用方须已持有 self._lock。"""
        if main_board_id not in self.main_boards:
            self.main_boards[main_board_id] = {
                'board': MainBoard(),
                'subboards': {},
                'detectors': {},
                'history': History_data(),
                'active_faults': {},
            }
        return self.main_boards[main_board_id]

    def apply_web_control_history(self, hostid, cmd, param1=0):
        """网页控制成功后的内存副作用：模式乐观更新 + 历史补写（内部加锁）。"""
        cmd = str(cmd).lower()
        with self._lock:
            mb = self._ensure_main_board(hostid)
            if cmd in ("auto", "manual"):
                mb['board'].is_auto_mode = (cmd == "auto")
                event_id = 0x01 if cmd == "auto" else 0x00
                payload = [0x02, 0x06, event_id, 3, 0, 0, 0, 0]
                mb['history'].update_from_data(payload)
            elif cmd in ("fire_on", "fire_off"):
                fire_id = (int(param1) & 0xFF) + 1
                if fire_id not in (1, 2):
                    fire_id = 1
                p1 = 0x01 if cmd == "fire_on" else 0x00
                payload = [0x03, p1, fire_id, 3, 0, 0, 0, 0]
                mb['history'].update_from_data(payload)
            else:
                return
            self._history_dirty = True
        self.flush_history_to_file(min_interval_sec=0)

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
                out.append({
                    "name": item.get("name", "故障"),
                    "description": item.get("description", ""),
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
        """直接追加一条历史（调用方已持锁）。"""
        if not rec:
            return
        hist = self.main_boards[main_board_id]['history']
        hist.records.append(dict(rec))
        if len(hist.records) > 2000:
            hist.records = hist.records[-2000:]
        self._history_dirty = True

    def _flush_active_fault_to_history(self, main_board_id, fault_key, resolve_note=None):
        """
        故障/警报从中间栏移除时写入历史。
        发生时只进 active_faults；解决后才进历史记录。
        """
        active = self.main_boards[main_board_id].setdefault('active_faults', {})
        item = active.pop(fault_key, None)
        if not item:
            return
        # PC 合成的主板离线：恢复时单独记一条
        if fault_key == "mainboard_offline":
            self._history_append_record(main_board_id, {
                "time": time.time(),
                "type": 4,
                "id": 0,
                "param0": 0,
                "param1": 0,
                "level": "info",
                "message": resolve_note or "主板离线（已恢复）",
                "raw": [],
            })
            return
        pending = item.get("pending_history")
        if isinstance(pending, dict):
            rec = dict(pending)
            # 解决时刻入历史；文案保留原故障描述，便于对照
            rec["time"] = time.time()
            if resolve_note:
                rec["message"] = f"{item.get('description', rec.get('message', ''))}（{resolve_note}）"
            else:
                desc = item.get("description") or rec.get("message") or ""
                rec["message"] = f"{desc}（已恢复）" if desc else "故障已恢复"
            self._history_append_record(main_board_id, rec)
        else:
            self._history_append_record(main_board_id, {
                "time": time.time(),
                "type": 4,
                "id": 0,
                "param0": 0,
                "param1": 0,
                "level": "info",
                "message": f"{item.get('description', '故障')}（已恢复）",
                "raw": [],
            })

    def _flush_all_active_faults_to_history(self, main_board_id, resolve_note="已清除"):
        """复位等：中间栏全部落地历史后清空。"""
        active = self.main_boards[main_board_id].setdefault('active_faults', {})
        for key in list(active.keys()):
            if key == "mainboard_offline":
                # 仍离线的合成项：复位不落历史，稍后由心跳同步加回
                active.pop(key, None)
                continue
            self._flush_active_fault_to_history(main_board_id, key, resolve_note=resolve_note)

    def _classify_active_fault(self, message, event_id, level):
        """把解码文案映射到 active_faults 的 key/展示名。"""
        if "手动报警" in message:
            return "manual", "主机", "手动报警触发"
        if "备电" in message or "主电" in message or event_id == 41:
            return "power", "故障", message
        if "控制器" in message and "离线" in message:
            return "controller_" + str(event_id), "故障", message
        if "探测器" in message and "离线" in message:
            return "detector_" + str(event_id), "故障", message
        if "CAN1" in message:
            return "can1", "故障", message
        if "CAN2" in message:
            return "can2", "故障", message
        return message, ("故障" if level == "fault" else "警报"), message

    def _make_pending_history(self, data, level, message):
        param0 = int(data[0])
        param1 = int(data[1])
        event_id = int(data[2])
        event_type = int(data[3])
        return {
            "time": time.time(),
            "type": event_type,
            "id": event_id,
            "param0": param0,
            "param1": param1,
            "level": level,
            "message": message,
            "raw": list(data),
        }

    def update_data(self, frame):
        """更新数据存储"""
        with self._lock:
            main_board_id = frame['main_board_id']
            sub_board_id = frame['sub_board_id']
            frame_type = frame['frame_type']
            data = frame['data']

            self._ensure_main_board(main_board_id)

            # 任意该机帧都刷新心跳（原先只刷 0x01，仅有子板/探测器帧时会误判离线）
            if frame_type in (0x01, 0x02, 0x03, 0x04, 0x05, 0x10):
                board = self.main_boards[main_board_id]['board']
                board.last_update_time = time.time()
                board.ever_seen = True

            # 根据帧类型更新相应数据
            if frame_type == 0x01:  # 主板数据
                self.main_boards[main_board_id]['board'].update_from_data(frame_type, data)
                
            elif frame_type == 0x02:  # 子板数据
                if sub_board_id not in self.main_boards[main_board_id]['subboards']:
                    self.main_boards[main_board_id]['subboards'][sub_board_id] = SubBoard()
                self.main_boards[main_board_id]['subboards'][sub_board_id].update_from_data(frame_type, data)
                # 控制器恢复在线 → 中间栏清除并写入历史
                offline_key = "controller_" + str(sub_board_id)
                if offline_key in self.main_boards[main_board_id].setdefault('active_faults', {}):
                    self._flush_active_fault_to_history(main_board_id, offline_key, resolve_note="已恢复")
                    self._flush_history_to_file_locked()
                
            elif frame_type in [0x03, 0x04, 0x05]:  # 探测器数据
                if sub_board_id not in self.main_boards[main_board_id]['detectors']:
                    self.main_boards[main_board_id]['detectors'][sub_board_id] = Detector()
                self.main_boards[main_board_id]['detectors'][sub_board_id].update_from_data(frame_type, data)
                # 探测器恢复在线 → 中间栏清除并写入历史
                offline_key = "detector_" + str(sub_board_id)
                if offline_key in self.main_boards[main_board_id].setdefault('active_faults', {}):
                    self._flush_active_fault_to_history(main_board_id, offline_key, resolve_note="已恢复")
                    self._flush_history_to_file_locked()

            elif frame_type == 0x10:
                # 故障/警报：先只进中间栏；解决后再进历史。操作类 info 仍直接进历史。
                hist = self.main_boards[main_board_id]['history']
                param0 = int(data[0])
                param1 = int(data[1])
                event_id = int(data[2])
                event_type = int(data[3])
                level, message = hist._decode_message(event_type, event_id, param0, param1)
                active_faults = self.main_boards[main_board_id].setdefault('active_faults', {})

                if not message or message == "Null":
                    pass
                elif "复位" in message:
                    # 中间栏未解决项全部落历史，再记复位本身
                    self._flush_all_active_faults_to_history(main_board_id, resolve_note="复位清除")
                    hist.update_from_data(data)
                    self._history_dirty = True
                    self._flush_history_to_file_locked()
                elif "恢复主电" in message:
                    if "power" in active_faults:
                        self._flush_active_fault_to_history(main_board_id, "power", resolve_note="已恢复")
                    hist.update_from_data(data)
                    self._history_dirty = True
                    self._flush_history_to_file_locked()
                elif level in ("fault", "warning"):
                    # 当前故障/警报：只进中间栏，不进历史
                    fault_key, fault_name, fault_desc = self._classify_active_fault(
                        message, event_id, level
                    )
                    active_faults[fault_key] = {
                        "name": fault_name,
                        "description": fault_desc,
                        "pending_history": self._make_pending_history(data, level, message),
                    }
                else:
                    # 消音/模式/灭火器等操作日志：直接进历史
                    hist.update_from_data(data)
                    self._history_dirty = True
                    self._flush_history_to_file_locked()
        # 在更新完数据后打印所有主板信息
        '''
        print("\n=== 所有主板数据 ===")
        for board_id, board_data in self.main_boards.items():
            print(f"\n主板 {board_id}:")
            print("主板状态:", vars(board_data['board']))
            print(f"子板数量: {len(board_data['subboards'])}")
            if board_data['subboards']:
                print("子板列表:")
                for sub_id, sub in board_data['subboards'].items():
                    print(f"  子板 {sub_id}: {vars(sub)}")
            print(f"探测器数量: {len(board_data['detectors'])}")
            if board_data['detectors']:
                print("探测器列表:")
                for det_id, det in board_data['detectors'].items():
                    print(f"  探测器 {det_id}: {vars(det)}")
        print("=" * 50)
        '''

    def get_all_detector_status(self, main_board_id=None):
        with self._lock:
            return self._get_all_detector_status_unlocked(main_board_id)

    def _get_all_detector_status_unlocked(self, main_board_id=None):
        """获取指定主板下的所有探测器状态
        Args:
            main_board_id: 主板ID，如果为None则获取所有主板的探测器状态
        """
        status_list = []
        
        if main_board_id is not None:
            # 获取指定主板的探测器状态
            if main_board_id in self.main_boards:
                main_board = self.main_boards[main_board_id]
                # 将字典的items转换为列表并按探测器ID排序
                sorted_detectors = sorted(main_board['detectors'].items(), key=lambda x: int(x[0]))
                
                for detector_id, detector in sorted_detectors:
                    status = {
                        'hostname': f'主机{main_board_id}',
                        'zhujiid':main_board_id,
                        'detectorId': detector_id,
                        # 状态数据 (0x03帧)
                        'signalStrength': detector.signal_strength,
                        'faultStatus': detector.fault_status,
                        'alarmLevel': detector.alarm_level,
                        'coAlarmLevel': detector.co_alarm_level,
                        'smokeAlarmLevel': detector.smoke_alarm_level,
                        'tempAlarmLevel': detector.temp_alarm_level,
                        'vocAlarmLevel': detector.voc_alarm_level,
                        'hydrogenAlarmLevel': detector.hydrogen_alarm_level,
                        # 数值数据 (0x04帧)
                        'sensorEnable': detector.sensor_enable,
                        'vocEnable': detector.voc_enable,
                        'temperature': detector.temperature,
                        'coValue': detector.co_value,
                        'smokeValue': detector.smoke_value,
                        'hydrogenValue': detector.hydrogen_value,
                        'vocValue': detector.voc_value,
                        # 警报数据 (0x05帧)
                        'tempRiseAlarm': detector.temp_rise_alarm,
                        'tempExceedAlarm': detector.temp_exceed_alarm,
                        'smokeDetected': detector.smoke_detected,
                        'smokeExceedAlarm': detector.smoke_exceed_alarm,
                        'coRiseAlarm': detector.co_rise_alarm,
                        'coExceedAlarm': detector.co_exceed_alarm,
                        'h2RiseAlarm': detector.h2_rise_alarm,
                        'h2ExceedAlarm': detector.h2_exceed_alarm,
                        'vocRiseAlarm': detector.voc_rise_alarm,
                        'vocExceedAlarm': detector.voc_exceed_alarm
                    }
                    status_list.append(status)
        else:
            # 获取所有主板的探测器状态
            for main_id, main_board in self.main_boards.items():
                # 将字典的items转换为列表并按探测器ID排序
                sorted_detectors = sorted(main_board['detectors'].items(), key=lambda x: int(x[0]))
                
                for detector_id, detector in sorted_detectors:
                    status = {
                        'hostname': f'主机{main_id}',
                        'zhujiid': main_id,
                        'detectorId': detector_id,
                        # ... 同上所有状态数据 ...
                    }
                    status_list.append(status)
                    
        return status_list

    def get_all_subboard_status(self, main_board_id=None):
        with self._lock:
            return self._get_all_subboard_status_unlocked(main_board_id)

    def _get_all_subboard_status_unlocked(self, main_board_id=None):
        """获取指定主板下的所有子板状态
        Args:
            main_board_id: 主板ID，如果为None则获取所有主板的子板状态
        """
        status_list = []
        
        if main_board_id is not None:
            # 获取指定主板的子板状态
            if main_board_id in self.main_boards:
                main_board = self.main_boards[main_board_id]
                # 将字典的items转换为列表并按子板ID排序
                sorted_subboards = sorted(main_board['subboards'].items(), key=lambda x: int(x[0]))
                
                for sub_id, subboard in sorted_subboards:
                    status = {
                        'hostname': f'主机{main_board_id}',
                        'zhujiid': main_board_id,
                        'subboardId': sub_id,
                        'signalStrength': subboard.signal_strength,
                        'outputs': subboard.outputs,
                        'inputs': subboard.inputs
                    }
                    status_list.append(status)
        else:
            # 获取所有主板的子板状态
            for main_id, main_board in self.main_boards.items():
                # 将字典的items转换为列表并按子板ID排序
                sorted_subboards = sorted(main_board['subboards'].items(), key=lambda x: int(x[0]))
                
                for sub_id, subboard in sorted_subboards:
                    status = {
                        'hostname': f'主机{main_id}',
                        'zhujiid': main_id,
                        'subboardId': sub_id,
                        'signalStrength': subboard.signal_strength,
                        'outputs': subboard.outputs,
                        'inputs': subboard.inputs
                    }
                    status_list.append(status)
                    
        return status_list
    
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
            return self._get_all_mainboard_status_unlocked(main_board_id)

    def _sync_mainboard_offline_fault(self, board_id, board, is_online):
        """PC 心跳判定离线时写入 active_faults；恢复在线则落历史。调用方须已持锁。"""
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
        elif key in active:
            self._flush_active_fault_to_history(board_id, key, resolve_note="已恢复")
            self._flush_history_to_file_locked()

    def _build_mainboard_status(self, board_id, board):
        """组装单台主机状态；离线时通过 active_faults 计入「主板离线」。"""
        is_online = self.is_board_online(board)
        self._sync_mainboard_offline_fault(board_id, board, is_online)
        fault_count, alert_count = self.count_from_active_faults(board_id)
        return {
            'hostname': f'主机{board_id}',
            'zhujiid': board_id,
            'sensorCount': board.detector_online_count,
            'faultCount': fault_count,
            'alertCount': alert_count,
            'alertLevel': board.max_alarm_level,
            'inputs': list(board.inputs) if board.inputs is not None else [False] * 8,
            'outputs': list(board.outputs) if board.outputs is not None else [False] * 8,
            'is_auto_mode': board.is_auto_mode,
            'is_offline': not is_online,
            'status': '离线' if not is_online else (
                '火警' if board.max_alarm_level >= 3 else
                '异常' if (fault_count > 0 or alert_count > 0) else
                '正常'
            ),
        }

    def _get_all_mainboard_status_unlocked(self, main_board_id=None):
        """获取主板状态。曾接入过的主机（ever_seen）一律保留在列表，离线不删。"""
        if main_board_id is not None:
            if main_board_id in self.main_boards:
                board = self.main_boards[main_board_id]['board']
                return [self._build_mainboard_status(main_board_id, board)]
            return [{
                'hostname': f'主机{main_board_id}',
                'zhujiid': main_board_id,
                'sensorCount': 0,
                'faultCount': 0,
                'alertCount': 0,
                'alertLevel': 0,
                'inputs': [False] * 8,
                'outputs': [False] * 8,
                'is_auto_mode': True,
                'status': '未知',
            }]

        status_list = []
        for board_id, mb in self.main_boards.items():
            board = mb['board']
            # 从未接入过的不进控制系统列表；接入过的（含离线）一律保留
            if not board.ever_seen:
                continue
            status_list.append(self._build_mainboard_status(board_id, board))

        status_list.sort(key=lambda x: x['zhujiid'])
        return status_list

    def is_board_online(self, board):
        """检查主板是否在线；从未收到帧视为离线。"""
        if not board.last_update_time or board.last_update_time <= 0:
            return False
        return (time.time() - board.last_update_time) <= 10
    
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
            for mb in self.main_boards.values():
                mb['board'].last_update_time = 0.0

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
        if min_interval_sec > 0 and (now - self._history_last_flush) < min_interval_sec:
            return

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
   