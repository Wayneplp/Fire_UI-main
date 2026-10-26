#coding:utf-8

import threading
import serial
import serial.tools
import serial.tools.list_ports
import re
import time
import webview
import os
import sys
import numpy
from collections import deque
import json
import atexit
from config_loader import (
    load_config_from_file, apply_output_map, get_config_path, save_config_to_file,
    export_output_map_to_commands, merge_config_commands, config_has_cmd1,
    build_mainboard_display_rows, build_subboard_display_rows
)

global ser, serRx, trigger_matrix, trigger_map, output_map

ser = None
serRx = ''

# 初始化 trigger_map
trigger_map = {}

# 初始化output_map
output_map = {}

reserved_data=[]

def init_trigger_map():
    """初始化trigger_map数据结构"""
    global trigger_map
    trigger_map = {}
    
    # 处理0-31的键值对
    for i in range(32):
        trigger_map[i] = []  # 空列表，最大长度为10
    
    # 处理32-499的键值对
    for i in range(32, 500):
        trigger_map[i] = {
            2: [],  # 空列表，最大长度为10
            3: []   # 空列表，最大长度为10
        }
    
    # 添加阈值列表，所有值初始化为99
    trigger_map['threshold'] = [99] * 500  # 所有位置都设为99，包括第0位

def init_output_map():
    """初始化输出映射结构"""
    global output_map
    output_map = {}
    
    # 初始化主板输出 (1-8)
    for i in range(1, 9):
        output_map[i] = {
            'web_triggers': [],
            'level2_triggers': [],
            'level3_triggers': [],
            'threshold': 99
        }
    
    # 初始化子板输出 (11-90)
    for i in range(11, 91):
        output_map[i] = {
            'web_triggers': [],
            'level2_triggers': [],
            'level3_triggers': [],
            'threshold': 99
        }

init_trigger_map()
init_output_map()

class api():
    def __init__(self):
        # 初始化变量
        self.last_matrix = numpy.zeros((21, 500), dtype=numpy.uint8)
        self.last_matrix[20, :] = 99
        self.send_queue = deque()
        self.send_lock = threading.Lock()
        self.send_thread = None
        self.send_thread_running = False
        self.receive_thread = None  # 添加接收线程
        self.receive_thread_running = False  # 添加接收线程状态标志
        # IP配置相关
        self.ip_config_timer = None
        self.ip_config_queue = []  # 存储待发送的IP配置

        self.start_send_thread()
    
    def start_send_thread(self):
        """启动发送线程"""
        if not self.send_thread_running:
            self.send_thread_running = True
            self.send_thread = threading.Thread(target=self.send_worker, daemon=True)
            self.send_thread.start()
    
    def stop_send_thread(self):
        """停止发送线程"""
        self.send_thread_running = False
        if self.send_thread:
            self.send_thread.join()
    
    def send_worker(self):
        """发送线程工作函数"""
        while self.send_thread_running:
            try:
                if len(self.send_queue) > 0:
                    with self.send_lock:
                        data_list = self.send_queue.popleft()
                    self._send_data(data_list)
                time.sleep(0.01)  # 10ms延时
            except Exception as e:
                print(f"发送线程错误: {e}")
    
    def _send_data(self, data_list):
        """实际的发送函数"""
        global ser
        try:
            if ser and ser.is_open:
                data_bytes = bytes(data_list)
                print(f"\n发送数据:")
                print(f"原始列表: {data_list}")
                print(f"十六进制: {' '.join([f'0x{b:02x}' for b in data_list])}")
                ser.write(data_bytes)
                return {'status': 'Success', 'sent_bytes': len(data_bytes)}
            else:
                print("\n串口未连接")
                return {'status': 'Error', 'message': 'Serial port not connected'}
        except Exception as e:
            print(f"\n发送失败: {e}")
            return {'status': 'Error', 'message': str(e)}
    
    def send_data(self, data_list):
        """发送数据，并等待串口真正写完后再把结果返回给界面"""
        try:
            with self.send_lock:
                reserved_data.append(data_list)
            return self._send_data(data_list)
        except Exception as e:
            print(f"\n发送失败: {e}")
            return {'status': 'Error', 'message': str(e)}
    
    def disconnect_serial_port(self):
        """断开串口连接"""
        global ser
        try:
            # 停止所有线程
            self.stop_send_thread()
            self.stop_receive_thread()  # 停止接收线程
            # 清空发送队列
            with self.send_lock:
                self.send_queue.clear()
            # 关闭串口
            if ser and ser.is_open:
                ser.close()
                print("串口已断开")
                return {'status': 'Disconnected'}
            else:
                print("没有打开的串口")
                return {'status': 'No open port'}
        except Exception as e:
            print(f"断开连接失败: {e}")
            return {'status': 'Error', 'message': str(e)}
    
    def init(self):
        global ser
        
    def log_action(self, message):
        """在终端打印用户操作信息"""
        print(f"\n[用户操作] {message}")
        return {'status': 'Success'}
    
    def search_serial_ports(self):
        """搜索可用串口"""
        ports = serial.tools.list_ports.comports()
        available_ports = {}
        for port in ports:
            available_ports[port.device] = port.description  # 获取设备名（如 COM1, COM2）
        return available_ports

    def connect_serial_port(self, port):
        """连接指定的串口"""
        global ser, serRx
        try:
            print("准备连接")
            # 如果已经连接，先关闭并停止线程
            if ser and ser.is_open:
                self.stop_send_thread()
                self.stop_receive_thread()  # 停止接收线程
                ser.close()
                
            # 使用正则匹配和格式化端口名
            match = re.search(r'COM(\d+)', port)
            if match:
                com_number = match.group(1)
                port = f"COM{com_number}"
                print(f"尝试连接 {port}...")

                # 初始化串口
                ser = serial.Serial(
                    port=port,
                    baudrate=921600,
                    bytesize=serial.EIGHTBITS,
                    parity=serial.PARITY_NONE,
                    stopbits=serial.STOPBITS_ONE,
                    timeout=1,
                    write_timeout=1,
                    xonxoff=False,
                    rtscts=False,
                    dsrdtr=False
                )
                
                # 确保串口是打开的
                if not ser.is_open:
                    ser.open()
                    
                serRx = ''
                print(f"连接成功: {port}")
                
                # 重新启动线程
                self.start_send_thread()
                self.start_receive_thread()  # 启动接收线程

                # 连接成功后立即从 config.json 恢复配置
                config_result = self.load_saved_config()

                return {
                    'status': 'Connected',
                    'port': port,
                    'saved_config': config_result
                }
            else:
                print("端口格式错误")
                return {'status': 'Invalid port format'}

        except serial.SerialException as e:
            print(f"连接失败: {e}")
            if "Access is denied" in str(e):
                return {'status': 'Failed', 'error': '串口访问被拒绝，请检查是否被占用'}
            elif "Port is already open" in str(e):
                return {'status': 'Failed', 'error': '串口已经被打开'}
            else:
                return {'status': 'Failed', 'error': str(e)}
        except Exception as e:
            print(f"未知错误: {e}")
            return {'status': 'Failed', 'error': str(e)}

    def send_frame(self, frame_type, mainboard_id, subboard_id, data_values):
        """发送带帧头的完整数帧
        frame_type: 帧类型
        mainboard_id: 主板ID
        subboard_id: 子板ID
        data_values: 8字节数据列表
        """
        try:
            # 构建完整的数据帧
            frame = [0xAA]  # 帧头
            frame.append(frame_type)  # 帧类型
            frame.append(mainboard_id)  # 主板ID
            frame.append(0xF5)  # 保留字节
            frame.append(subboard_id)  # 子板ID
            frame.append(8)  # 保留字节
            frame.extend(data_values)  # 8字节数据

            # 发送数据帧
            return self.send_data(frame)
        except Exception as e:
            print(f"构建数据帧失败: {e}")
            return {'status': 'Error', 'message': str(e)}

    def get_mainboard_data(self, mainboard_id):
        """获取数据"""
        global output_map
        try:
            outputs = []
            # 处理主板8个输出
            for i in range(1, 9):
                od = output_map[i]
                outputs.append({
                    'outputNo': i,
                    'web_triggers': list(od.get('web_triggers', [])),
                    'level2_triggers': list(od.get('level2_triggers', [])),
                    'level3_triggers': list(od.get('level3_triggers', [])),
                    'threshold': int(od.get('threshold', 99)),
                })
            return {'outputs': outputs}
        except Exception as e:
            print(f"获取主板数据失败: {e}")
            return None

    def get_subboard_data(self, subboard_id):
        """获取子板数据"""
        global output_map
        try:
            outputs = []
            # 修改基础输出编号计算，从子板1开始
            base_output = 11 + (int(subboard_id) - 1) * 2  # 子板1对应输出11,12; 子板2对应输出13,14...
            print(f"获取子板{subboard_id}数据, 基础输出编号: {base_output}")  # 调试信息
            
            # 处理子板2个输出
            for i in range(base_output, base_output + 2):
                if i in output_map:  # 确保输出编号存在
                    outputs.append({
                        'outputNo': i,
                        **output_map[i]  # 展开存储的配置
                    })
                else:
                    print(f"警告: 输出{i}不存在于output_map中")
            
            return {'outputs': outputs}
        except Exception as e:
            print(f"获取子板数据失败: {e}")
            return None

    def update_output_config(self, output_id, config):
        """更新输出配置"""
        global output_map
        try:
            output_id = int(output_id)
            if output_id in output_map:
                output_map[output_id].update({
                    'web_triggers': list(config.get('web_triggers', output_map[output_id]['web_triggers'])),
                    'level2_triggers': list(config.get('level2_triggers', output_map[output_id]['level2_triggers'])),
                    'level3_triggers': list(config.get('level3_triggers', output_map[output_id]['level3_triggers'])),
                    'threshold': int(config.get('threshold', output_map[output_id]['threshold'])),
                })
                print(f"更新输出{output_id}配置: level2={output_map[output_id]['level2_triggers']}")
                self.push_mainboard_ui()
                return {'status': 'success'}
            return {'status': 'error', 'message': 'Invalid output ID'}
        except Exception as e:
            print(f"更新输出配置失败: {e}")
            return {'status': 'error', 'message': str(e)}

    def convert_to_trigger_map(self):
        """将output_map转换为trigger_map（用于发送数据时）"""
        global output_map, trigger_map
        
        # 清空trigger_map中的触发关系（保留结构）
        for i in range(32):
            trigger_map[i] = []
        for i in range(32, 500):
            trigger_map[i] = {2: [], 3: []}
        
        # 遍历所有输出的配置
        for output_id, config in output_map.items():
            # 处理网页触发
            for trigger_id in config['web_triggers']:
                if 0 <= trigger_id < 32:
                    if output_id not in trigger_map[trigger_id]:
                        trigger_map[trigger_id].append(output_id)
            
            # 处理二级触发
            for trigger_id in config['level2_triggers']:
                if 32 <= trigger_id < 500:
                    if output_id not in trigger_map[trigger_id][2]:
                        trigger_map[trigger_id][2].append(output_id)
            
            # 处理三级触发
            for trigger_id in config['level3_triggers']:
                if 32 <= trigger_id < 500:
                    if output_id not in trigger_map[trigger_id][3]:
                        trigger_map[trigger_id][3].append(output_id)
            
            # 更新阈值
            trigger_map['threshold'][output_id] = config['threshold']

    def send_trigger_config(self):
        """更新trigger_map并只发送变化的数据"""
        try:
            # 将output_map转换为trigger_map
            self.convert_to_trigger_map()
            
            # 转换为新矩阵
            new_matrix = convert_trigger_map_to_matrix()
            
            # 找出不同的元素位置
            diff_positions = numpy.where(new_matrix != self.last_matrix)
            rows = diff_positions[0]
            cols = diff_positions[1]
            
            # 如果没有需要更新的数据
            if len(rows) == 0:
                print("\033[32m没有需要更新的数据点\033[0m")  # 绿色
                return {'status': 'success', 'message': '没有需要更新的数据点'}
            
            # 如果有需要更新的数据
            print(f"\033[33m发现{len(rows)}个需要更新的数据点:\033[0m")  # 黄色
            
            # 发送变化的数据
            for row, col in zip(rows, cols):
                # 建命令字符：CMD1 行 列 值\r\n
                cmd_str = f"CMD1 {row} {col} {new_matrix[row][col]}"
                cmd_bytes = cmd_str.encode() + b'\x0D\x0A'  # 添加CR LF
                print(f"\033[33m发送命令: {cmd_str}\033[0m")  # 黄色
                
                # 发送字节
                result = self.send_data(cmd_bytes)
                
                if result['status'] != 'Success':
                    return {'status': 'error', 'message': f'发送数据失败: {result.get("message", "未知错误")}'}
                
                time.sleep(0.01)  # 10ms延时
            
            # 更新last_matrix
            self.last_matrix = new_matrix.copy()
            self.save_current_config()
            
            return {'status': 'success', 'message': f'已更新{len(rows)}个数据点'}
        except Exception as e:
            print(f"\033[31m更新触发映射失败: {e}\033[0m")  # 红色
            return {'status': 'error', 'message': str(e)}

    def get_trigger_map_element(self, trigger_id):
        """获取指定触发ID对应的输出"""
        global trigger_map
        try:
            # 将output_map转换为trigger_map
            self.convert_to_trigger_map()
            
            # 检查引范围
            if 0 <= trigger_id < 32:
                return {'status': 'success', 'value': trigger_map[trigger_id]}
            elif 32 <= trigger_id < 500:
                return {
                    'status': 'success', 
                    'value': {
                        'level2': trigger_map[trigger_id][2],
                        'level3': trigger_map[trigger_id][3]
                    }
                }
            
            return {'status': 'error', 'message': '触发ID超出范围'}
        except Exception as e:
            print(f"获取触发输出失败: {e}")
            return {'status': 'error', 'message': str(e)}

    def clear_all_config(self):
        """清空所有配置恢复初始状态"""
        try:
            print("\n" + "="*50)
            print("\033[33m清空配置被调用\033[0m")
            print("当前串口状态:", "已连接" if ser and ser.is_open else "未连接")
            print("当前线程ID:", threading.get_ident())
            print("="*50 + "\n")
            
            # 新初始化trigger_map和output_map
            init_trigger_map()
            init_output_map()
            
            # 重置last_matrix
            self.last_matrix = numpy.zeros((21, 500), dtype=numpy.uint8)
            self.last_matrix[20, :] = 99  # 将最后一行全部设为99，包括(20,0)位置
            
            print("\033[32m清空操作完成\033[0m")
            return {'status': 'success', 'message': '已清空所有配置'}
        except Exception as e:
            print(f"\033[31m清空配置失败: {e}\033[0m")
            return {'status': 'error', 'message': str(e)}

    def write_to_flash(self):
        """发送写入flash命令"""
        try:
            print("\n" + "="*50)
            print("\033[33m写入Flash命令被调用\033[0m")
            print("当前串口状态:", "已连接" if ser and ser.is_open else "未连接")
            
            if not ser or not ser.is_open:
                print("\033[31m错误: 串口未连接\033[0m")
                return {'status': 'error', 'message': '串口未连接'}
            
            # 发送写入命令：CMD0 0 0 0\r\n
            # 将命令转换为整数列表
            cmd_str = "CMD0 0 0 0"
            data_list = [ord(c) for c in cmd_str] + [0x0D, 0x0A]  # 将字符串转换为ASCII码表，并添加回车换行
            
            print(f"\033[33m准备发送数据:")
            print(f"命令字符串: {cmd_str}")
            print(f"数据列表: {[hex(b) for b in data_list]}")
            
            # 用send_data发送整数列表
            result = self.send_data(data_list)
            
            if result['status'] == 'Success':
                print(f"\033[32m成功发送{result['sent_bytes']}字节\033[0m")
                self.save_current_config()
                return {'status': 'success', 'message': f'已发送写入Flash命令 ({result["sent_bytes"]}字节)'}
            else:
                print(f"\033[31m发送失败: {result.get('message', '未知错误')}\033[0m")
                return {'status': 'error', 'message': result.get('message', '发送失败')}
            
        except Exception as e:
            print(f"\033[31m写入Flash失败: {e}\033[0m")
            return {'status': 'error', 'message': str(e)}

    def start_receive_thread(self):
        """启动接收线程"""
        if not self.receive_thread_running:
            self.receive_thread_running = True
            self.receive_thread = threading.Thread(target=self.receive_worker, daemon=True)
            self.receive_thread.start()
    
    def stop_receive_thread(self):
        """停止接收线程"""
        self.receive_thread_running = False
        if self.receive_thread:
            self.receive_thread.join()
    
    def receive_worker(self):
        """接收线程工作函数 - 解析接收到的数据"""
        global ser, serRx
        while self.receive_thread_running:
            try:
                if ser and ser.is_open and ser.in_waiting:
                    data = ser.read(ser.in_waiting)
                    if data:
                        serRx += data.decode('ascii', errors='ignore')
                        while '\n' in serRx:
                            line, serRx = serRx.split('\n', 1)
                            line = line.strip('\r')
                            if line:  # 如果行不为空
                                print(f"\033[36m[收到] {line}\033[0m")  # 青色显示接收到的数据
                                
                                # 使用正则表达式匹配不同格式的数据
                                import re
                                
                                # 匹配 ID=数字 格式
                                id_match = re.match(r'ID=(\d+)', line)
                                if id_match:
                                    id_value = int(id_match.group(1))
                                    print(f"\033[32m[解析] ID: {id_value}\033[0m")  # 绿色显示解析结果
                                    try:
                                        # 更新前端显示 - 根据上下文判断更新哪个ID
                                        webview.windows[0].evaluate_js(f'''
                                            if (window.vueApp) {{
                                                if (window.vueApp.subboardDialogVisible) {{
                                                    // 如果子板对话框是打开的，更新子板ID
                                                    window.vueApp.tempSubboardId = {id_value};
                                                }} else {{
                                                    // 否则更新主板ID了
                                                    window.vueApp.tempMainboardId = {id_value};
                                                }}
                                            }}
                                        ''')
                                    except Exception as e:
                                        print(f"\033[31m[错误] 更新前端失败: {e}\033[0m")
                
                time.sleep(0.01)  # 10ms延时
            except Exception as e:
                print(f"\033[31m串口错误: {e}\033[0m")
                time.sleep(1)  # 发生错误时延时1秒

    def query_mainboard_id(self):
        """查询主板ID"""
        try:
            # 发送查询命令：ID 0 0\r\n
            cmd_str = "ID 0 0"
            data_list = [ord(c) for c in cmd_str] + [0x0D, 0x0A]
            
            print(f"\033[33m发送查询主板ID命令: {cmd_str}\033[0m")
            result = self.send_data(data_list)
            
            if result['status'] == 'Success':
                return {'status': 'success', 'message': '已发送查询命令'}
            else:
                return {'status': 'error', 'message': result.get('message', '发送失败')}
            
        except Exception as e:
            print(f"\033[31m查询主板ID失败: {e}\033[0m")
            return {'status': 'error', 'message': str(e)}

    def generate_firmware(self):
        """生成固件，删除已有的config.json并创建新的"""
        global reserved_data
        config_path = "config.json"
        try:
            # 删除已有的config.json
            if os.path.exists(config_path):
                os.remove(config_path)
                print(f"已删除旧的配置文件: {config_path}")

            # 将reserved_data中的字节数据转换为可序列化的格式
            serializable_data = []
            for item in reserved_data:
                if isinstance(item, bytes):
                    serializable_data.append(list(item))  # 转换为列表
                else:
                    serializable_data.append(item)  # 保持原样

            # 创建新的config.json并写入serializable_data
            with open(config_path, 'w') as config_file:
                config_file.write(json.dumps(serializable_data))  # 将serializable_data写入文件
            print(f"创建新的配置文件: {config_path}，内容: {serializable_data}")

            return {'status': 'Success', 'message': '固件生成成功'}
        except Exception as e:
            print(f"生成固件失败: {e}")
            return {'status': 'Error', 'message': str(e)}

    def send_config(self):
        """发送config.json中的内容到串口"""
        global ser
        config_path = "config.json"
        try:
            # 读取config.json文件
            with open(config_path, 'r') as config_file:
                config_data = json.load(config_file)

            # 将数据转换为十六进制并发送
            for item in config_data:
                if isinstance(item, list):
                    # 将列表中的每个字节转换为十六进制
                    hex_data = [int(b) for b in item]  # 确保是整数
                    result = self.send_data(hex_data)
                    if result['status'] != 'Success':
                        return {'status': 'Error', 'message': '发送失败'}
                    time.sleep(2)  # 每发送完一个列表停0.01秒

            return {'status': 'Success', 'message': '配置已发送'}
        except Exception as e:
            print(f"发送配置失败: {e}")
            return {'status': 'Error', 'message': str(e)}
        

    # ↓↓↓↓↓↓ 在这里添加新方法 ↓↓↓↓↓↓
    def push_mainboard_ui(self):
        """将主板配置直接注入前端界面（绕过 pywebview API 序列化问题）"""
        global output_map
        try:
            rows = build_mainboard_display_rows(output_map)
            rows_json = json.dumps(rows, ensure_ascii=False)
            js = (
                "if (typeof window.__vueSetMainboardRows === 'function') {"
                f"window.__vueSetMainboardRows({rows_json});"
                "} else {"
                f"window.__pendingMainboardRows = {rows_json};"
                "console.warn('Vue未就绪，配置已暂存');"
                "}"
            )
            if webview.windows:
                webview.windows[0].evaluate_js(js)
                filled = sum(1 for r in rows if r.get('level2_triggers'))
                print(f"\033[36m[界面] 已注入主板配置，{filled} 路有报警来源\033[0m")
        except Exception as e:
            print(f"\033[31m[界面] 注入主板配置失败: {e}\033[0m")

    def get_mainboard_display_rows(self):
        """获取主板显示行（含报警来源描述，供前端直接渲染）"""
        global output_map
        try:
            rows = build_mainboard_display_rows(output_map)
            return {'status': 'success', 'rows': rows}
        except Exception as e:
            print(f"获取主板显示数据失败: {e}")
            return {'status': 'error', 'message': str(e), 'rows': []}

    def get_subboard_display_rows(self, subboard_id):
        """获取子板显示行（含报警来源描述，供前端直接渲染）"""
        global output_map
        try:
            rows = build_subboard_display_rows(output_map, int(subboard_id))
            return {'status': 'success', 'rows': rows}
        except Exception as e:
            print(f"获取子板显示数据失败: {e}")
            return {'status': 'error', 'message': str(e), 'rows': []}

    def load_saved_config(self):
        """连接串口后从 config.json 恢复上次保存的配置"""
        global output_map
        try:
            config_path = get_config_path()
            print(f"尝试加载配置文件: {config_path}")
            result = load_config_from_file(config_path)
            if result['status'] != 'success':
                return result

            with open(config_path, 'r', encoding='utf-8') as f:
                raw_config = json.load(f)
            has_cmd1 = config_has_cmd1(raw_config)

            loaded = result.get('output_map')
            if loaded:
                apply_output_map(output_map, loaded)
                if has_cmd1 and result.get('matrix') is not None:
                    self.last_matrix = result['matrix'].copy()
                else:
                    self.last_matrix = numpy.zeros((21, 500), dtype=numpy.uint8)
                    self.last_matrix[20, :] = 99
                    print("\033[33mconfig.json 无 CMD1 映射，已重置 last_matrix\033[0m")
                print(f"\033[32m已从 config.json 恢复配置\033[0m")

            serializable = {}
            for k, v in output_map.items():
                serializable[str(k)] = {
                    'web_triggers': list(v['web_triggers']),
                    'level2_triggers': list(v['level2_triggers']),
                    'level3_triggers': list(v['level3_triggers']),
                    'threshold': int(v['threshold'])
                }
            self.push_mainboard_ui()
            return {
                'status': 'success',
                'output_map': serializable,
                'config_path': config_path,
                'message': result.get('message', '配置加载成功')
            }
        except Exception as e:
            print(f"\033[31m加载保存配置失败: {e}\033[0m")
            return {'status': 'error', 'message': str(e)}

    def save_current_config(self):
        """将当前 output_map 导出保存到 config.json"""
        global output_map, reserved_data
        try:
            commands = export_output_map_to_commands(output_map)
            if commands:
                all_commands = merge_config_commands(commands, reserved_data)
            elif reserved_data:
                all_commands = []
                for item in reserved_data:
                    all_commands.append(list(item) if isinstance(item, bytes) else item)
            else:
                return {'status': 'success', 'message': '无配置，跳过保存'}

            config_path = get_config_path()
            if save_config_to_file(all_commands, config_path):
                return {'status': 'success', 'message': f'配置已保存到 {config_path}'}
            return {'status': 'error', 'message': '保存失败'}
        except Exception as e:
            return {'status': 'error', 'message': str(e)}

    def set_ip_config(self, ip_config):
        """设置IP配置，发送第一个命令，3秒后发送第二个命令"""
        try:
            # print(f"\033[33m设置IP配置: {ip_config}\033[0m")
            
            # 清除之前的定时器
            if self.ip_config_timer:
                self.ip_config_timer.cancel()
            
            # 发送第一个命令
            first_data = list(ip_config.encode()) + [0x0D, 0x0A]
            print(f"发送第一个命令: {ip_config}")
            result = self.send_data(first_data)
            
            if result['status'] != 'Success':
                return {'status': 'error', 'message': '发送第一个命令失败'}
            
            # 3秒后发送第二个命令
            self.ip_config_timer = threading.Timer(3.0, self._send_ip_confirm)
            self.ip_config_timer.start()
            
            return {'status': 'success', 'message': 'IP配置已发送，3秒后将发送确认命令'}
            
        except Exception as e:
            print(f"\033[31m设置IP配置失败: {e}\033[0m")
            return {'status': 'error', 'message': str(e)}

    def _send_ip_confirm(self):
        """发送IP确认命令"""
        try:
            print("3秒后，发送确认命令: SetConfirm=1")
            confirm_data = list("SetConfirm=1".encode()) + [0x0D, 0x0A]
            result = self.send_data(confirm_data)
            
            if result['status'] == 'Success':
                print("确认命令发送成功")
            else:
                print(f"确认命令发送失败: {result.get('message', '未知错误')}")
                
        except Exception as e:
            print(f"发送确认命令失败: {e}")
        finally:
            self.ip_config_timer = None
    # ↑↑↑↑↑↑ 在这里添加新方法 ↑↑↑↑↑↑


def resource_path(relative_path):
    if getattr(sys, 'frozen', False):
        base_path = sys._MEIPASS
    else:
        base_path = os.path.abspath(".")
    return os.path.join(base_path, relative_path)

def convert_trigger_map_to_matrix():
    """将trigger_map转换为21*500的矩阵"""
    global trigger_map
    matrix = numpy.zeros((21, 500), dtype=numpy.uint8)
    
    try:
        # 处理0-31的网页触发 - 隐藏，不再处理
        # 原网页触发代码已注释掉
        # for trigger_id in range(32):
        #     outputs = trigger_map[trigger_id]
        #     for i, output_id in enumerate(outputs):
        #         if i < 10:
        #             matrix[i][trigger_id] = output_id
        
        # 处理32-499的二级触发（三级触发已隐藏）
        for trigger_id in range(32, 500):
            # 二级触发（存储在0-9行）
            level2_outputs = trigger_map[trigger_id][2]
            for i, output_id in enumerate(level2_outputs):
                if i < 10:  # 只使用前10行
                    matrix[i][trigger_id] = output_id
            
            # 三级触发已隐藏，不再处理
            # level3_outputs = trigger_map[trigger_id][3]
            # for i, output_id in enumerate(level3_outputs):
            #     if i < 10:
            #         matrix[10+i][trigger_id] = output_id
            # 对于100-299范围内的trigger_id，将output_id加1
                    if 100 <= trigger_id <= 299:
                        matrix[i][trigger_id+1] = output_id
                    else:
                        matrix[i][trigger_id] = output_id
        
        # 处理阈值（从第20行第1列开始）
        for i in range(0, min(len(trigger_map['threshold']), 500)):
            matrix[20][i] = trigger_map['threshold'][i]
        
        return matrix
    except Exception as e:
        print(f"转换trigger_map时发生错误: {e}")
        return numpy.zeros((21, 500), dtype=numpy.uint8)

if __name__ == "__main__":
    try:
        # 检测并创建 config.json（Python 模式固定使用 base/config.json）
        config_path = get_config_path()
        if not os.path.exists(config_path):
            with open(config_path, 'w') as config_file:
                config_file.write('[]')
            print(f"创建配置文件: {config_path}")
        else:
            print(f"使用配置文件: {config_path}")

        # 创建API实例
        api_instance = api()
        api_instance.init()
        atexit.register(api_instance.save_current_config)
        
        # 获取index.html的路径
        index_path = resource_path(os.path.join("www", "index.html"))
        
        # 创建窗口并启动webview
        window = webview.create_window(
            title='百安消防主站控制系统',
            url=index_path,
            js_api=api_instance,
            width=1200,
            height=800,
            resizable=True
        )
        
        webview.start(debug=False)
    except Exception as e:
        print(f"启动错误: {e}")
