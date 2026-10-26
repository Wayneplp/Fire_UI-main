// 模拟 pywebview.api 接口
window.pywebview = {
    api: {
        // 模拟搜索串口
        search_serial_ports: async function() {
            console.log('浏览器模式：模拟搜索串口');
            return {
                'COM1': '模拟串口1',
                'COM2': '模拟串口2'
            };
        },
        
        // 模拟连接串口
        connect_serial_port: async function() {
            console.log('浏览器模式：模拟连接串口');
            return { status: 'Connected' };
        },
        
        // 模拟断开连接
        disconnect_serial_port: async function() {
            console.log('浏览器模式：模拟断开串口');
            return { status: 'Disconnected' };
        },
        
        // 模拟发送数据
        send_data: async function(data) {
            console.log('浏览器模式：模拟发送数据', data);
            return { status: 'Success' };
        },
        
        // 模拟获取所有数据
        get_all_data: async function() {
            return {};
        },
        
        // 模拟日志操作
        log_action: async function(message) {
            console.log('浏览器模式:', message);
            return { status: 'Success' };
        }
    }
}; 