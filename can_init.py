import can
import logging
import json
import webview
import os
import sys
import atexit
from queue import Queue, Empty
from data_storage import DataStorage, MainBoard, History_data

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
        
        # 初始化默认值，即使没有检测到PCAN设备
        self.channel = ''
        self.device_name = ''
        self.bitrate = 250000  # 默认波特率250000   
        self.interface = ''
        self.fd = False  # 默认不使用CAN FD
        
        # 探测 PCAN 设备
        self.pcan_info = self.search_pcan_devices()
        # 如果检测到PCAN设备，设置相应的参数
        if self.pcan_info:
            self.channel = self.pcan_info['Channel'] 
            self.device_name = self.pcan_info['Device_name']
            self.interface = self.pcan_info['Interface']
        
        self.data_queue = Queue()   # 用于存放接收到的 CAN 帧（已经整理成 dict）
        self.latest_frame = None   # 用于存放最新解析的 CAN 帧
        

    def search_pcan_devices(self):      # 检测可用的Pcan数量和信息
        # import os, sys, platform, ctypes, traceback

        # print(">>> ENTER search_pcan_devices")
        # print("arch:", platform.architecture())
        # print("exe:", sys.executable)
        # exe_dir = os.path.dirname(sys.executable) if getattr(sys, "frozen", False) else os.path.abspath(".")
        # print("exe_dir:", exe_dir)

        # # 1) 确保 exe 目录进入 DLL 搜索路径（必须在 import pcan 前做）
        # if hasattr(os, "add_dll_directory"):
        #     os.add_dll_directory(exe_dir)

        # # 2) 直接用 ctypes 测 PCANBasic.dll 能不能加载（一步见生死）
        # try:
        #     ctypes.WinDLL("PCANBasic.dll")
        #     print("PCANBasic.dll: LOAD OK")
        # except Exception as e:
        #     print("PCANBasic.dll: LOAD FAIL ->", repr(e))
        #     print("HINT: 这基本就是位数/依赖/DLL路径问题")
        #     traceback.print_exc()

        # # 3) 强制导入 python-can 的 pcan 后端（避免冻结裁剪/注册不到）
        # try:
        #     import can
        #     print("python-can version:", can.__version__)
        #     import can.interfaces.pcan
        #     import can.interfaces.pcan.pcan
        #     print("pcan backend import: OK")
        # except Exception as e:
        #     print("pcan backend import: FAIL ->", repr(e))
        #     traceback.print_exc()

        # # 4) 再探测一次
        # try:
        #     import can
        #     configs = can.detect_available_configs()
        #     print("PCAN configs:", configs)
        # except Exception as e:
        #     print("detect_available_configs FAIL ->", repr(e))
        #     traceback.print_exc()

        # return []
    

    # ============================================================================
        configs = can.detect_available_configs() # 获取CAN接口的配置信息
        pcan_configs = [cfg for cfg in configs if cfg.get("interface") == "pcan"] # 过滤出PCAN接口的配置信息               
        # print(type(pcan_configs))
        # pcan_configs里是列表里嵌套字典
        """
        pcan_configs字典第一个Pcan默认设置是
        interface: pcan
        channel: PCAN_USBBUS1
        supports_fd: False
        fd: False
        controller_number: 0
        device_id: 255
        device_name: PEAK-System PCAN USB
        device_type: 5
        channel_condition: 2
        """
        self.pcan_info = {}             # 先放一个空字典
        if(len(pcan_configs))==0:       # 如果没有检测到pcan设备直接返回空列表
            self.channel = ''
            self.device_name = ''
            self.interface = ''
            return self.pcan_info
        elif(len(pcan_configs))==1:     # 如果检测到一个pcan设备就返回这个设备的信息
            self.pcan_info['Device_name'] = pcan_configs[0]['device_name']
            self.pcan_info['Channel'] = pcan_configs[0]['channel']
            self.pcan_info['Interface']= pcan_configs[0]['interface']
            self.device_name = self.pcan_info['Device_name']
            self.channel = self.pcan_info['Channel']
            self.interface = self.pcan_info['Interface']
            # print(f"pcan_list",pcan_list)
            return self.pcan_info
        else:
            # 多设备时不 raise，避免应用启动/搜索阶段直接崩掉；取第一个并带 warning
            first = pcan_configs[0]
            names = ", ".join(
                str(c.get("device_name") or c.get("channel") or "?") for c in pcan_configs
            )
            warning = (
                f"检测到{len(pcan_configs)}个 PCAN 设备，已选用第一个"
                f"（{first.get('device_name', first.get('channel', '?'))}）。"
                f"全部设备: {names}"
            )
            logging.warning(warning)
            self.pcan_info['Device_name'] = first['device_name']
            self.pcan_info['Channel'] = first['channel']
            self.pcan_info['Interface'] = first['interface']
            self.pcan_info['warning'] = warning
            self.device_name = self.pcan_info['Device_name']
            self.channel = self.pcan_info['Channel']
            self.interface = self.pcan_info['Interface']
            return self.pcan_info

    def connect(self):
        # 直接判断一下有没有探测到 PCAN：
        if not self.pcan_info:
            return {"status": "Error", "error": "未检测到 PCAN 设备，无法连接"}
        """连接到 PCAN 设备"""
        try:
            if self.is_connected:           #self.is_connected 初始值是 False
                return {"status": "Error", "error": "已经连接到 PCAN 设备"}
            
            # 使用 python-can 库连接到 PCAN 设备
            self.bus = can.Bus(
                channel=self.channel,
                interface=self.interface,
                bitrate=self.bitrate,
                fd=self.fd
            )
            self.is_connected = True
            # --------------------------------------第一个print-----------
            print(f"已连接到 PCAN 设备: {self.device_name}，通道: {self.channel}，波特率: {self.bitrate},Pcan已连接")
            
            # 启动CAN消息监听
            self.start_notifier()
            
            return {"status": "Connected"}
        except Exception as e:
            return {"status": "Error", "error": str(e)}

    def disconnect(self):               # 断开与 PCAN 设备的连接
        print(f" 开始断开CAN连接，当前状态：is_connected={self.is_connected}, notifier={self.notifier}, bus={self.bus}")
        try:
            # 无论是否连接，都尝试关闭资源
            if self.notifier:
                print("DEBUG: 停止Notifier")
                self.notifier.stop()        # 停止Notifier
                self.notifier = None        # 清空notifier引用
            if self.bus:
                print("DEBUG: 关闭Bus")
                self.bus.shutdown()         # 关闭总线连接
                self.bus = None             # 清空bus引用
            print(f"DEBUG: 已断开与 PCAN 设备: {self.device_name} 的连接")
            return {"status": "Disconnected"}
        except Exception as e:
            print(f"DEBUG: 断开CAN连接时发生异常: {e}")
            import traceback
            traceback.print_exc()
            return {"status": "Error", "error": str(e)}
        finally:
            # 重置所有状态
            # 不管上面有没有抛异常，都强制认为逻辑上“别再用这个连接了”
            self.is_connected = False
            self.reader = None
    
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
            self.notifier = can.Notifier(self.bus, [self.on_can_msg])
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
        if DEBUG_CAN:
            logger.debug("收到CAN帧: %s", msg)
        parsed = self._parse_can_frame(msg)
        if parsed is not None:
            if DEBUG_CAN:
                logger.debug("解析后的CAN帧: %s", parsed)
            self.process_parsed_frame(parsed)
        elif DEBUG_CAN:
            logger.debug("CAN帧解析失败: %s", msg)

    def _parse_can_frame(self, msg): #解析CAN的信号了
        #  0x 手动加16进制的前缀
        #  {msg.arbitration_id:08X} → 格式化成 8 位的十六进制（大写） 
        #  0  不足补零
        #  8 总宽度8位
        #  X 十六进制大写
        # --------------------------------------第三个print---------------
        print(f"开始解析CAN帧: ID=0x{msg.arbitration_id:08X}, DLC={msg.dlc}, 数据={[hex(b) for b in msg.data]}, 扩展ID={msg.is_extended_id}")
        # 1）过滤错误帧 / 远程帧
        if msg.is_error_frame or msg.is_remote_frame:
            print(f"DEBUG: 过滤错误帧/远程帧")
            return None   
        # 2）保证长度 = 8
        if msg.dlc != 8:
            print(f"DEBUG: 帧长度不等于8，跳过")
            return None 
        # 3）解析 ID：cmd | board_id | 0xF5 | ex_id
        #  CAN ID 是32bit的 | cmd(8bit) | board_id(8bit) | fixed(8bit) | ex_id(8bit) |
        can_id = msg.arbitration_id
        cmd     = (can_id >> 24) & 0xFF
        board_id= (can_id >> 16) & 0xFF
        fixed   = (can_id >> 8)  & 0xFF
        ex_id   = can_id & 0xFF

        print(f"解析ID: cmd=0x{cmd:02X}, board_id=0x{board_id:02X}, fixed=0x{fixed:02X}, ex_id=0x{ex_id:02X}")
        
        # 固定帧的判断
        if fixed != 0xF5:
            print(f"DEBUG: 固定字节不是0xF5，跳过")
            return None

        # 4）解析数据部分
        if len(msg.data) != 8:
            print(f"DEBUG: 数据长度不等于8，跳过")
            return None
        data_list = list(msg.data)
        print(f"解析数据，数据列表: {[hex(b) for b in data_list]}")

        # # 这里直接转成 “0xXX” 字符串
        # frame = {
        #     'frame_type'    : f"0x{cmd:02X}",
        #     'main_board_id' : f"0x{board_id:02X}",
        #     'sub_board_id'  : f"0x{ex_id:02X}",
        #     'data'          : [f"0x{b:02X}" for b in data_list],
        # }

        frame = {
            'frame_type': cmd,          # int，例如 0x01
            'main_board_id': board_id,  # int，例如 0x05
            'sub_board_id': ex_id,      # int，例如 0x01
            'data': data_list           # [int, int, ...]
        }
        return frame



    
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
    def process_parsed_frame(self, parsed):#接收解析层的数据(parsed)，更新最新状态，并入队
        # 1）更新最新帧（应用层最重要的功能）
        self.latest_frame = parsed
         # 2）喂给 DataStorage（如果有
        if self.data_storage is not None:
            print(f"更新DataStorage: {parsed}")
            print(f"----------------------------------------------------------------结束解析--------------------------------------------------------------------")

            self.data_storage.update_data(parsed)
        # 3）入队，让其他线程/UI 可以取（限制队列长度，防止长期运行内存膨胀）
        while self.data_queue.qsize() >= CAN_QUEUE_MAX:
            try:
                self.data_queue.get_nowait()
            except Empty:
                break
        self.data_queue.put(parsed)
    
    def send_can_frame(self, main_board_id, msg_type, data):
        """按 STM32 网页控制协议发送 CAN 扩展帧。

        ExtId 高字节为 msg_type；Data[0]/Data[1] 为控制参数。
        """
        if not self.is_connected or self.bus is None:
            return {'status': 'Error', 'message': 'PCAN 未连接，无法发送命令'}
        try:
            payload = list(data[:8]) + [0x00] * 8
            payload = payload[:8]
            can_id = (msg_type << 24) | (main_board_id << 16) | (0xF5 << 8)
            msg = can.Message(
                arbitration_id=can_id,
                data=payload,
                is_extended_id=True,
            )
            self.bus.send(msg)
            print(
                f"发送CAN控制: id=0x{can_id:08X}, "
                f"msg_type=0x{msg_type:02X}, data={[hex(b) for b in payload]}"
            )
            return {'status': 'OK'}
        except Exception as e:
            print(f"发送CAN控制命令失败: {e}")
            return {'status': 'Error', 'message': str(e)}

    def send_web_control(self, main_board_id, command, param1=0, param2=0):
        """STM32 网页 CAN 控制协议封装。

        msg_type 0x00: 锁控制 web_control_lock(Data[0], 1-Data[1])
        msg_type 0x01: 网页触发 web_trig(Data[0], Data[1])
        msg_type 0x02: 系统状态 Data[0]=0手动/1自动/2灭火器开/3灭火器关/6复位
        """
        command = str(command).lower()
        if command == 'manual':
            return self.send_can_frame(main_board_id, 0x02, [0x00, 0x00])
        if command == 'auto':
            return self.send_can_frame(main_board_id, 0x02, [0x01, 0x00])
        if command == 'fire_on':
            return self.send_can_frame(main_board_id, 0x02, [0x02, param1 & 0xFF])
        if command == 'fire_off':
            return self.send_can_frame(main_board_id, 0x02, [0x03, param1 & 0xFF])
        if command == 'reset':
            return self.send_can_frame(main_board_id, 0x02, [0x06, 0x00])
        if command == 'lock':
            return self.send_can_frame(main_board_id, 0x00, [param1 & 0xFF, param2 & 0xFF])
        if command == 'trigger':
            return self.send_can_frame(main_board_id, 0x01, [param1 & 0xFF, param2 & 0xFF])
        return {'status': 'Error', 'message': f'未知控制命令: {command}'}


# if __name__ == "__main__":
#     can_interface = CANInterface()              #can初始化
#     connect_result = can_interface.connect()    #连接pcan设备
#     if connect_result['status'] == "OK":        #连接成功
#         print("开始接收CAN数据，按 Ctrl+C 停止...")
#         try:
#             while True:
#                 if not can_interface.data_queue.empty():
#                     frame = can_interface.data_queue.get()
#                     # print(f"Received CAN Frame: {frame}")
#         except KeyboardInterrupt:
#             print("Stopping CAN interface...")
#         finally:
#             can_interface.disconnect()
#     else:
#         print(f"Failed to connect to PCAN device: {connect_result['error']}")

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
    def connect_can(self):                  #"""前端调用：连接 PCAN"""
        result = self.can_interface.connect()  # 就是 connect() 里返回的那个 dict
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
        try:
            # 标离线，但保留曾接入主机，列表不清空
            self.data_storage.mark_all_boards_offline()
        except Exception as e:
            logger.warning("断开后标记主机离线失败: %s", e)
        return{
            "status": result["status"],
            "is_connected":self.can_interface.is_connected,
            "current_port": None
        }


    def get_can_status(self):               #"""前端调用：查看连接状态 + 设备信息"""
        return {
            "is_connected": self.can_interface.is_connected,
            "pcan_info": self.can_interface.pcan_info
        }

    def getHostProblem(self,hostStatus):
        
        # 有故障/警报，或主板离线，都进故障栏（返回独立副本，避免与 hostStatus 共享引用）
        hostProblems = []
        for host in hostStatus or []:
            is_offline = bool(host.get('is_offline')) or host.get('status') == '离线'
            if not (
                is_offline
                or host.get('faultCount', 0) > 0
                or host.get('alertLevel', 0) > 0
                or host.get('alertCount', 0) > 0
            ):
                continue

            descriptions = []
            if is_offline:
                descriptions.append('主板离线')

            if host.get('alertLevel', 0) > 0:
                descriptions.append(f'最高警报级别{host["alertLevel"]}')

            if host.get('alertCount', 0) > 0:
                descriptions.append(f'出现{host["alertCount"]}个警报')

            # 离线已单独写「主板离线」，其余故障数扣 1，避免「出现1个故障」重复指同一条
            extra_faults = int(host.get('faultCount', 0) or 0)
            if is_offline:
                extra_faults = max(0, extra_faults - 1)
            if extra_faults > 0:
                descriptions.append(f'出现{extra_faults}个故障')

            item = {
                'hostname': host.get('hostname'),
                'zhujiid': host.get('zhujiid'),
                'sensorCount': host.get('sensorCount', 0),
                'faultCount': host.get('faultCount', 0),
                'alertCount': host.get('alertCount', 0),
                'alertLevel': host.get('alertLevel', 0),
                'status': host.get('status'),
                'is_offline': is_offline,
                'problem': '；'.join(descriptions) if descriptions else '主板离线',
                'severity': 'alert' if host.get('alertLevel', 0) > 0 else 'fault',
            }
            hostProblems.append(item)

        return hostProblems
    
    def getFaults(self,detectors):  # 获得探测器的各种报错
        
        faults = []
        for detector in detectors:

            if detector['faultStatus'] == 3:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': '硬件故障'
                })

            if detector['alarmLevel'] > 0:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': f'警报级别: {detector["alarmLevel"]}'
                })

            if detector['coAlarmLevel'] > 0:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': f'CO警报级别: {detector["coAlarmLevel"]}'
                })

            if detector['smokeAlarmLevel'] > 0:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': f'烟雾级别: {detector["smokeAlarmLevel"]}'
                })

            if detector['tempAlarmLevel'] > 0:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': f'温度级别: {detector["tempAlarmLevel"]}'
                })

            if detector['vocAlarmLevel'] > 0:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': f'VOC级别: {detector["vocAlarmLevel"]}'
                })

            if detector['hydrogenAlarmLevel'] > 0:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': f'氢气级别: {detector["hydrogenAlarmLevel"]}'
                })

            # 添加警报数据 (0x05帧)
            if detector['tempRiseAlarm']:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': '温度上升警报'
                })

            if detector['tempExceedAlarm']:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': '温度超标警报'
                })

            if detector['smokeDetected']:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': '检测到烟雾'
                })

            if detector['smokeExceedAlarm']:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': '烟雾超标警报'
                })

            if detector['coRiseAlarm']:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': 'CO上升警报'
                })

            if detector['coExceedAlarm']:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': 'CO超标警报'
                })

            if detector['h2RiseAlarm']:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': '氢气上升警报'
                })

            if detector['h2ExceedAlarm']:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': '氢气超标警报'
                })

            if detector['vocRiseAlarm']:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': 'VOC上升警报'
                })

            if detector['vocExceedAlarm']:
                faults.append({
                    'name': f'探测器{detector["detectorId"]}',
                    'description': 'VOC超标警报'
                })
                
        
        # faults.append({
        #             'name': f'探测器4',
        #             'description': 'VOC超标警报'
        #         })
                
        return faults

    @staticmethod
    def _fault_dedupe_key(item):
        """把两套故障源压成可比对的 key，避免中间栏同一问题出现两次。"""
        import re
        name = str((item or {}).get("name") or "").strip()
        desc = str((item or {}).get("description") or "").strip()
        blob = f"{name} {desc}"

        det = re.search(r"探测器\s*(\d+)", blob)
        ctrl = re.search(r"(?:分区)?控制器\s*(\d+)", blob)

        kinds = []
        for token in (
            "离线", "硬件故障", "硬件", "手动报警", "主电", "备电",
            "CAN1", "CAN2", "烟雾", "温度", "CO", "VOC", "氢气",
            "超标", "上升", "检测到烟雾", "警报", "故障",
        ):
            if token in blob:
                kinds.append(token)
        kind = "|".join(kinds) if kinds else desc

        if det:
            return f"d:{det.group(1)}:{kind}"
        if ctrl:
            return f"c:{ctrl.group(1)}:{kind}"
        if "手动报警" in blob:
            return "manual"
        if "主电" in blob or "备电" in blob:
            return f"power:{kind}"
        if "CAN1" in blob or "CAN2" in blob:
            return f"can:{kind}"
        return f"x:{name}|{desc}"

    def merge_host_faults(self, detector_faults, active_faults):
        """active_faults（0x10 当前表）优先，探测器现场状态补缺并去重。"""
        merged = []
        seen = set()
        for item in list(active_faults or []) + list(detector_faults or []):
            if not isinstance(item, dict):
                continue
            key = self._fault_dedupe_key(item)
            if key in seen:
                continue
            seen.add(key)
            merged.append(item)
        return merged

    def get_all_hosts(self):
        whole = {}
        # 未连接也返回曾接入主机（离线），列表不清空
        whole['hostStatus'] = self.can_interface.data_storage.get_all_mainboard_status()
        whole['hostProblems'] = self.getHostProblem(whole['hostStatus'])
        return whole

    def get_host_data(self, hid):
        # 取出指定hid主机的所有数据信息
        host_data = self.can_interface.data_storage.get_all_mainboard_status(hid)
        if not host_data:               #做host_data[0]的空检查
            return {}  # 或者返回一个带错误信息的结构
        xhost = host_data[0]            # ★★ 把这一行加回来

          # 现在确保有数据才访问[0]
        selectedHostInfo = {}
        selectedHostInfo['onlineSensors'] = int(xhost['sensorCount'])
        selectedHostInfo['problemCount'] = int(xhost['faultCount']) + int(xhost['alertCount'])
        selectedHostInfo['alertLevel'] = int(xhost['alertLevel'])        
        
        detectors = self.can_interface.data_storage.get_all_detector_status(hid)

        for detector in detectors:
            detector['name'] = f'探测器{detector["detectorId"]}'  
            detector['signal'] = f'{detector["signalStrength"]}'            
            detector['temperature'] = f'{max(detector["temperature"]-40, 0)}℃'  
            detector['co'] = f'{detector["coValue"]*0.1}ppm'     
            detector['smoke'] = f'{(detector["smokeValue"]*0.001):.3f}dbm'  
            detector['voc'] = f'{detector["vocValue"]*10}ppm'     
            detector['hydrogen'] = f'{detector["hydrogenValue"]*10}ppm'         
                                                 
        currentHostFaults = self.merge_host_faults(
            self.getFaults(detectors),
            self.data_storage.get_active_faults_list(hid),
        )

        # PC 侧判定主板离线 → 确保详情故障栏有「主板离线」（active_faults 已同步时通常已有）
        if xhost.get('status') == '离线' or xhost.get('is_offline'):
            offline_item = {"name": "故障", "description": "主板离线"}
            if not any(
                isinstance(f, dict) and "主板离线" in str(f.get("description", ""))
                for f in currentHostFaults
            ):
                currentHostFaults = [offline_item] + list(currentHostFaults)

        # 顶部总数
        selectedHostInfo["problemCount"] = len(currentHostFaults)

        # print(111,currentHostFaults)
        
        host = {}
        host['selectedHostInfo'] = selectedHostInfo
        host['detectors'] = detectors
        #host['subboards'] = self.serial_interface.data_storage.get_all_subboard_status(hid)     #subboards; #
        subboards = self.can_interface.data_storage.get_all_subboard_status(hid)     #subboards; #
        
        for subboard in subboards:
            subboard['id'] = f'分区控制器{subboard["subboardId"]}'  
            subboard['signal'] = f'{subboard["signalStrength"]}'      
            
        host['subboards'] = subboards
        #print(666,host['subboards'])
        host['currentHostFaults'] = currentHostFaults
        host['outputsStatus'] =  xhost['outputs']#[1,0,1,1,1,0,1,1]#
        # Data[7] 是自动/手动，不是输出锁
        host['isAutoMode'] = bool(xhost.get('is_auto_mode', True))
        host['inputsStatus'] = xhost['inputs']#[1,1,1,0,1,1,1,1]#
        
        #print(444,xhost['outputs'])
        
        return host

    def get_mainboard_status(self):
        """获取所有主板状态"""
        return self.can_interface.get_all_mainboard_status()
    def get_subboard_status(self, main_board_id):
        """获取所有子板状态"""
        return self.can_interface.get_all_subboard_status(main_board_id)
    def get_detector_status(self, main_board_id):
        """获取所有探测器状态"""
        return self.can_interface.get_all_detector_status(main_board_id)

    def send_host_control(self, hostid, command, param1=0, param2=0):
        """前端主机控制面板：按 STM32 网页 CAN 协议下发命令。"""
        try:
            hostid = int(hostid)
            result = self.can_interface.send_web_control(
                main_board_id=hostid,
                command=command,
                param1=param1,
                param2=param2,
            )
            if result.get("status") != "OK":
                return {
                    "status": "error",
                    "message": result.get("message", "发送 CAN 控制命令失败"),
                }
            # 自动/手动内存更新 + 历史补写（内部加锁；与 MCU 0x10 重复时由 History_data 短时去重）
            cmd = str(command).lower()
            if cmd in ("auto", "manual", "fire_on", "fire_off"):
                self.data_storage.apply_web_control_history(hostid, cmd, param1)

            return {"status": "success"}
        except Exception as e:
            logging.error(f"主机控制失败: {e}")
            return {"status": "error", "message": str(e)}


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
        # CAN 不需要前端选端口，忽略参数即可
        return self.connect_can()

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
    
    
    