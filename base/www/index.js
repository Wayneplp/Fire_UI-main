'use strict';

const { ref, computed, watch, nextTick, onMounted, onUnmounted } = Vue;
const isDetail = location.pathname.endsWith('/detail.html');
const rawId = new URLSearchParams(location.search).get('hid');
const hostId = /^\d{1,3}$/.test(rawId || '') && Number(rawId) <= 255 ? Number(rawId) : null;
const tone = monitorComponents.tone;
const display = value => value ?? '—';
const levelText = value => value > 0 ? value + ' 级' : '—';
const pad = value => String(value).padStart(2, '0');
function localDay(date) {
    return [date.getFullYear(), pad(date.getMonth()+1), pad(date.getDate())].join('-');
}
function dateText(seconds) {
    const date = new Date(seconds * 1000);
    if (!seconds || !Number.isFinite(date.getTime())) return '—';
    return localDay(date) + ' ' + date.toTimeString().slice(0,8);
}
const closeDialog = id => document.getElementById(id).close();
const showDialog = id => document.getElementById(id).showModal();

// Do not leave old readings or controls live when the WebView bridge stops replying.
async function readResult(request) {
    let timer;
    try {
        return await Promise.race([request, new Promise((_, reject) => {
            timer = setTimeout(() => reject(new Error('主站响应超时')), 4500);
        })]);
    } finally {
        clearTimeout(timer);
    }
}

function historyView(api) {
    const historyRows = ref([]), recent = ref([]), historyBusy = ref(false), historyError = ref('');
    const fromDate = ref(''), toDate = ref(''), keyword = ref(''), historyType = ref(''), deviceFilter = ref('');
    const kinds = ['火警/报警','气体报警','控制操作','故障','触发','输出','其他'];
    const page = ref(1), pageSize = 30;
    function deviceName(row) {
        // 事件 ID 还会表示模式、按键等，不能把所有编号都当作探测器号。
        const {type, param0, id} = row;
        if (type === 1 && param0 === 33) return '分区' + Math.floor(id / 3);
        if ((type === 3 && param0 === 4) || (type === 4 && param0 === 2 && id > 0)) return '分区' + id;
        if (id > 0 && (type === 2 || (type === 1 && [51,52,53,83].includes(param0)) ||
            (type === 4 && [0,1].includes(param0)))) return '探测器' + id;
        return '主板及其他';
    }
    const historyDevices = computed(() => [...new Set(historyRows.value.map(row => row.device))]
        .sort((a,b) => a.localeCompare(b,'zh-CN',{numeric:true})));
    function records(list) {
        return list.slice().reverse().map(row => ({
            ...row, day: localDay(new Date(row.time * 1000)), device:deviceName(row),
            kind: kinds[Number(row.type)-1] || '其他'
        })).sort((a,b) => b.time - a.time);
    }
    const matches = computed(() => {
        const query = keyword.value.toLowerCase();
        return historyRows.value.filter(row =>
            (!fromDate.value || row.day >= fromDate.value) &&
            (!toDate.value || row.day <= toDate.value) &&
            (!historyType.value || historyType.value === row.kind) &&
            (!deviceFilter.value || deviceFilter.value === row.device) &&
            (!query || String(row.message || '').toLowerCase().includes(query) ||
                String(row.id) === query)
        );
    });
    const pageCount = computed(() => Math.max(1, Math.ceil(matches.value.length / pageSize)));
    const pageRows = computed(() => matches.value.slice((page.value-1)*pageSize, page.value*pageSize));
    function changePage(offset) {
        page.value = offset ? page.value + offset : 1;
        document.querySelector('#history .scroll')?.scrollTo(0,0);
    }
    watch([fromDate,toDate,keyword,historyType,deviceFilter], () => changePage(0));
    function clearFilters() {
        fromDate.value = toDate.value = keyword.value = historyType.value = deviceFilter.value = '';
    }
    // The query is a stable snapshot. Live updates must not move results between pages.
    async function loadHistory() {
        if (historyBusy.value || hostId == null) return;
        historyBusy.value = true;
        try {
            historyRows.value = records(await readResult(api.get_history(hostId,2000)));
            if (!historyDevices.value.includes(deviceFilter.value)) deviceFilter.value = '';
            historyError.value = '';
            changePage(0);
        } catch {
            historyError.value = '历史记录读取失败，请刷新。';
        } finally {
            historyBusy.value = false;
        }
    }
    function openHistory() {
        showDialog('history');
        loadHistory();
    }
    let reading = false;
    async function loadRecent() {
        if (reading || historyBusy.value || document.getElementById('history')?.open) return;
        reading = true;
        try {
            recent.value = records(await readResult(api.get_history(hostId,50)));
            historyError.value = '';
        } catch {
            historyError.value = '最近记录读取失败，正在重试。';
        } finally {
            reading = false;
        }
    }
    return {historyRows,recent,historyBusy,historyError,fromDate,toDate,keyword,historyType,
        historyDevices,deviceFilter,kinds,page,matches,pageCount,pageRows,changePage,clearFilters,openHistory,loadHistory,loadRecent};
}

function connectionView(api, connection, refresh, notify) {
    const devices = ref([]), channel = ref(''), portError = ref('');
    const connecting = ref(false), scanning = ref(false);
    async function scan() {
        if (scanning.value || connection.value.is_connected) return;
        scanning.value = true;
        portError.value = '';
        try {
            const found = await readResult(api.search_serial_ports());
            devices.value = found?.devices || (found?.Channel ? [found] : []);
            if (!devices.value.some(d => d.Channel === channel.value)) {
                channel.value = devices.value.length === 1 ? devices.value[0].Channel : '';
            }
            if (!devices.value.length) portError.value = '请检查 PCAN 设备后重新搜索。';
        } catch {
            devices.value = [];
            channel.value = '';
            portError.value = '搜索失败，请检查 PCAN 驱动和设备。';
        } finally {
            scanning.value = false;
        }
    }
    function showConnection() {
        portError.value = '';
        if (connection.value.is_connected) {
            const info = connection.value.pcan_info;
            devices.value = info?.Channel ? [info] : [];
            channel.value = info?.Channel || '';
        } else {
            scan();
        }
        showDialog('connection');
    }
    async function toggleConnection() {
        if (connecting.value || scanning.value) return;
        const disconnect = connection.value.is_connected;
        if (!disconnect && !channel.value) return;
        connecting.value = true;
        portError.value = '';
        try {
            const result = await (disconnect ? api.disconnect_serial_port() : api.connect_serial_port(channel.value));
            if (result.status !== (disconnect ? 'Disconnected' : 'Connected')) {
                portError.value = result.error || '连接状态未改变，请检查设备。';
                return;
            }
            closeDialog('connection');
            notify(disconnect ? 'CAN 已断开' : 'CAN 已连接');
        } catch {
            portError.value = '无法更改连接，请核对设备状态。';
        } finally {
            connecting.value = false;
            await refresh();
        }
    }
    return {devices,channel,portError,connecting,scanning,scan,showConnection,toggleConnection};
}

function overviewView(hosts, syncError) {
    const statusFilter = ref(''), hostSearch = ref(''), showFilters = ref(false);
    // Match the available area inside the original image frame on resize.
    const homeHeight = ref(480);
    let observer;
    onMounted(() => {
        const frame = document.querySelector('.overview .left');
        if (!frame) return;
        observer = new ResizeObserver(([entry]) => { homeHeight.value = Math.max(100, Math.floor(entry.contentRect.height)); });
        observer.observe(frame);
    });
    onUnmounted(() => observer?.disconnect());
    const filteredHosts = computed(() => hosts.value.filter(row =>
        (!statusFilter.value || statusFilter.value === row.status) &&
        (!hostSearch.value || row.hostname.includes(hostSearch.value) || String(row.zhujiid).includes(hostSearch.value))
    ));
    const lastFrame = computed(() => Math.max(0, ...hosts.value.map(row => row.last_frame_time || row.last_update_time || 0)));
    const metrics = computed(() => {
        const rows = hosts.value;
        const count = test => syncError.value ? null : rows.filter(test).length;
        return [
            {label:'在线主机', value:count(r=>r.is_online), total:rows.length, tone:'blue'},
            {label:'火警主机', value:count(r=>r.status==='火警'), tone:'red'},
            {label:'在线故障主机', value:count(r=>r.is_online && r.faultCount>0), tone:'amber'},
            {label:'离线主机', value:count(r=>r.is_offline), tone:'grey'}
        ];
    });
    const detailUrl = id => './detail.html?hid=' + encodeURIComponent(id);
    return {statusFilter,hostSearch,filteredHosts,lastFrame,metrics,detailUrl,showFilters,homeHeight};
}

function detailView(api, detail, connection, syncError, refresh) {
    const info = computed(() => detail.value.selectedHostInfo || {});
    const hostName = computed(() => info.value.hostname || (hostId == null ? '未知主机' : '主机' + hostId));
    const online = computed(() => !syncError.value && connection.value.is_connected && info.value.isOnline);
    const ready = computed(() => online.value && info.value.hasBoardStatus && typeof detail.value.isAutoMode === 'boolean');
    const currentStatus = computed(() => syncError.value ? '未知' : info.value.status || '待同步');
    const modeText = computed(() => !ready.value ? '未知' : detail.value.isAutoMode ? '自动' : '手动');
    const fireStatus = computed(() => ready.value ? detail.value.fireStatus || '未知' : '未知');
    const fireTone = computed(() => ({'开启':'red','不一致':'amber'})[fireStatus.value] || '');
    const detectors = computed(() => detail.value.detectors || []);
    const subboards = computed(() => detail.value.subboards || []);
    const faults = computed(() => syncError.value ? [] : detail.value.currentHostFaults || []);
    const validDevice = row => online.value && row.isOnline;
    const readings = [
        {key:'temperature',label:'温度',unit:'℃',width:41},
        {key:'co',label:'CO',unit:'ppm',width:42},
        {key:'smoke',label:'烟雾',unit:'dbm',width:48},
        {key:'voc',label:'VOC',unit:'ppm',width:44},
        {key:'hydrogen',label:'氢气',unit:'ppm',width:44}
    ];
    function reading(row,key) {
        if (!validDevice(row) || !row.hasValues || row[key] == null) return '—';
        // Units are shown once in the table header. Keep the original precision.
        return String(row[key]).replace(/(?:℃|ppm|dbm)$/i,'');
    }
    function deviceState(row) {
        if (syncError.value) return '未知';
        if (!validDevice(row)) return '离线';
        // 独立报警帧可能比状态帧先到，两组数据分别判断有效期。
        if (row.hasAlarms && row.alarmFlagsActive) return '报警';
        if (!row.hasStatus) return '待同步';
        if (row.inputs?.some(Boolean) || row.alarmLevel === 4 || row.tempAlarmLevel || row.smokeAlarmLevel ||
            row.coAlarmLevel || row.vocAlarmLevel || row.hydrogenAlarmLevel || row.faultStatus === 1) return '报警';
        if ([2,3].includes(row.faultStatus)) return '故障';
        if (row.alarmLevel >= 1 && row.alarmLevel <= 3) return '预警';
        return row.faultStatus === 4 ? '初始化' : '在线';
    }
    function bit(row, key, n) {
        return validDevice(row) && row.hasStatus ? row[key]?.[n-1] : null;
    }

    const commands = {
        auto:{name:'切换到自动',warning:'有火警或现场急启时，切入自动可能立即联动。请先核实现场和输出状态。'},
        manual:{name:'切换到手动',warning:'主板未回传远程启动标志。先确认没有残留启动请求，切回手动可能使灭火输出重新开启。'},
        fire_on:{name:'启动灭火',warning:'整组可能立即启动，配置延时可能不生效。主板未回传急停状态，急停也可能无法阻止远程启动。请先核实现场人员、急停及停机方式。'},
        fire_off:{name:'关闭灭火',warning:'本操作撤销远程启动请求。现场急启仍可能维持输出，请核实两路回读和现场实际状态。'},
        reset:{name:'复位主机',warning:'主板将重新启动，通信会短暂中断。通信恢复后，请现场核实重启结果及设备状态。'}
    };
    const pending = ref(null), acknowledged = ref(false), sending = ref(false), sendError = ref('');
    const modeCommand = computed(() => detail.value.isAutoMode ? 'manual' : 'auto');
    const revision = computed(() => info.value.controlRevision);
    const controlBlocked = computed(() => syncError.value || info.value.controlBlockedReason ||
        (!ready.value || !Number.isInteger(revision.value) ? '等待有效的主板状态，暂不可操作。' : ''));
    // 以后台按帧维护的等待状态为准。关掉弹窗、跳转再回来也不能重复提交。
    const feedback = computed(() => sendError.value ||
        (!syncError.value && info.value.controlFeedback) || '');
    const fireReason = computed(() => {
        if (info.value.controlPending) return '';
        const reasons = info.value.controlReasons || {};
        return reasons[modeCommand.value] || reasons.fire_on || '';
    });
    function blocked(action) {
        if (sending.value) return '正在发送，请稍候。';
        if (controlBlocked.value) return controlBlocked.value;
        if (['auto','manual'].includes(action) && action !== modeCommand.value) return '主机模式已改变，请取消后重新核实。';
        return info.value.controlReasons?.[action] ?? '等待控制状态同步。';
    }
    watch([controlBlocked,modeText,fireStatus,revision], () => {
        acknowledged.value = false;
        if (!sending.value) sendError.value = '';
    });
    const openControl = () => { pending.value = null; showDialog('control'); };
    function ask(action) {
        if (blocked(action)) return;
        pending.value = action;
        acknowledged.value = false;
        sendError.value = '';
        nextTick(() => document.getElementById('cancel-command')?.focus());
    }
    async function confirmControl() {
        const action = pending.value;
        if (!action || !acknowledged.value || blocked(action)) return;
        sending.value = true;
        acknowledged.value = false;
        sendError.value = '';
        try {
            const result = await readResult(api.send_host_control(hostId,action,0,0,revision.value));
            if (result?.status !== 'success') sendError.value = result?.message || '发送失败，请核实主机状态。';
        } catch {
            sendError.value = '未获得发送结果，请先核实现场状态，避免重复操作。';
        } finally {
            pending.value = null;
            try { await refresh(); } finally { sending.value = false; }
        }
    }
    return {info,hostName,ready,currentStatus,modeText,fireStatus,fireTone,detectors,subboards,faults,
        validDevice,deviceState,readings,reading,bit,commands,pending,acknowledged,sending,feedback,modeCommand,
        controlBlocked,fireReason,blocked,openControl,ask,confirmControl};
}

function setupMonitor(api) {
    const demo = api.isDemo === true;
    const connection = ref({is_connected:false}), syncError = ref('');
    const hosts = ref([]), problems = ref([]), detail = ref({});
    const toast = ref('');
    let timer, toastTimer, inflight;
    function notify(text) {
        toast.value = text;
        clearTimeout(toastTimer);
        toastTimer = setTimeout(() => { toast.value = ''; },3000);
    }
    const history = historyView(api);
    const control = detailView(api,detail,connection,syncError,refresh);
    async function poll() {
        try {
            const status = await readResult(api.get_connection_status());
            connection.value = status;
            if (status.error) notify('CAN 接收异常，连接已断开。');
            if (isDetail) {
                if (hostId == null) return;
                const data = await readResult(api.get_host_data(hostId));
                if (data?.selectedHostInfo?.hostId !== hostId) throw new Error('主机信息无效');
                detail.value = data;
                syncError.value = '';
                history.loadRecent();
            } else {
                const result = await readResult(api.get_all_hosts());
                hosts.value = result.hostStatus;
                const order = {'火警':0,'异常':1,'预警':2,'离线':3};
                problems.value = result.hostProblems.slice().sort((a,b) => (order[a.status] ?? 3)-(order[b.status] ?? 3));
                syncError.value = '';
            }
        } catch (error) {
            console.warn('读取主站数据失败', error);
            syncError.value = '未能读取主站数据，已暂停实时显示和控制，正在重试。';
            hosts.value = [];
            problems.value = [];
            if (isDetail) history.loadRecent();
        }
    }
    // At most one bridge read at a time. A manual refresh after a connection
    // change needs a new read even when another poll was already in flight.
    function refresh() {
        if (inflight) return inflight.then(refresh);
        inflight = poll().finally(() => { inflight = null; });
        return inflight;
    }
    async function manualRefresh() {
        if (!inflight) await refresh(); else await inflight;
        if (!syncError.value) notify('列表已刷新，共 ' + hosts.value.length + ' 台主机');
    }
    const ports = connectionView(api,connection,refresh,notify);
    onMounted(() => {
        if (isDetail) document.title = control.hostName.value + ' · 百安消防主站控制系统';
        refresh();
        timer = setInterval(() => { if (!inflight && !ports.connecting.value) refresh(); },1000);
    });
    onUnmounted(() => { clearInterval(timer); clearTimeout(toastTimer); });
    return {demo,hostId,connection,syncError,hosts,problems,detail,toast,manualRefresh,
        display,dateText,levelText,tone,closeDialog,...ports,...overviewView(hosts,syncError),...history,...control};
}

let started = false;
function bootApp() {
    if (started || typeof window.pywebview?.api?.get_connection_status !== 'function') return;
    started = true;
    const app = Vue.createApp({setup: () => setupMonitor(window.pywebview.api)});
    app.use(ElementPlus, {locale:ElementPlusLocaleZhCn});
    monitorComponents.install(app);
    app.mount('#app');
}
window.addEventListener('pywebviewready', bootApp);
bootApp();
setTimeout(() => {
    if (started) return;
    if (window.pywebview?.api) return bootApp();
    if (location.protocol === 'file:' && !window.chrome?.webview) {
        const script = document.createElement('script');
        script.src = './browser-api.js';
        script.onload = bootApp;
        document.head.appendChild(script);
    } else {
        document.getElementById('boot').textContent = '正在等待主站通信接口…';
    }
}, 600);
