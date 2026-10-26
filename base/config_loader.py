# coding:utf-8
"""
从 config.json 恢复上次保存的触发映射配置。

config.json 中保存的是串口命令字节列表（与 reserved_data / generate_firmware 格式一致），
其中 CMD1 命令记录了矩阵映射关系，本模块负责将其解析并还原为 output_map。
"""

import json
import os
import re
import sys

import numpy as np

CMD1_PATTERN = re.compile(r'CMD1\s+(\d+)\s+(\d+)\s+(\d+)')


def get_config_path():
    """
    获取 config.json 路径。
    Python 模式：base/config.json（与 config_loader.py 同目录）
    exe 模式：与 .exe 同目录的 config.json（可读写、关机后保留）
    """
    if not getattr(sys, 'frozen', False):
        return os.path.join(os.path.dirname(os.path.abspath(__file__)), 'config.json')
    return os.path.join(os.path.dirname(sys.executable), 'config.json')


def save_config_to_file(config_data, config_path=None):
    """将配置数据保存到 config.json"""
    if config_path is None:
        config_path = get_config_path()
    try:
        with open(config_path, 'w', encoding='utf-8') as f:
            json.dump(config_data, f)
        print(f"配置已保存: {config_path}")
        return True
    except Exception as e:
        print(f"保存配置失败: {e}")
        return False


def _init_output_map():
    """创建空的 output_map 结构"""
    output_map = {}
    for i in range(1, 9):
        output_map[i] = {
            'web_triggers': [],
            'level2_triggers': [],
            'level3_triggers': [],
            'threshold': 99
        }
    for i in range(11, 91):
        output_map[i] = {
            'web_triggers': [],
            'level2_triggers': [],
            'level3_triggers': [],
            'threshold': 99
        }
    return output_map


def _resolve_trigger_id(col):
    """
    将矩阵列号还原为触发 ID。
    探测器范围 (100-299) 在矩阵中存储于 col = trigger_id + 1。
    """
    if 101 <= col <= 300:
        return col - 1
    return col


def parse_commands_to_matrix(config_data):
    """将 config.json 中的命令列表解析为 21x500 矩阵"""
    matrix = np.zeros((21, 500), dtype=np.uint8)
    matrix[20, :] = 99

    if not isinstance(config_data, list):
        return matrix

    for item in config_data:
        if not isinstance(item, list):
            continue
        try:
            text = bytes(item).decode('ascii', errors='ignore').strip()
        except (ValueError, TypeError):
            continue

        match = CMD1_PATTERN.match(text)
        if not match:
            continue

        row = int(match.group(1))
        col = int(match.group(2))
        value = int(match.group(3))
        if 0 <= row < 21 and 0 <= col < 500:
            matrix[row][col] = value

    return matrix


def commands_to_output_map(config_data):
    """直接从 CMD1 命令列表构建 output_map"""
    output_map = _init_output_map()

    if not isinstance(config_data, list):
        return output_map

    for item in config_data:
        if not isinstance(item, list):
            continue
        try:
            text = bytes(item).decode('ascii', errors='ignore').strip()
        except (ValueError, TypeError):
            continue

        match = CMD1_PATTERN.match(text)
        if not match:
            continue

        row = int(match.group(1))
        col = int(match.group(2))
        value = int(match.group(3))

        if row == 20:
            if col in output_map:
                output_map[col]['threshold'] = value
            continue

        output_id = value
        if output_id not in output_map:
            continue

        trigger_id = _resolve_trigger_id(col)
        if not (0 <= trigger_id <= 499):
            continue

        if 0 <= row <= 9:
            triggers = output_map[output_id]['level2_triggers']
            if trigger_id not in triggers:
                triggers.append(trigger_id)
        elif 10 <= row <= 19:
            triggers = output_map[output_id]['level3_triggers']
            if trigger_id not in triggers:
                triggers.append(trigger_id)

    return output_map


def _trigger_id_to_col(trigger_id):
    """触发 ID 转为矩阵列号"""
    if 100 <= trigger_id <= 299:
        return trigger_id + 1
    return trigger_id


def export_output_map_to_commands(output_map):
    """将 output_map 导出为 CMD1 命令列表"""
    commands = []
    for output_id in sorted(k for k in output_map.keys() if isinstance(k, int)):
        cfg = output_map[output_id]
        for trigger_id in cfg.get('level2_triggers', []):
            col = _trigger_id_to_col(trigger_id)
            cmd = f"CMD1 0 {col} {output_id}"
            commands.append([ord(c) for c in cmd] + [0x0D, 0x0A])
        for i, trigger_id in enumerate(cfg.get('level3_triggers', [])):
            if i >= 10:
                break
            col = _trigger_id_to_col(trigger_id)
            cmd = f"CMD1 {10 + i} {col} {output_id}"
            commands.append([ord(c) for c in cmd] + [0x0D, 0x0A])
        threshold = cfg.get('threshold', 99)
        if threshold != 99:
            cmd = f"CMD1 20 {output_id} {threshold}"
            commands.append([ord(c) for c in cmd] + [0x0D, 0x0A])
    return commands


def merge_config_commands(output_map_commands, reserved_data):
    """合并 output_map 导出的 CMD1 与 reserved_data 中的其他命令"""
    result = list(output_map_commands)
    seen = set()
    for item in output_map_commands:
        try:
            seen.add(bytes(item).decode('ascii', errors='ignore').strip())
        except (ValueError, TypeError):
            pass
    for item in reserved_data:
        data = list(item) if isinstance(item, (list, bytes)) else item
        if isinstance(item, bytes):
            data = list(item)
        try:
            text = bytes(data).decode('ascii', errors='ignore').strip()
        except (ValueError, TypeError):
            continue
        if text.startswith('CMD1') or not text or text in seen:
            continue
        seen.add(text)
        result.append(data)
    return result


def config_has_cmd1(config_data):
    """检查配置中是否包含 CMD1 映射命令"""
    if not isinstance(config_data, list):
        return False
    for item in config_data:
        if not isinstance(item, list):
            continue
        try:
            text = bytes(item).decode('ascii', errors='ignore').strip()
        except (ValueError, TypeError):
            continue
        if CMD1_PATTERN.match(text):
            return True
    return False


def apply_output_map(target_output_map, loaded_output_map):
    """将加载的配置合并到全局 output_map（不删除已有键）"""
    if not loaded_output_map:
        return

    for output_id, config in loaded_output_map.items():
        if output_id not in target_output_map:
            continue
        target_output_map[output_id] = {
            'web_triggers': list(config.get('web_triggers', [])),
            'level2_triggers': list(config.get('level2_triggers', [])),
            'level3_triggers': list(config.get('level3_triggers', [])),
            'threshold': config.get('threshold', 99)
        }


def load_config_from_file(config_path=None):
    """
    从 config.json 加载配置。

    返回:
        {
            'status': 'success' | 'error',
            'output_map': dict | None,
            'matrix': ndarray | None,
            'message': str
        }
    """
    if config_path is None:
        config_path = get_config_path()

    try:
        if not os.path.exists(config_path):
            return {'status': 'error', 'message': f'配置文件不存在: {config_path}'}

        with open(config_path, 'r', encoding='utf-8') as f:
            config_data = json.load(f)

        if not config_data:
            return {
                'status': 'success',
                'output_map': None,
                'matrix': None,
                'message': '配置文件为空，无需恢复'
            }

        matrix = parse_commands_to_matrix(config_data)
        output_map = commands_to_output_map(config_data)

        return {
            'status': 'success',
            'output_map': output_map,
            'matrix': matrix,
            'message': '配置加载成功'
        }
    except Exception as e:
        return {'status': 'error', 'message': str(e)}


def format_trigger_description_frontend(triggers, trigger_type='level2'):
    """生成与前端一致的报警来源描述文字"""
    if not triggers:
        return '无'
    parts = []
    for trigger_id in triggers:
        if trigger_type == 'web':
            parts.append(f'网页触发{trigger_id}号')
        elif 32 <= trigger_id <= 39:
            parts.append(f'主板入{trigger_id - 31}号')
        elif 100 <= trigger_id <= 299:
            parts.append(f'探测器{trigger_id - 99}号')
        elif trigger_id >= 300:
            subboard_id = (trigger_id - 300) // 3 + 1
            input_no = (trigger_id - 300) % 3 + 1
            parts.append(f'子板{subboard_id - 1}输入{input_no}号')
        else:
            parts.append(f'触发{trigger_id}号')
    return ', '.join(parts)


def _build_display_row(output_no, output_data):
    """构建单行显示数据（供前端表格直接使用）"""
    web_triggers = list(output_data.get('web_triggers', []))
    level2_triggers = list(output_data.get('level2_triggers', []))
    level3_triggers = list(output_data.get('level3_triggers', []))
    threshold = int(output_data.get('threshold', 99))
    return {
        'outputNo': int(output_no),
        'web_triggers': web_triggers,
        'level2_triggers': level2_triggers,
        'level3_triggers': level3_triggers,
        'threshold': threshold,
        'webTriggerDescription': format_trigger_description_frontend(web_triggers, 'web'),
        'level2TriggerDescription': format_trigger_description_frontend(level2_triggers, 'level2'),
        'level3TriggerDescription': format_trigger_description_frontend(level3_triggers, 'level3'),
    }


def build_mainboard_display_rows(output_map):
    """构建主板 1-8 号输出的显示行"""
    rows = []
    for i in range(1, 9):
        if i in output_map:
            rows.append(_build_display_row(i, output_map[i]))
        else:
            rows.append(_build_display_row(i, {
                'web_triggers': [], 'level2_triggers': [],
                'level3_triggers': [], 'threshold': 99
            }))
    return rows


def build_subboard_display_rows(output_map, subboard_id):
    """构建指定子板的显示行"""
    base_output = 11 + (int(subboard_id) - 1) * 2
    rows = []
    for i in range(base_output, base_output + 2):
        if i in output_map:
            rows.append(_build_display_row(i, output_map[i]))
    return rows
