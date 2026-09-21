//将python函数整体导入，要用window判断是否存在这个变量
var api; // 先留一个全局变量，等window.pywebview.api出现了，将其赋值给api，之后全文件统一用api.xxx()调用python

var appStarted = false;

function bootApp() {
	if (appStarted) return;
	if (typeof pywebview === "undefined" || !pywebview.api) {
		console.log("启动失败：pywebview.api 未就绪");
		return;
	}
	appStarted = true;
	console.log("启动成功");
	api = window.pywebview.api;
		
		// 从 ElementPlus 中解构出 ElMessage
		const { ElMessage } = ElementPlus;
		
		const app = Vue.createApp({

			setup() {
				// 1) 新增一个历史记录 ref
				const currentHostHistory = Vue.ref([]);
				// 0. 几个子页面信息
				const currentPage = Vue.ref('can');  // 当前页面：serial/hostSelect/hostControl
				const dialogVisible = Vue.ref(false); // 是否显示对话框
				const controlPanelVisible = Vue.ref(false); // 主机控制面板
				const fireExtinguisherStatus = Vue.ref([null, null]); // null=未知, true=开, false=关
				
				// ========================================================================
				// 1. 实际上是主机 子设备 及 各种报警列表
				const hostStatus = Vue.ref([]);				
				
				// 2. 其实是主机报警信息 -swgao
				const hostProblems = Vue.ref([]);
				// ========================================================================

				// ========================================================================	
				// 详细页面中
				// 3. 选择的X号主机信息
				const selectedHostInfo = Vue.ref(null);
				
				// 4. 探测器数据
				const detectors = Vue.ref([]);				
				
				// 5. 分区探测子板数据
				const subboards = Vue.ref([]); // 存储子板数据
				
				// 6. 报警信息列表
				const currentHostFaults = Vue.ref([]);
				
				// 7. 主板警报输出（当前控制面板走 send_host_control，不再使用旧 8 路 IO 面板）
				const isAutoMode = Vue.ref(true);  // 首包 0x01 到达前默认；以回读为准
				// 本地刚切换后的短暂窗口内，不让轮询用旧 Data[7] 盖掉显示
				let modeHoldUntilMs = 0;

				// 8. 自动时，主板当前IO输出状态
				const outputsStatus = Vue.ref(null);
				
				// 9. 当前主机IO输入报警状态
				const inputsStatus = Vue.ref(null);				
				// ========================================================================
				
				// ========================================================================
				// 临时变量
				// 故障数据（结构体）
				const faults = Vue.ref({});	
				
				const updateTimer = Vue.ref(null);
				// 在 setup() 中添加已查看问题的记录？？？？
				const viewedProblems = Vue.ref(new Set());			
				const serialPorts = Vue.ref({});
				const selectedPort = Vue.ref('');
				const isConnected = Vue.ref(false);
				const onlineHosts = Vue.ref([]);
				const selectedHost = Vue.ref(null);
				const noteTitle = Vue.ref('');
				const noteContent = Vue.ref('');				
				// ========================================================================

				//========================================================================
				// 将原始故障类型列表重命名为 faultTypes
				const faultTypes = ['探测器离线','温度传感器异常','烟感传感器异常','CO传感器异常','VOC传感器异常','氢气传感器异常','通信故障','电源故障'];
				
				



				// 2) 类型映射：把 0x10 的 type/level 转成你右侧表“故障类型”想显示的字
				const HistoryTypeText = (rec) => {
					// rec.type 是历史记录类型：1~6（warning/sensor/control/fault/trig/out）
					// rec.level 是后端解码出来的字符串（fault/warning/info/unknown...）
					const typeMap = {
						1: "火警/报警",
						2: "气体报警",
						3: "联动",
						4: "故障",
						5: "触发",
						6: "输出",
					};
					// 优先用 type（更稳定），缺省再用 level
					if (rec && typeof rec.type === "number" && typeMap[rec.type]) return typeMap[rec.type];
					if (rec && rec.level) return String(rec.level);
					return "未知";
					};





				const getRowClassName = ({ row }) => {
					// 只对主机状态表使用此样式
					return row.hasOwnProperty('status') ? `status-${row.status}` : '';
				};
				
				// 新增设置主机状态颜色的方法
				const getStatusColor = (status) => {
					if (status === '正常') return 'green';
					if (status === '异常') return 'orange';
					if (status === '火警') return 'red';
					if (status === '离线') return 'grey';
					return 'black'; // 默认颜色
				};
				
				// 修改获取问题文本颜色的方法
				const getProblemTextColor = (problem) => {
					// 如果已查看，显示灰色
					if (problem.viewed) {
						return 'grey';
					}

					if (problem.is_offline || problem.status === '离线'
						|| (problem.problem && String(problem.problem).indexOf('主板离线') >= 0)) {
						return 'orange';
					}
					
					// 未查看的问题，根据问题类型显示颜色，不考虑主机是否在线
					if (problem.alertLevel >= 3) {
						return 'red';   		// 有火警显示红色
					}
					if (problem.faultCount > 0) {
						return 'orange';  		// 有故障显示橙色
					}
					return '#fff';  			// 默认颜色
				};				
				// ========================================================================


				// ========================================================================
				const searchSerialPorts = async () => {
					console.log("CLICK: search pcan");
					try {
						// 后端返回的就是那坨字典：
						// { Device_name: "...", Channel: "...", Interface: "..." }
						const info = await api.search_serial_ports();
						console.log("搜索到的 PCAN 信息:", info);

						// 判空
						if (!info || !info.Device_name) {
							serialPorts.value = {};
							selectedPort.value = '';
							ElMessage.warning("未检测到 PCAN 设备");
							return;
						}

						// 整理成适合 v-for 的结构：
						// serialPorts = { "PCAN-USB": { Device_name, Channel, Interface } }
						serialPorts.value = {
							[info.Device_name]: info
						};

						// 默认选中这个设备（用设备名做 value）
						selectedPort.value = info.Device_name;

						if (info.warning) {
							ElMessage.warning(info.warning);
						}

					} catch (error) {
						console.error(error);
						ElMessage.error("搜索 CAN 失败");
					}
				};
				
				const connectSerialPort = async () => {
					console.log("connectSerialPort 链接")
					console.log("selectedPort.value", selectedPort.value)
					try {
						const result = await api.connect_serial_port(selectedPort.value);
						console.log("connectSerialPort 链接", result)
						if (result.status === 'Connected'|| result.status === 'OK') {
							// ① 标记已连接
							if (typeof result.is_connected !== "undefined") {
								isConnected.value = !!result.is_connected;
							} else {
								await getConnectionStatus();
							}

							// ② 关闭弹窗 / 切页面
							dialogVisible.value = false;
							currentPage.value = 'hostSelect';

							// ③ ★关键：连接成功后，才启动定时刷新 ★
							startAutoRefresh();

							ElementPlus.ElMessage.success("CAN连接成功");
							
						} else {
							ElementPlus.ElMessage.error("连接失败: " + (result.error || "unknown"));
							isConnected.value = false;
						}
					} catch (error) {
						console.error("连接CAN失败:", error);
						ElementPlus.ElMessage.error("连接CAN失败");
						isConnected.value = false;
					}
				};		
				const resetUiState = () => {
					// 1) 先停掉所有定时器，否则会立刻又刷新回去
					if (updateTimer.value) {
						clearInterval(updateTimer.value);
						updateTimer.value = null;
					}

					// 2) 清空连接与下拉框
					serialPorts.value = {};
					selectedPort.value = '';
					isConnected.value = false;

					// 3) 主页列表：不清空曾接入主机（后端会标离线后仍返回）
					// hostStatus / hostProblems 由断开后 get_all_hosts 刷新

					// 4) 清空详情页数据（detail.html 的表/状态）
					selectedHostInfo.value = null;
					detectors.value = [];
					subboards.value = [];
					currentHostFaults.value = [];
					// 如果你已经加了历史记录数组，这里也清掉
					if (typeof currentHostHistory !== 'undefined') currentHostHistory.value = [];

					outputsStatus.value = null;
					inputsStatus.value = null;
					isAutoMode.value = true;

					// 5) 其它 UI 状态（可选，但建议一起清）
					onlineHosts.value = [];
					selectedHost.value = null;
					faults.value = {};
					viewedProblems.value = new Set();
					noteTitle.value = '';
					noteContent.value = '';

					// 6) 清空中转 xhr（避免误用旧数据）
					xhr.value = {};
					};



				const disconnectSerialPort = async () => {
					try {
						const result = await api.disconnect_serial_port();
						if (result.status === 'Disconnected') {
							// 1) 清详情/连接态，但主机列表保留（拉一次离线态）
							resetUiState();
							try {
								await get_all_hosts();
							} catch (e) {
								console.error("断开后刷新主机列表失败:", e);
							}
							// 2) 回到连接页
							currentPage.value = 'serial';
							ElementPlus.ElMessage.success("CAN已断开");

							// 3) 重新识别设备（让下拉框重新扫描）
							await searchSerialPorts();
						} else {
							ElementPlus.ElMessage.error("断开失败: " + result.error);
						}
					} catch (error) {
						ElementPlus.ElMessage.error("断开CAN失败");
						isConnected.value = true;
					}
				};				
				
				// 新增 toggleConnect 函数
				const toggleConnect = async () => {
					if (isConnected.value) {
						await disconnectSerialPort();
					} else {
						await connectSerialPort();
					}
				};

				searchSerialPorts();
				// ========================================================================

				const getFireStatusText = (index) => {
					const status = fireExtinguisherStatus.value[index];
					if (status === true) return '开启';
					if (status === false) return '关闭';
					return '未知';
				};

				const sendHostControl = async (command, param1 = 0, param2 = 0) => {
					if (!selectedHost.value) {
						ElMessage.warning("请先选择主机");
						return { status: 'error' };
					}
					try {
						const result = await api.send_host_control(
							selectedHost.value, command, param1, param2
						);
						if (result.status === 'success') {
							ElMessage.success("命令已发送");
						} else {
							ElMessage.error(result.message || "发送失败");
						}
						return result;
					} catch (error) {
						console.error("主机控制失败:", error);
						ElMessage.error("主机控制失败");
						return { status: 'error' };
					}
				};

				const toggleHostMode = async () => {
					const command = isAutoMode.value ? 'manual' : 'auto';
					const result = await sendHostControl(command);
					if (result.status === 'success') {
						isAutoMode.value = (command === 'auto');
						// 等下一两帧 0x01 跟上前，避免轮询把模式打回旧值
						modeHoldUntilMs = Date.now() + 2000;
						await Refresh_HostHistory(selectedHost.value);
					}
				};

				const setFireExtinguisher = async (index, turnOn) => {
					const command = turnOn ? 'fire_on' : 'fire_off';
					const result = await sendHostControl(command, index, 0);
					if (result.status === 'success') {
						fireExtinguisherStatus.value[index] = turnOn;
						await Refresh_HostHistory(selectedHost.value);
					}
				};

				const resetHost = async () => {
					await sendHostControl('reset');
				};
				// 取数据中转（get_all_hosts 经 xhr.whole 赋值，避免偶发直接赋值丢失）
				// ========================================================================
				xhr = Vue.ref({});

				const get_all_hosts = async () => {
					const data = await api.get_all_hosts();
					const statusList = (data && Array.isArray(data.hostStatus)) ? data.hostStatus : [];
					const problemList = (data && Array.isArray(data.hostProblems)) ? data.hostProblems : [];
					xhr.whole = data || {};
					hostStatus.value = statusList.slice();
					hostProblems.value = problemList.map((p) => Object.assign({}, p));
				};
				// 历史只读展示：后端内存为准，UI 最多显示最近 N 条；不回写 save_history_file
				const HISTORY_UI_LIMIT = 200;

				const Normalize_History_ForUi = (list) => {
					return (list || []).map(r => ({
						...r,
						typeText: HistoryTypeText(r),
						timeText: r.time ? new Date(r.time * 1000).toLocaleString() : ""
					}));
				};

				const Refresh_HostHistory = async (hid, limit = HISTORY_UI_LIMIT) => {
					if (hid == null || hid === '') return;
					try {
						if (!api.get_history) {
							currentHostHistory.value = [];
							return;
						}
						const list = await api.get_history(hid, limit);
						const arr = Array.isArray(list) ? list.slice() : [];
						// 后端返回时间升序尾部切片；表格按新→旧显示
						arr.sort((a, b) => (b.time || 0) - (a.time || 0));
						currentHostHistory.value = Normalize_History_ForUi(arr);
					} catch (e) {
						console.warn("Refresh_HostHistory failed:", e);
					}
				};

				const get_host_data = async (hid) => {
					const host = await api.get_host_data(hid);
					// 主机不存在/暂无数据时后端返回 {}，不能当完整结构解包
					if (!host || !host.selectedHostInfo) {
						return;
					}
					xhr.host = host;

					selectedHostInfo.value = host.selectedHostInfo;
					detectors.value = host.detectors || [];
					subboards.value = host.subboards || [];
					currentHostFaults.value = host.currentHostFaults || [];
					outputsStatus.value = host.outputsStatus;
					// 0x01 Data[7]：MCU 自动/手动回读（本地刚切换的 hold 窗口内不覆盖）
					if (typeof host.isAutoMode === 'boolean' && Date.now() >= modeHoldUntilMs) {
						isAutoMode.value = host.isAutoMode;
					}
					inputsStatus.value = host.inputsStatus;

					await Refresh_HostHistory(hid);
				};
				// 未连接时不要拉主机表（history.json 恢复的幽灵主机）
				// get_host_data(1);

				// 添加定时刷新函数（打包 exe 长期运行：降低轮询频率，减轻 CPU/接口压力）
				const UI_REFRESH_MS = 1000;
				const startAutoRefresh = () => {
					if (updateTimer.value) {
						clearInterval(updateTimer.value);
					}
					get_all_hosts();
					updateTimer.value = setInterval(() => {
						get_all_hosts();
					}, UI_REFRESH_MS);
				};
				const startAutoRefresh1 = (hid) => {
					if (updateTimer.value) {
						clearInterval(updateTimer.value);
						updateTimer.value = null;
					}
					updateTimer.value = setInterval(() => {
						get_host_data(hid);
					}, UI_REFRESH_MS);
				};

				// 判断当前是否在详情页面
				const isDetailPage = window.location.pathname.includes('detail.html');
				
				// 如果是详情页面，从URL获取主机ID并初始化数据
				if (isDetailPage) {
					const params = new URLSearchParams(window.location.search);
					const hostId = parseInt(params.get('hid'), 10);
					if (!Number.isFinite(hostId)) {
						console.error("detail.html 缺少有效 hid 参数");
						ElementPlus.ElMessage.error("缺少主机参数，请从主页进入");
					} else {
						selectedHost.value = hostId;
						console.log("详情页面初始化，主机ID:", hostId);
						Vue.onMounted(async () => {
							await getConnectionStatus();
							// 未连接也允许看详情（主板离线应显示在故障栏）
							if (!isConnected.value) {
								ElementPlus.ElMessage.warning("未连接 PCAN，主机将显示为离线");
							}
							await get_host_data(hostId);
							startAutoRefresh1(hostId);
						});
					}
				} else {
					// 主页：按连接态决定是否轮询（从详情返回时页面会重载，不能只依赖「点连接」那一次）
					Vue.onMounted(async () => {
						await getConnectionStatus();
						// 曾接入主机始终展示（未连接则为离线），列表不清空
						try {
							await get_all_hosts();
						} catch (e) {
							console.error("主页加载主机列表失败:", e);
						}
						if (isConnected.value) {
							startAutoRefresh();
						}
					});
				}

				// 确保在组件卸载时清除定时器
				Vue.onUnmounted(() => {
					if (updateTimer.value) {
						clearInterval(updateTimer.value);
						updateTimer.value = null;
					}
				});
				
				// ========================================================================
				
				// ========================================================================
				// 页面切换逻辑
				// 进入主机详情页面
				const viewProblemDetails = (problem) => {
					// 标记问题为已查看
					viewedProblems.value.add(problem.hostname + problem.problem);
					problem.viewed = true;
					
					// 从主机名中提取数字
					const hostNumber = problem.hostname.replace(/[^0-9]/g, '');

					// enterHost();
				};
				
		
				// 页面的切换
				// 新增监听 currentPage 变化，在切换到 hostSelect/hostControl 时更新数据
				Vue.watch(currentPage, async (newPage) => {
					
					/*
					// 切换到不同的页面
					if (newPage === 'hostSelect') {
						try {
							updateHostProblems();
						} catch (error) {
							ElMessage.error("加载主机状态失败");
						}
					}
					
					if (newPage === 'hostControl') {
						try {
							// 这里可以添加从后端获取探测器和故障数据的逻辑
							// const response = await api.get_host_data(selectedHost.value);
							// detectors.value = response.detectors;
							// faults.value = response.faults;
						} catch (error) {
							ElMessage.error("加载主机数据失败");
						}
					}
					*/
				});
				
				///*

				// 返回主机选择页面
				const backToHostSelect = () => {
					if (updateTimer.value) {
						clearInterval(updateTimer.value);
						updateTimer.value = null;
					}
					//currentPage.value = 'hostSelect';
					currentPage.value = 'hostSelect';
					window.location.href = `./index.html`;									
				};					
				// 进入主机（用后端 zhujiid，不再从 hostname 抠数字）
				// 搜索/刷新主机列表（主机靠 CAN 上报出现，此处强制拉一次列表）
				const searchHosts = async () => {
					await getConnectionStatus();
					// 详情页点「搜索主机」：回到主页看全表（主页 onMounted 会刷新）
					if (isDetailPage) {
						window.location.href = './index.html';
						return;
					}
					try {
						await get_all_hosts();
						const n = (hostStatus.value || []).length;
						if (n > 0) {
							ElementPlus.ElMessage.success(`已刷新，当前 ${n} 台主机`);
						} else if (!isConnected.value) {
							ElementPlus.ElMessage.warning("未连接 PCAN，且暂无曾接入主机记录");
						} else {
							ElementPlus.ElMessage.info("已刷新，暂未发现主机（需板子上报 CAN 数据）");
						}
					} catch (e) {
						console.error("searchHosts failed:", e);
						ElementPlus.ElMessage.error("刷新主机列表失败");
					}
				};

				const enterHost = async (item) => {
					const hostId = Number(item?.zhujiid);
					if (!Number.isFinite(hostId)) {
						console.error("enterHost: 缺少有效 zhujiid", item);
						ElementPlus.ElMessage.error("主机ID无效，无法进入详情");
						return;
					}

					await getConnectionStatus();
					if (!isConnected.value) {
						ElementPlus.ElMessage.warning("未连接 PCAN，将以离线状态查看主机");
					}

					selectedHost.value = hostId;
					console.log("开始启动主机数据定时器, 主机ID:", hostId);
					window.location.href = `./detail.html?hid=${hostId}`;
				};		
				//*/
					
				// ========================================================================


				// 在 setup() 函数中添加一个新的响应式变量用于存储定时器ID
				

				// 在组件卸载时清除定时器
				Vue.onUnmounted(() => {
					if (updateTimer.value) {
						clearInterval(updateTimer.value);
						updateTimer.value = null;
					}
				});

				const handOpen=()=>{
					dialogVisible.value=true
				}			
				
				// 在 setup() 中添加获取连接状态的函数
				const getConnectionStatus = async () => {
					try {
						const status = await api.get_connection_status();
						console.log("【getConnectionStatus】后端返回：", status);
						isConnected.value = !!status.is_connected;
						selectedPort.value = status.pcan_info?.Channel || status.pcan_info?.Device_name || null;
					} catch (error) {
						console.error("获取连接状态失败:", error);
					}
				};

				// 暴露给模板, 当数据变化时，Vue 会自动更新相关视图
				return {
					//以下是变量或结构体
					currentPage,			//各个子页面切换
					getStatusColor,			//主机信息列表的颜色（区分报警不报警）
					viewProblemDetails,		//报警是否已被查看
					
					
					
					//放到一个里面不就完了
					//xhr.whole
					hostStatus,				//主机子设备信息列表结构体
					hostProblems,			//主机报警信息列表结构体->hostStatus->get_mainboard_status
		
		
					//xhr.host
					selectedHostInfo,		//当前激活的主机结构体->hostStatus->get_mainboard_status					
					detectors,				//探测器结构体->getDetectorData
					subboards,				//分区探测子控制器结构体->get_subboard_status
					currentHostFaults,		//主机当前的故障结构体->faults->get_detector_status
					outputsStatus,			//主板 outputs 回读（0x01 Data[5]）
					inputsStatus,			//主机报警输入结构体


					//智能选择某种颜色
					getProblemTextColor,	//报警信息颜色函数
					getRowClassName,
					
					
					//串口相关
					serialPorts,
					selectedPort,
					isConnected,
					searchSerialPorts,
					connectSerialPort,
					disconnectSerialPort,
					toggleConnect,
					//页面切换函数
					enterHost,
					backToHostSelect,
					searchHosts,

					dialogVisible,
					handOpen,
					controlPanelVisible,
					getFireStatusText,
					toggleHostMode,
					setFireExtinguisher,
					resetHost,

					isAutoMode,				//手动、自动变量
					currentHostHistory,	 		// 主机历史记录
					/*					
					hostAutoModeMap,		//主机8个警报输出状态记录
					isAutoMode,				//手动、自动变量
					
					//以下是函数
					updateHostData,			//刷新主机数据函数
										
					updateTimer,			//页面刷新函数
					toggleControlMode,		//手动、自动模式切换函数					
					
					onlineHosts,	
					selectedHost,
					searchHosts,
					searchSerialPorts,

					noteTitle,
					noteContent,		

					faults,
					*/
					//=================
				};
			}
			
		});

		app.use(ElementPlus, {
			locale: ElementPlusLocaleZhCn
		});

		app.mount('#app');
}

window.addEventListener("pywebviewready", bootApp);

// 打包 exe：由 pywebview 注入 API；仅 file:// 本地浏览器调试才加载 mock
function isBrowserDebugMode() {
	return window.location.protocol === "file:";
}

setTimeout(function () {
	if (appStarted) return;
	if (typeof pywebview !== "undefined" && pywebview.api) {
		bootApp();
		return;
	}
	if (!isBrowserDebugMode()) {
		console.log("等待 pywebview API 注入...");
		return;
	}
	var script = document.createElement("script");
	script.src = "browser-api.js";
	script.onload = bootApp;
	document.head.appendChild(script);
}, 300);