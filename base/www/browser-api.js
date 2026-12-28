// 只在离线浏览器演示中加载。已有桌面通信接口时绝不覆盖。
(function () {
    'use strict';
    if (window.pywebview?.api || window.chrome?.webview) return;

    const key = 'fire-ui:browser-demo:v2';
    const now = () => Date.now() / 1000;
    const port = {Device_name: 'PCAN USB（离线演示）', Channel: 'PCAN_USBBUS1', Interface: 'pcan'};
    const portInfo = () => ({...port, devices: [{...port}]});
    const bits = byte => Array.from({length: 8}, (_, i) => Boolean(byte & (1 << i)));
    function record(message, type, id, param0, param1, secondsAgo = 0) {
        return {time: now() - secondsAgo, type, id, param0, param1, message,
            level: type === 4 ? 'fault' : type === 1 ? 'warning' : 'info',
            raw: [param0, param1, id, type, 0, 0, 0, 0]};
    }

    let state = {
        connected: false, auto: false, fire: false, alarm: true,
        notes: {title: '', content: ''},
        history: {
            1: [
                record('探测器2号离线（已恢复）', 4, 2, 1, 2, 900),
                record('1号分区1号警报（复位清除）', 1, 3, 33, 3, 620),
                record('用户点击复位', 3, 0, 1, 3, 600),
                record('手动模式', 3, 0, 2, 6, 240),
                record('用户点击消音', 3, 0, 1, 2, 60),
            ],
            2: [record('自动模式', 3, 1, 2, 6, 3600)],
        },
    };
    // sessionStorage 用于总览、详情与后退导航。禁用存储时当前页面仍可演示。
    function restore() {
        try {
            const saved = JSON.parse(window.sessionStorage.getItem(key));
            if (saved?.history && Array.isArray(saved.history[1])) state = saved;
        } catch { /* 仅使用本页内存 */ }
    }
    function save() {
        try { window.sessionStorage.setItem(key, JSON.stringify(state)); }
        catch { /* 仅使用本页内存 */ }
    }
    restore();
    window.addEventListener?.('pageshow', event => { if (event.persisted) restore(); });

    const outputByte = () => (state.alarm ? 7 : 0) | (state.fire ? 24 : 0);
    const samples = [
        // 编号，温度，CO，烟雾，VOC，氢气（各浓度为原始字节）
        [1, 25, 1, 2, 3, 0], [2, 27, 12, 5, 2, 1], [3, 24, 3, 1, 0, 0],
        [4, 26, 0, 0, 1, 0], [5, 28, 10, 4, 4, 2], [128, 29, 25, 8, 12, 10],
    ];
    const zones = [1, 2, 12];
    function host(id) {
        const online = state.connected && id === 1;
        const alarm = online && state.alarm;
        const stamp = online ? now() : 0;
        return {
            hostname: '主机' + id, zhujiid: id, is_online: online, is_offline: !online,
            status: !online ? '离线' : alarm ? '火警' : '正常',
            has_board_status: online, last_update_time: stamp, last_frame_time: stamp,
            seen_this_session: online, session_host_count: Number(state.connected),
            sensorCount: online ? samples.length : null, subboardCount: online ? zones.length : null,
            boardFaultCount: online ? Number(alarm) : null, boardAlertCount: online ? 0 : null,
            boardAlertLevel: online ? 0 : null, faultCount: online ? Number(alarm) : 1,
            alertCount: Number(alarm), alertLevel: 0, is_fire_alarm: alarm,
            inputs: online ? bits(0) : [], outputs: online ? bits(outputByte()) : [],
            is_auto_mode: online ? state.auto : null,
        };
    }
    function limits(board) {
        const blocked = !state.connected ? 'PCAN 未连接' : !board.is_online ? '主机离线，无法控制' : '';
        const fire = blocked || (state.auto ? '自动模式下无法远程启停灭火装置' : '');
        const start = fire || (state.fire ? '灭火输出已开启，禁止重复启动' : '');
        return {controlBlockedReason: blocked, fireBlockedReason: fire, fireStartBlockedReason: start,
            controlRevision: state.revision || 1, controlPending: null, controlFeedback: state.feedback || '',
            controlReasons: {
                manual: blocked || (!state.auto ? '当前已是手动模式' : ''),
                auto: blocked || (state.auto ? '当前已是自动模式' : state.fire ? '请先关闭灭火输出，再切换自动。' : ''),
                fire_on: start, fire_off: fire, reset: blocked,
            }};
    }
    function updateControl(message = '') {
        state.revision = (state.revision || 1) + 1;
        state.feedback = message;
        save();
    }
    function device() {
        return {hostname: '主机1', zhujiid: 1, lastUpdateTime: now(), isOnline: true,
            hasStatus: true, signalStrength: 20, signal: '20'};
    }
    function detector([id, temp, co, smoke, voc, hydrogen]) {
        return {
            ...device(), detectorId: id, name: '探测器' + id, hasValues: true, hasAlarms: true,
            faultStatus: state.alarm && id === 4 ? 3 : 0, alarmLevel: 0, coAlarmLevel: 0,
            smokeAlarmLevel: 0, tempAlarmLevel: 0, vocAlarmLevel: 0, hydrogenAlarmLevel: 0,
            sensorEnable: 135, vocEnable: 1, coValue: co, smokeValue: smoke,
            vocValue: voc, hydrogenValue: hydrogen, temperature: temp + '℃',
            co: (co / 10).toFixed(1) + 'ppm', smoke: (smoke / 1000).toFixed(3) + 'dbm',
            voc: voc * 10 + 'ppm', hydrogen: hydrogen * 10 + 'ppm',
            tempRiseAlarm: 0, tempExceedAlarm: 0, smokeDetected: 0, smokeExceedAlarm: 0,
            coRiseAlarm: 0, coExceedAlarm: 0, h2RiseAlarm: 0, h2ExceedAlarm: 0,
            vocRiseAlarm: 0, vocExceedAlarm: 0,
        };
    }
    function zone(id) {
        const trigger = id === 1 && state.alarm;
        return {...device(), id: '分区控制器' + id, subboardId: id,
            inputs: [false, false, trigger], outputs: [trigger, false]};
    }

    const api = {
        isDemo: true,
        async search_serial_ports() { return portInfo(); },
        async connect_serial_port(channel) {
            if (channel && channel !== port.Channel && channel !== port.Device_name) {
                return {status: 'Error', error: '请选择演示通道', is_connected: state.connected};
            }
            state.connected = true;
            updateControl();
            return {status: 'Connected', pcan_info: portInfo(), is_connected: true, error: null};
        },
        async disconnect_serial_port() {
            state.connected = false;
            updateControl();
            return {status: 'Disconnected', is_connected: false, current_port: null};
        },
        async get_connection_status() {
            return {is_connected: state.connected, pcan_info: state.connected ? portInfo() : {}};
        },
        async get_all_hosts() {
            const hostStatus = [host(1), host(2)];
            const hostProblems = hostStatus.filter(row => row.status !== '正常').map(row => ({
                ...row, problem: row.is_offline ? '主板离线' : '火警；1 个警报；1 个故障',
                severity: row.is_offline ? 'fault' : 'alert',
            }));
            return {hostStatus, hostProblems};
        },
        async get_host_data(hid) {
            const hostId = Number(hid);
            if (![1, 2].includes(hostId)) return {};
            const board = host(hostId);
            const online = board.is_online;
            const faults = !online ? [{name: '故障', level: 'fault', description: '主板离线'}] :
                state.alarm ? [
                    {name: '警报', level: 'warning', description: '1号分区3号警报'},
                    {name: '探测器4', level: 'fault', detectorId: 4, description: '硬件故障'},
                ] : [];
            return {
                selectedHostInfo: {
                    hostId, hostname: board.hostname, status: board.status, isOnline: online,
                    hasBoardStatus: board.has_board_status, lastUpdateTime: board.last_update_time,
                    lastFrameTime: board.last_frame_time, onlineSensors: board.sensorCount,
                    onlineSubboards: board.subboardCount, faultCount: board.faultCount,
                    alertCount: board.alertCount, problemCount: faults.length, alertLevel: board.alertLevel,
                    ...limits(board),
                },
                detectors: online ? samples.map(detector) : [], subboards: online ? zones.map(zone) : [],
                currentHostFaults: faults, outputsStatus: board.outputs, inputsStatus: board.inputs,
                isAutoMode: board.is_auto_mode, fireStatus: !online ? '未知' : state.fire ? '开启' : '关闭',
                fireExtinguishers: [],
            };
        },
        async send_host_control(hid, command, param1 = 0, param2 = 0, revision) {
            const block = limits(host(Number(hid)));
            if (revision != null && revision !== block.controlRevision) {
                return {status:'error', message:'主机状态已变化，请重新确认。'};
            }
            const reason = block.controlReasons[command];
            if (reason) return {status: 'error', message: reason};
            if (param1 || param2 || !['manual','auto','fire_on','fire_off','reset'].includes(command)) {
                return {status: 'error', message: '不支持此控制命令或单路控制'};
            }
            const history = state.history[1];
            if (command === 'reset') {
                state.alarm = state.fire = state.auto = false;
                history.push(record('用户点击复位', 3, 0, 1, 3));
            } else if (command === 'manual' || command === 'auto') {
                state.auto = command === 'auto';
                history.push(record(state.auto ? '自动模式' : '手动模式', 3, Number(state.auto), 2, 6));
            } else {
                state.fire = command === 'fire_on';
                history.push(record(state.fire ? '灭火器开启' : '灭火器关闭', 3, 0, 3, Number(state.fire)));
            }
            updateControl('离线演示已更新，未下发实际 CAN 指令。');
            return {status: 'success', message: '演示命令已处理'};
        },
        async get_history(hid, limit = 50) {
            return (state.history[Number(hid)] || []).slice(-limit);
        },
        async load_history_file(hid, limit = 200) { return api.get_history(hid, limit); },
        async save_history_file(hid, records) {
            state.history[Number(hid)] = Array.isArray(records) ? records.slice() : [];
            save();
            return {status: 'success'};
        },
        async save_notes(title, content) {
            state.notes = {title: title || '', content: content || ''};
            save();
            return {status: 'success'};
        },
        async get_notes() { return {...state.notes}; },
        async get_latest_frame() {
            const data = [samples.length, zones.length, Number(state.alarm), 0, 0, outputByte(), 0, Number(state.auto)];
            return {has_frame: state.connected, frame: state.connected ?
                {frame_type: 1, main_board_id: 1, sub_board_id: 0, data} : null};
        },
    };
    window.pywebview = window.pywebview || {};
    window.pywebview.api = api;
})();
