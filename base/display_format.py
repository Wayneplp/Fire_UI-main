"""
处理前端显示和数据更新的模块

主要功能：
1. 提供实时显示数据的接口
2. 处理前端的数据修改请求
3. 同步更新到output_map

数据流向：
前端 <-> display_format.py <-> web_binding2.py的output_map

使用场景：
1. 前端显示：
   - 主板页面：get_mainboard_data() 获取1-8号输出配置
   - 子板页面：get_subboard_data(board_id) 获取指定子板的配置

2. 前端修改：
   - 修改单个输出：update_output(output_id, new_config)
   - 修改完立即调用对应的get方法获取更新后的显示
"""

import web_binding2 as wb

def get_mainboard_data():
    """
    获取主板显示数据（实时）
    
    返回: {
        outputs: [
            {
                outputNo: 输出序号(1-8),
                web_triggers: 网页触发列表,
                web_description: 网页触发描述,
                level2_triggers: 二级触发列表,
                level2_description: 二级触发描述,
                level3_triggers: 三级触发列表,
                level3_description: 三级触发描述,
                threshold: 阈值
            },
            ...
        ]
    }
    """
    result = {'outputs': []}
    
    for i in range(1, 9):
        if i in wb.output_map:
            output_data = wb.output_map[i]
            result['outputs'].append({
                'outputNo': i,
                'web_triggers': output_data['web_triggers'],
                'web_description': format_trigger_description(
                    output_data['web_triggers'], 'web'),
                'level2_triggers': output_data['level2_triggers'],
                'level2_description': format_trigger_description(
                    output_data['level2_triggers'], 'level2'),
                'level3_triggers': output_data['level3_triggers'],
                'level3_description': format_trigger_description(
                    output_data['level3_triggers'], 'level3'),
                'threshold': output_data['threshold']
            })
    
    return result

def get_subboard_data(board_id):
    """
    获取指定子板的显示数据（实时）
    
    参数:
    - board_id: 子板ID (1-40)
    
    返回: {
        outputs: [
            {
                outputNo: 输出序号,
                web_triggers: 网页触发列表,
                web_description: 网页触发描述,
                level2_triggers: 二级触发列表,
                level2_description: 二级触发描述,
                level3_triggers: 三级触发列表,
                level3_description: 三级触发描述,
                threshold: 阈值
            },
            ...
        ]
    }
    """
    result = {'outputs': []}
    
    if 1 <= board_id <= 40:
        base_output = 10 + board_id * 2
        for i in range(2):  # 每个子板2个输出
            output_id = base_output + i
            if output_id in wb.output_map:
                output_data = wb.output_map[output_id]
                result['outputs'].append({
                    'outputNo': output_id,
                    'web_triggers': output_data['web_triggers'],
                    'web_description': format_trigger_description(
                        output_data['web_triggers'], 'web'),
                    'level2_triggers': output_data['level2_triggers'],
                    'level2_description': format_trigger_description(
                        output_data['level2_triggers'], 'level2'),
                    'level3_triggers': output_data['level3_triggers'],
                    'level3_description': format_trigger_description(
                        output_data['level3_triggers'], 'level3'),
                    'threshold': output_data['threshold']
                })
    
    return result

def update_output(output_id, config):
    """
    更新单个输出的配置（立即生效）
    
    参数:
    - output_id: 输出ID (1-8为主板，11-90为子板)
    - config: {
        web_triggers: [触发ID列表],
        level2_triggers: [触发ID列表],
        level3_triggers: [触发ID列表],
        threshold: 阈值(0-99)
    }
    
    返回:
    - 成功返回True，失败返回False
    """
    try:
        # 验证输出ID
        if not ((1 <= output_id <= 8) or (11 <= output_id <= 90)):
            return False
            
        # 验证并更新到output_map
        valid_config = {
            'web_triggers': [],
            'level2_triggers': [],
            'level3_triggers': [],
            'threshold': 99
        }
        
        # 验证并添加网页触发
        for trigger_id in config.get('web_triggers', []):
            if 0 <= trigger_id <= 31:
                valid_config['web_triggers'].append(trigger_id)
                
        # 验证并添加二级触发
        for trigger_id in config.get('level2_triggers', []):
            if 32 <= trigger_id <= 499:
                valid_config['level2_triggers'].append(trigger_id)
                
        # 验证并添加三级触发
        for trigger_id in config.get('level3_triggers', []):
            if 32 <= trigger_id <= 499:
                valid_config['level3_triggers'].append(trigger_id)
                
        # 验证并设置阈值
        threshold = config.get('threshold', 99)
        if 0 <= threshold <= 99:
            valid_config['threshold'] = threshold
            
        # 更新到output_map
        return wb.update_output_config(output_id, valid_config)
        
    except Exception as e:
        print(f"更新输出{output_id}配置失败: {e}")
        return False

def format_trigger_description(triggers, trigger_type):
    """
    格式化触发条件的描述
    
    参数:
    - triggers: 触发ID列表
    - trigger_type: 触发类型('web'/'level2'/'level3')
    
    返回: 格式化的描述字符串
    """
    if not triggers:
        return ""
        
    descriptions = []
    for trigger_id in triggers:
        if trigger_type == 'web':
            descriptions.append(f"网页{trigger_id}")
        elif 32 <= trigger_id <= 39:
            descriptions.append(f"主板输入{trigger_id-31}")
        elif 100 <= trigger_id <= 299:
            descriptions.append(f"探测器{trigger_id-99}")
        elif 300 <= trigger_id <= 419:
            board_id = (trigger_id - 300) // 3 + 1
            port_id = (trigger_id - 300) % 3 + 1
            descriptions.append(f"子板{board_id}输入{port_id}")
    
    return ", ".join(descriptions)
