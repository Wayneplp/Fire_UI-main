//将python函数整体导入，要用window判断是否存在这个变量
var api;

// //为了延迟加载，防止js快于pywebview
// setTimeout(function(){
// 	if (typeof(pywebview) != "undefined") {
// 		console.log("启动成功");
// 		api = window.pywebview.api;
		
// 		const app = Vue.createApp({
// 			setup() {
// 				const serialPorts = Vue.ref({});
// 				const selectedPort = Vue.ref('');
// 				const isConnected = Vue.ref(false);
// 				const receivedData = Vue.ref({});
// 				const sendData = Vue.ref({
// 					frameType: 1,
// 					mainboardId: 1,
// 					subboardId: 1,
// 					dataValues: [0, 0, 0, 0, 0, 0, 0, 0]
// 				});
// 				let dataPollingInterval = null;
// 				const sendText = Vue.ref('');
// 				const menuItems = Vue.ref({});
// 				const currentMenu = Vue.ref('default');
// 				let menuPollingInterval = null;
// 				const triggerDialogVisible = Vue.ref(false);
// 				const selectedMainboardTriggers = Vue.ref([]);
// 				const selectedDetectorTriggers = Vue.ref([]);
// 				const selectedSubboardTriggers = Vue.ref([]);
// 				const currentEditingRow = Vue.ref(null);
// 				const deleteDialogVisible = Vue.ref(false);
// 				const currentDeletingRow = Vue.ref(null);
// 				const selectedWebTriggers = Vue.ref([]);
// 				const currentEditingType = Vue.ref(null);
// 				const mainboardIdInput = Vue.ref(1);  // 默认值为1
// 				const currentMainboardId = Vue.ref(1);  // 当前使用的主板ID
// 				const tempMainboardId = Vue.ref(1);     // 临时存储用户输入的主板ID
// 				const output_map = Vue.ref({});
// 				const mapPosition = Vue.ref('');  // 存储输入的位置
// 				const mapValue = Vue.ref('');     // 存储显示的值
// 				const triggerInput = Vue.ref('');  // 改名
// 				const triggerOutput = Vue.ref(''); // 改名
// 				const flashButtonCooldown = Vue.ref(0);  // 写入Flash按钮冷却时间
// 				const clearButtonCooldown = Vue.ref(0);  // 清空配置按钮冷却时间
// 				const buttonCooldown = Vue.ref(0);  // 共享的冷却时间
// 				const thresholdDialogVisible = Vue.ref(false);
// 				const selectedThreshold = Vue.ref(99);
// 				const currentEditingThresholdRow = Vue.ref(null);
// 				const subboardDialogVisible = Vue.ref(false);
// 				const tempSubboardId = Vue.ref(1);

// 				const searchSerialPorts = async () => {
// 					try {
// 						await api.log_action("点击了搜索串口按钮");
// 						const ports = await api.search_serial_ports();
						
// 						serialPorts.value = ports;
// 						console.log("可用串口:", ports);
// 					} catch (error) {
// 						console.error("搜索串口失败:", error);
						
// 						ElMessage.error("搜索串口失败");
// 					}
// 				};

// 				const connectMainboard = async () => {
// 					await api.log_action("点击了连接主板按钮");
// 					if (!selectedPort.value) {
// 						ElMessage.warning("请先选择串口");
// 						return;
// 					}
// 					try {
// 						const result = await api.connect_serial_port(selectedPort.value);
// 						if (result.status === 'Connected') {
// 							isConnected.value = true;
// 							ElMessage.success("主板连接成功");
// 							startDataPolling();
// 							startMenuPolling();
// 						} else {
// 							ElMessage.error("连接失败: " + result.error);
// 						}
// 					} catch (error) {
// 						console.error("连接主板失败:", error);
// 						ElMessage.error("连接主板失败");
// 					}
// 				};

// 				const disconnectSerialPort = async () => {
// 					await api.log_action("点击了断开连接按钮");
// 					try {
// 						const result = await api.disconnect_serial_port();
// 						if (result.status === 'Disconnected') {
// 							isConnected.value = false;
// 							ElMessage.success("串口已断开");
// 							stopDataPolling();
// 							stopMenuPolling();
// 							menuItems.value = { default: '等待数据...' };
// 							currentMenu.value = 'default';
// 						}
// 					} catch (error) {
// 						console.error("断开串口失败:", error);
// 						ElMessage.error("断开串口失败");
// 					}
// 				};

// 				const sendFrame = async () => {
// 					try {
// 						const result = await api.send_frame(
// 							sendData.value.frameType,
// 							sendData.value.mainboardId,
// 							sendData.value.subboardId,
// 							sendData.value.dataValues
// 						);
// 						console.log("发送结果:", result);
// 						if (result.status === 'Success') {
// 							ElMessage.success("发送成功");
// 						}
// 					} catch (error) {
// 						console.error("发送数据失败:", error);
// 						ElMessage.error("发送数据失败");
// 					}
// 				};

// 				const getBackendData = async () => {
// 					if (!isConnected.value) return;
// 					try {
// 						const data = await api.get_all_data();
// 						console.log("获取到的原始数据:", data);
// 						console.log("当前选中的主板ID:", selectedMainboardId.value);
// 						if (data && selectedMainboardId.value) {
// 							console.log("当前主板的数据:", data[selectedMainboardId.value]);
// 						}
// 						receivedData.value = data || {};
// 					} catch (error) {
// 						console.error("获取数据失败:", error);
// 					}
// 				};

// 				const startDataPolling = () => {
// 					if (dataPollingInterval) return;
// 					updateOutputData();
// 					dataPollingInterval = setInterval(updateOutputData, 1000);
// 				};

// 				const stopDataPolling = () => {
// 					if (dataPollingInterval) {
// 						clearInterval(dataPollingInterval);
// 						dataPollingInterval = null;
// 					}
// 				};

// 				const sendTextData = async () => {
// 					await api.log_action("点击了发送数据按钮");
// 					if (!sendText.value) return;
// 					try {
// 						// 将输入的16进制字符串转换为数组
// 						const hexArray = sendText.value.trim().split(/[\s,]+/);
// 						// 验证每个输入是否为有效的16进制
// 						const isValid = hexArray.every(hex => /^[0-9A-Fa-f]{2}$/.test(hex));
						
// 						if (!isValid) {
// 							ElMessage.error("请输入有效的16进制数据，每个字节用空格分隔");
// 							return;
// 						}
						
// 						// 转换为数值数组
// 						const data = hexArray.map(hex => parseInt(hex, 16));
						
// 						// 发送数据
// 						const result = await api.send_data(data);
// 						if (result.status === 'Success') {
// 							ElMessage.success("发送成功");
// 							console.log("发送的数据:", data.map(num => '0x' + num.toString(16).toUpperCase().padStart(2, '0')));
// 							sendText.value = '';  // 清空输入框
// 						} else {
// 							ElMessage.error("发送失败: " + (result.message || '未知错误'));
// 						}
// 					} catch (error) {
// 						console.error("发送数据失败:", error);
// 						ElMessage.error("发送数据失败: " + error);
// 					}
// 				};

// 				const handleSelect = (index) => {
// 					console.log('选中菜单项:', index);
// 					currentMenu.value = index;
// 				};

// 				const getMenuConfig = async () => {
// 					try {
// 						// 固定生成1个主板和39个分区控制器的菜单
// 						const config = {};
						
// 						// 添加主板菜单项 - 使用tempMainboardId
// 						// config[`Board_${tempMainboardId.value}`] = `仓内主机${tempMainboardId.value}`;
						
// 						// 添加39个分区控制器菜单项，从1开始 - 使用tempMainboardId
// 						for (let i = 1; i <= 39; i++) {  // 1-39的分区控制器
// 							config[`Board_${tempMainboardId.value}_${i}`] = `分区控制器${i}号`;
// 						}
						
// 						menuItems.value = config;
						
// 						// 如果当前没有选中菜单，默认选中主板 - 使用tempMainboardId
// 						if (currentMenu.value === 'default') {
// 							currentMenu.value = `Board_${tempMainboardId.value}`;
// 						}
						
// 					} catch (error) {
// 						console.error('获取菜单配置失败:', error);
// 						ElMessage.error('获取菜单配置失败');
// 					}
// 				};

// 				const startMenuPolling = () => {
// 					if (menuPollingInterval) return;
// 					getMenuConfig();
// 					menuPollingInterval = setInterval(getMenuConfig, 1000);
// 				};

// 				const stopMenuPolling = () => {
// 					if (menuPollingInterval) {
// 						clearInterval(menuPollingInterval);
// 						menuPollingInterval = null;
// 					}
// 				};

// 				searchSerialPorts();
// 				startMenuPolling();

// 				// 添加计算属性
// 				const selectedMainboardId = Vue.computed(() => {
// 					if (!currentMenu.value) return null;
// 					// 从菜单项中提取主板ID
// 					const match = currentMenu.value.match(/Board_(\d+)/);
// 					return match ? parseInt(match[1]) : null;
// 				});

// 				const selectedSubboardId = Vue.computed(() => {
// 					if (!currentMenu.value) return null;
// 					// 从"子板X"格式中提取子板ID
// 					const match = currentMenu.value.match(/Board_\d+_(\d+)/);
// 					return match ? parseInt(match[1]) : null;
// 				});

// 				const showMainboardData = Vue.computed(() => {
// 					return selectedMainboardId.value !== null && 
// 						   receivedData.value[selectedMainboardId.value] &&
// 						   receivedData.value[selectedMainboardId.value][3];
// 				});

// 				const showSubboardData = Vue.computed(() => {
// 					return selectedMainboardId.value !== null && 
// 						   selectedSubboardId.value !== null &&
// 						   receivedData.value[selectedMainboardId.value] &&
// 						   receivedData.value[selectedMainboardId.value][2] &&
// 						   receivedData.value[selectedMainboardId.value][2][selectedSubboardId.value];
// 				});

// 				const mainboardTableData = Vue.computed(() => {
// 					return Array.from({length: 8}, (_, i) => ({
// 						name: `继电器 ${i + 1}`,
// 						control: false,  // 控制开关状态
// 						status: false    // 实际状态
// 					}));
// 				});

// 				const subboardTableData = Vue.computed(() => {
// 					return Array.from({length: 2}, (_, i) => ({
// 						name: `传感器 ${i + 1}`,
// 						control: false,  // 制开关状态
// 						status: false    // 实际状态
// 					}));
// 				});

// 				// 加控制处理函
// 				const handleMainboardControl = (index) => {
// 					const row = mainboardTableData.value[index];
// 					console.log(`主板继电器 ${index + 1} 控制状态: ${row.control}`);
// 					// 这里可以添加发送控制命令的逻辑
// 				};

// 				const handleSubboardControl = (index) => {
// 					const row = subboardTableData.value[index];
// 					console.log(`子板传感器 ${index + 1} 制状态: ${row.control}`);
// 					// 这里可以添加发送控制命令的逻辑
// 				};

// 				// 添加触发条件的编号范围常
// 				const TRIGGER_RANGES = {
// 					LEVEL1: { start: 0, end: 31 },      // 1级控制（网页）
// 					DETECTOR: { start: 100, end: 299 },  // 探测器触发
// 					SUBBOARD: { start: 300, end: 419 }   // 子板触发（每个子板3个，40个子板）
// 				};

// 				// 获取子板的触发件编范围
// 				const getSubboardTriggerRange = (subboardId) => {
// 					const baseIndex = TRIGGER_RANGES.SUBBOARD.start;
// 					const start = baseIndex + (subboardId - 1) * 3;  // 每个子板占3个编号
// 					return {
// 						start,
// 						end: start + 2  // 3个编号：start, start+1, start+2
// 					};
// 				};

// 				// 修改计算属性
// 				const mainboardRows = Vue.computed(() => {
// 					return Array.from({ length: 8 }, (_, i) => {
// 						const outputNo = i + 1;
// 						const outputData = output_map.value[outputNo] || {
// 							web_triggers: [],
// 							level2_triggers: [],
// 							level3_triggers: [],
// 							threshold: 99
// 						};
						
// 						return {
// 							outputNo: outputNo,
// 							web_triggers: outputData.web_triggers || [],
// 							level2_triggers: outputData.level2_triggers || [],
// 							level3_triggers: outputData.level3_triggers || [],
// 							threshold: outputData.threshold || 99,
// 							webTriggerDescription: formatTriggerDescription(outputData.web_triggers || [], 'web'),
// 							level2TriggerDescription: formatTriggerDescription(outputData.level2_triggers || [], 'level2'),
// 							level3TriggerDescription: formatTriggerDescription(outputData.level3_triggers || [], 'level3')
// 						};
// 					});
// 				});

// 				const subboardRows = Vue.computed(() => {
// 					if (!selectedSubboardId.value) return [];
// 					return Array.from({ length: 2 }, (_, i) => {
// 						const outputNo = 10 + selectedSubboardId.value * 2 + i + 1;
// 						const outputData = output_map.value[outputNo] || {
// 							web_triggers: [],
// 							level2_triggers: [],
// 							level3_triggers: [],
// 							threshold: 99
// 						};
						
// 						return {
// 							outputNo: outputNo,
// 							web_triggers: outputData.web_triggers || [],
// 							level2_triggers: outputData.level2_triggers || [],
// 							level3_triggers: outputData.level3_triggers || [],
// 							threshold: outputData.threshold || 99,
// 							webTriggerDescription: formatTriggerDescription(outputData.web_triggers || [], 'web'),
// 							level2TriggerDescription: formatTriggerDescription(outputData.level2_triggers || [], 'level2'),
// 							level3TriggerDescription: formatTriggerDescription(outputData.level3_triggers || [], 'level3')
// 						};
// 					});
// 				});

// 				// 添加格式化描述的函数
// 				function formatTriggerDescription(triggers, type) {
// 					if (!triggers || !triggers.length) return '无';
					
// 					return triggers.map(id => {
// 						if (type === 'web') {
// 							return `网页触发${id}号`;
// 						} else if (id >= 32 && id <= 39) {
// 							return `主板入${id-31}号`;
// 						} else if (id >= 100 && id <= 299) {
// 							return `探测器${id-99}号`;
// 						} else if (id >= 300) {
// 							const subboardId = Math.floor((id - 300) / 3) + 1;
// 							const inputNo = (id - 300) % 3 + 1;
// 							const temp_num = subboardId - 1;
// 							return `子板${temp_num}输入${inputNo}号`;
// 						}
// 						return `触发${id}号`;
// 					}).join(', ');
// 				}

// 				// 修改算在线设备的逻辑
// 				const onlineDetectors = Vue.computed(() => {
// 					// 返回所有可能的探测器ID (1-200)
// 					return Array.from({ length: 200 }, (_, i) => i + 1);
// 				});

// 				const onlineSubboards = Vue.computed(() => {
// 					// 返回所有可能的子板ID (1-39)
// 					return Array.from({ length: 39 }, (_, i) => i + 1);
// 				});

// 				// 修改计算属性，获取触发条件
// 				const availableTriggers = Vue.computed(() => {
// 					const triggers = {
// 						mainboard: [],  // 格式: [{id: 32, name: '主板1输入1号'}, ...]
// 						detectors: [],  // 格式: [{id: 101, name: '探测器1号'}, ...]
// 						subboards: []   // 格式: [{id: 300, name: '子板1输入1号'}, ...]
// 					};

// 					// 主板输入触发（固定8个输入）
// 					triggers.mainboard = Array.from({ length: 8 }, (_, i) => ({
// 						id: i + 32,
// 						name: `主板${selectedMainboardId.value}输入${i + 1}号`
// 					}));

// 					// 探测器触发（显示有200个探测器）
// 					triggers.detectors = Array.from({ length: 200 }, (_, i) => ({
// 						id: i + 100,
// 						name: `探测器${i + 1}号`
// 					}));

// 					// 子板触发（显示所有40个子板的3个输入）
// 					for (let id = 1; id <= 40; id++) {
// 						const baseId = 300 + (id - 1) * 3;
// 						for (let i = 0; i < 3; i++) {
// 							triggers.subboards.push({
// 								id: baseId + i,
// 								name: `子板${id}输入${i + 1}号`
// 							});
// 						}
// 					}

// 					return triggers;
// 				});

// 				// 修改处理添加钮击函数
// 				const handleAddTrigger = async (row, type) => {
// 					await api.log_action(`点击了添加触发条件按钮，类型: ${type}`);
// 					currentEditingRow.value = row;
// 					currentEditingType.value = type;
					
// 					// 重置所有选择
// 					selectedWebTriggers.value = [];
// 					selectedMainboardTriggers.value = [];
// 					selectedDetectorTriggers.value = [];
// 					selectedSubboardTriggers.value = [];
					
// 					// 根据类型显示不同触发条件选择
// 					switch(type) {
// 						case 'web':
// 							selectedWebTriggers.value = [...(row.web_triggers || [])];
// 							break;
// 						case 'level2':
// 							const level2Triggers = row.level2_triggers || [];
// 							selectedMainboardTriggers.value = level2Triggers.filter(id => id >= 32 && id <= 39);
// 							selectedDetectorTriggers.value = level2Triggers.filter(id => id >= 100 && id <= 299);
// 							selectedSubboardTriggers.value = level2Triggers.filter(id => id >= 300);
// 							break;
// 						case 'level3':
// 							const level3Triggers = row.level3_triggers || [];
// 							selectedMainboardTriggers.value = level3Triggers.filter(id => id >= 32 && id <= 39);
// 							selectedDetectorTriggers.value = level3Triggers.filter(id => id >= 100 && id <= 299);
// 							selectedSubboardTriggers.value = level3Triggers.filter(id => id >= 300);
// 							break;
// 					}
					
// 					triggerDialogVisible.value = true;
// 				};

// 				// 修改确认选函数
// 				const confirmTriggerSelection = async () => {
// 					try {
// 						await api.log_action("点击了触发条件选择对话框的确定按钮");
// 						if (currentEditingRow.value) {
// 							const config = {};

// 							switch(currentEditingType.value) {
// 								case 'web':
// 									config.web_triggers = selectedWebTriggers.value;
// 									// 保持其他触发条件不变
// 									config.level2_triggers = currentEditingRow.value.level2_triggers;
// 									config.level3_triggers = currentEditingRow.value.level3_triggers;
// 									config.threshold = currentEditingRow.value.threshold;
// 									break;
// 								case 'level2':
// 									config.level2_triggers = [
// 										...selectedMainboardTriggers.value,
// 										...selectedDetectorTriggers.value,
// 										...selectedSubboardTriggers.value
// 									];
// 									// 保持其他触发条件不变
// 									config.web_triggers = currentEditingRow.value.web_triggers;
// 									config.level3_triggers = currentEditingRow.value.level3_triggers;
// 									config.threshold = currentEditingRow.value.threshold;
// 									break;
// 								case 'level3':
// 									config.level3_triggers = [
// 										...selectedMainboardTriggers.value,
// 										...selectedDetectorTriggers.value,
// 										...selectedSubboardTriggers.value
// 									];
// 									// 保持其他触发件不变
// 									config.web_triggers = currentEditingRow.value.web_triggers;
// 									config.level2_triggers = currentEditingRow.value.level2_triggers;
// 									config.threshold = currentEditingRow.value.threshold;
// 									break;
// 							}

// 							// 更新配置
// 							const result = await api.update_output_config(
// 								currentEditingRow.value.outputNo,
// 								config
// 							);

// 							if (result.status === 'success') {
// 								// 直接更新本地数据
// 								output_map.value[currentEditingRow.value.outputNo] = {
// 									...output_map.value[currentEditingRow.value.outputNo],
// 									...config
// 								};
// 								ElMessage.success('更新成功');
// 							} else {
// 								ElMessage.error('更新失败');
// 							}
// 						}
// 					} catch (error) {
// 						console.error('更新触发条件失败:', error);
// 						ElMessage.error('更新失败');
// 					} finally {
// 						triggerDialogVisible.value = false;
// 						// 清空选择状态
// 						selectedWebTriggers.value = [];
// 						selectedMainboardTriggers.value = [];
// 						selectedDetectorTriggers.value = [];
// 						selectedSubboardTriggers.value = [];
// 						currentEditingRow.value = null;
// 						currentEditingType.value = null;
// 					}
// 				};

// 				// 恢复原来的删除函数
// 				const handleDeleteTrigger = (row) => {
// 					currentDeletingRow.value = row;
// 					deleteDialogVisible.value = true;
// 				};

// 				const confirmDeleteTrigger = (triggerId) => {
// 					if (currentDeletingRow.value) {
// 						// 从triggers数组中除选中的触发条件
// 						const index = currentDeletingRow.value.triggers.indexOf(triggerId);
// 						if (index > -1) {
// 							currentDeletingRow.value.triggers.splice(index, 1);
							
// 							// 重新生成描述文本
// 							const description = currentDeletingRow.value.triggers.map(id => {
// 								if (id >= 32 && id <= 39) {
// 									return `主板输入${id-31}号`;
// 								} else if (id >= 100 && id <= 299) {
// 									return `探测器${id-100}号`;
// 								} else if (id >= 300) {
// 									const subboardId = Math.floor((id - 300) / 3) + 1;
// 									const inputNo = (id - 300) % 3 + 1;
// 									return `子板${subboardId}输入${inputNo}`;
// 								}
// 								return `触发条件${id}`;
// 							}).join(', ');
							
// 							currentDeletingRow.value.triggerDescription = description;
// 						}
// 					}
// 				};

// 				// 修改重置函数
// 				const handleReset = async (row) => {
// 					await api.log_action("点击了重置按钮");
					
// 					// 清空当前行的所有触发条件
// 					const config = {
// 						web_triggers: [],
// 						level2_triggers: [],
// 						level3_triggers: [],
// 						threshold: 99  // 重置阈值默认值
// 					};
					
// 					// 更新配置
// 					const result = await api.update_output_config(row.outputNo, config);
					
// 					if (result.status === 'success') {
// 						// 直接更新本地数据
// 						output_map.value[row.outputNo] = {
// 							...output_map.value[row.outputNo],
// 							...config
// 						};
						
// 						// 更新行数据
// 						row.web_triggers = [];
// 						row.level2_triggers = [];
// 						row.level3_triggers = [];
// 						row.threshold = 99;
// 						row.webTriggerDescription = '无';
// 						row.level2TriggerDescription = '无';
// 						row.level3TriggerDescription = '无';
						
// 						ElMessage.success('已重置触发条件');
// 					} else {
// 						ElMessage.error('重置失败');
// 					}
// 				};

// 				// 添加子板触发信号范围的计算属性
// 				const subboardTriggerRange = Vue.computed(() => {
// 					return {
// 						start: 303,  // 从303开始
// 						end: 419
// 					};
// 				});

// 				// 控制触发选择对话框显示的计算属性
// 				const showTriggerLists = Vue.computed(() => {
// 					if (!currentEditingType.value) return {};
					
// 					switch (currentEditingType.value) {
// 						case 'web':
// 							return {
// 								webTrigger: true,
// 								mainboardTrigger: false,
// 								detectorTrigger: false,
// 								subboardTrigger: false
// 							};
// 						case 'level2':
// 						case 'level3':
// 							return {
// 								webTrigger: false,
// 								mainboardTrigger: true,
// 								detectorTrigger: true,
// 								subboardTrigger: true
// 							};
// 						default:
// 							return {};
// 					}
// 				});

// 				// 添加一个定时输出函数
// 				const outputControlStatus = async () => {
// 					try {
// 						// 获取主板1的输出1号的控制配置
// 						const result = await api.get_output_status('1', 0);  // 0 表示第一个输出
// 						if (result.status === 'Success') {
// 							console.log('主板1输出1号触发条件:');
// 							console.log('一级触发:', result.level1);
// 							console.log('二级触发:', result.level2);
// 							console.log('三级触发:', result.level3);
// 							console.log('三级阈值:', result.threshold);
// 						}
// 					} catch (error) {
// 						console.error('获取输出状态失败:', error);
// 					}
// 				};

// 				// 在 setup 函数中添加定时器
// 				const startStatusPolling = () => {
// 					// 5秒输出一次状态
// 					setInterval(outputControlStatus, 5000);
// 				};

// 				// 修改更新主板ID的方法
// 				const updateMainboardId = async () => {
// 					try {
// 						if (!isConnected.value) {
// 							ElMessage.warning('请先连接串口');
// 							return;
// 						}

// 							await api.log_action("点击了设置主板ID按钮");
							
// 							// 构造命令字符串：ID 1 <tempMainboardId>
// 							const cmd = `ID 1 ${tempMainboardId.value}`;
// 							const data = [...cmd].map(c => c.charCodeAt(0)).concat([0x0D, 0x0A]);
// 							const result = await api.send_data(data);
// 							if (result.status === 'Success') {
// 								ElMessage.success('已发送设置ID命令');
// 								// 更新当前主板ID
// 								currentMainboardId.value = tempMainboardId.value;
// 							} else {
// 								ElMessage.error(result.message || '设置失败');
// 							}
// 						} catch (error) {
// 							console.error('设置主板ID失败:', error);
// 							ElMessage.error('设置主板ID失败');
// 						}
// 					};

// 				// 添加获数据的函数
// 				const updateOutputData = async () => {
// 					try {
// 						if (currentMenu.value.startsWith('Board_')) {
// 							const parts = currentMenu.value.split('_');
// 							if (parts.length === 2) {
// 								// 主板数据
// 								const data = await api.get_mainboard_data(parseInt(parts[1]));
// 								if (data && data.outputs) {
// 									mainboardRows.value = data.outputs.map(output => ({
// 										...output,
// 										webTriggerDescription: output.web_triggers.length ? 
// 											output.web_triggers.map(id => `触发${id}`).join(', ') : '无',
// 										level2TriggerDescription: output.level2_triggers.length ? 
// 											output.level2_triggers.map(id => `触发${id}`).join(', ') : '无',
// 										level3TriggerDescription: output.level3_triggers.length ? 
// 											output.level3_triggers.map(id => `触发${id}`).join(', ') : '无'
// 									}));
// 								}
// 							} else if (parts.length === 3) {
// 								// 子板数据
// 								const subboardId = parseInt(parts[2]);
// 								console.log("正在获取子板数据, ID:", subboardId); // 调试信息
// 								const data = await api.get_subboard_data(subboardId);
// 								console.log("获取到的子板数据:", data); // 调试信息
								
// 								if (data && data.outputs) {
// 									subboardRows.value = data.outputs.map(output => ({
// 										...output,
// 										webTriggerDescription: output.web_triggers.length ? 
// 											output.web_triggers.map(id => `触发${id}`).join(', ') : '无',
// 										level2TriggerDescription: output.level2_triggers.length ? 
// 											output.level2_triggers.map(id => `触发${id}`).join(', ') : '无',
// 										level3TriggerDescription: output.level3_triggers.length ? 
// 											output.level3_triggers.map(id => `触发${id}`).join(', ') : '无'
// 									}));
// 									console.log("处理后的子板数据:", subboardRows.value); // 调试信息
// 								} else {
// 									console.error("获取子板数据失败或数据为空");
// 									subboardRows.value = [];
// 								}
// 							}
// 						}
// 					} catch (error) {
// 						console.error('更新输出数据失败:', error);
// 						subboardRows.value = []; // 确保在出错时清空数据
// 					}
// 				};

// 				// 在setup函数中添加sendTriggerConfig方法
// 				const sendTriggerConfig = async () => {
// 					try {
// 						if (buttonCooldown.value > 0) {
// 							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
// 							return;
// 						}

// 						await api.log_action("点击了更新触发映射按钮");
						
// 						// 开始倒计时
// 						startCooldown();
						
// 						// 调用后更新trigger_map
// 						const result = await api.send_trigger_config();
						
// 						if (result.status === 'success') {
// 							ElMessage.success('触发映射已更新');
// 						} else {
// 							ElMessage.error(result.message || '更新失败');
// 						}
// 					} catch (error) {
// 						console.error('更新触发映射失败:', error);
// 						ElMessage.error('更新触发映射失败');
// 					}
// 				};

// 				// 修改查询方法
// 				const handleTriggerQuery = async () => {
// 					try {
// 						// 验证输入是否为数字
// 						const triggerId = parseInt(triggerInput.value);
// 						if (isNaN(triggerId)) {
// 							triggerOutput.value = '';
// 							return;
// 						}
						
// 						const result = await api.get_trigger_map_element(triggerId);
// 						if (result.status === 'success') {
// 							if (triggerId < 32) {
// 								// 网页触发
// 								triggerOutput.value = `输出: ${result.value.join(', ') || '无'}`;
// 							} else {
// 								// 二级和三级触发
// 								const level2 = result.value.level2.join(', ') || '无';
// 								const level3 = result.value.level3.join(', ') || '无';
// 								triggerOutput.value = `二级输出: ${level2}; 三级输出: ${level3}`;
// 							}
// 						} else {
// 							triggerOutput.value = '无效';
// 						}
// 					} catch (error) {
// 						console.error('获取触发输出失败:', error);
// 						triggerOutput.value = '错误';
// 					}
// 				};

// 				// 修改倒计时处理函数
// 				const startCooldown = () => {
// 					buttonCooldown.value = 1;  // 设置5秒冷却时间
// 					const timer = setInterval(() => {
// 						buttonCooldown.value--;
// 						if (buttonCooldown.value <= 0) {
// 							clearInterval(timer);
// 						}
// 					}, 1000);
// 				};

// 				// 修改writeToFlash函数
// 				const writeToFlash = async () => {
// 					try {
// 						if (buttonCooldown.value > 0) {
// 							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
// 							return;
// 						}

// 						await api.log_action("点击了写入Flash按钮");
// 						console.log("开始写入Flash");
						
// 						// 开始倒计时
// 						startCooldown();
						
// 						// 直接发送指令
// 						const cmd = "CMD0 0 0 0";
// 						const data = [...cmd].map(c => c.charCodeAt(0)).concat([0x0D, 0x0A]);
// 						const result = await api.send_data(data);
						
// 						if (result.status === 'Success') {
// 							ElMessage.success('已发送写入Flash命令');
// 						} else {
// 							console.error("发送写入Flash命令失败:", result);
// 							ElMessage.error('发送写入Flash命令失败');
// 						}
// 					} catch (error) {
// 						console.error('写入Flash失败:', error);
// 						ElMessage.error('写入Flash失败');
// 					}
// 				};

// 				// 修改clearAllConfig函数
// 				const clearAllConfig = async () => {
// 					try {
// 						if (buttonCooldown.value > 0) {
// 							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
// 							return;
// 						}

// 						await api.log_action("点击了清空配置按钮");
// 						console.log("开始清空配置");
						
// 						// 开始倒计时
// 						startCooldown();
						
// 						// 发送清空命令
// 						const cmd = "CMD4 0 0 0";
// 						const data = [...cmd].map(c => c.charCodeAt(0)).concat([0x0D, 0x0A]);
// 						const result = await api.send_data(data);
						
// 						if (result.status === 'Success') {
// 							// 清空所有配置
// 							// 1. 清空主板配置（1-8号输出）
// 							for (let i = 1; i <= 8; i++) {
// 								output_map.value[i] = {
// 									web_triggers: [],
// 									level2_triggers: [],
// 									level3_triggers: [],
// 									threshold: 99
// 								};
// 							}
// 							// 2. 清空子板配置（11-90号输出）
// 							for (let i = 11; i <= 90; i++) {
// 								output_map.value[i] = {
// 									web_triggers: [],
// 									level2_triggers: [],
// 									level3_triggers: [],
// 									threshold: 99
// 								};
// 							}
							
// 							// 3. 重置last_matrix
// 							await api.clear_all_config();
							
// 							ElMessage.success('已清空所有配置');
							
// 							// 刷新当前显示的数据
// 							if (currentMenu.value.startsWith('Board_')) {
// 								const parts = currentMenu.value.split('_');
// 								if (parts.length === 2) {
// 									// 主板面，刷新主板数据
// 									const data = await api.get_mainboard_data(parseInt(parts[1]));
// 									if (data && data.outputs) {
// 										data.outputs.forEach(output => {
// 											output_map.value[output.outputNo] = output;
// 										});
// 									}
// 								} else if (parts.length === 3) {
// 									// 子板页面，刷新子板数据
// 									const data = await api.get_subboard_data(parseInt(parts[2]));
// 									if (data && data.outputs) {
// 										data.outputs.forEach(output => {
// 											output_map.value[output.outputNo] = output;
// 										});
// 									}
// 								}
// 							}
// 						} else {
// 							console.error("发送清空配置命令失败:", result);
// 							ElMessage.error('发送清空配置命令失败');
// 						}
// 					} catch (error) {
// 						console.error('清空配置失败:', error);
// 						ElMessage.error('清空配置失败');
// 					}
// 				};

// 				// 修改阈值处理函数
// 				const handleThresholdChange = async (row, delta) => {
// 					try {
// 						// 计算新的阈值
// 						const newThreshold = Math.max(0, Math.min(99, row.threshold + delta));
// 						if (newThreshold === row.threshold) return;
						
// 						await api.log_action(`修改输出${row.outputNo}的阈值: ${row.threshold} -> ${newThreshold}`);
						
// 						// 更新本地数据
// 						row.threshold = newThreshold;
						
// 						// 更新output_map
// 						const config = {
// 							threshold: newThreshold
// 						};
						
// 						const result = await api.update_output_config(row.outputNo, config);
// 						if (result.status === 'success') {
// 							// 立即发送更新命令
// 							await sendTriggerConfig();
// 						} else {
// 							ElMessage.error(result.message || '更新失败');
// 						}
// 					} catch (error) {
// 						console.error('更新阈值失败:', error);
// 						ElMessage.error('更新阈值失败');
// 					}
// 				};

// 				// 显示阈值选择对话框
// 				const showThresholdDialog = (row) => {
// 					currentEditingThresholdRow.value = row;
// 					selectedThreshold.value = row.threshold;
// 					thresholdDialogVisible.value = true;
// 				};

// 				// 确认阈值修改
// 				const confirmThresholdChange = async () => {
// 					try {
// 						const row = currentEditingThresholdRow.value;
// 						if (!row) return;
						
// 						await api.log_action(`修改输出${row.outputNo}的阈值为${selectedThreshold.value}`);
						
// 						// 更新output_map
// 						const config = {
// 							threshold: selectedThreshold.value
// 						};
						
// 						// 先关闭弹窗
// 						thresholdDialogVisible.value = false;
						
// 						const result = await api.update_output_config(row.outputNo, config);
// 						if (result.status === 'success') {
// 							// 更新本地数据
// 							row.threshold = selectedThreshold.value;
// 							ElMessage.success(`已更新输出${row.outputNo}的阈值`);
// 							// 清空当前编辑行
// 							currentEditingThresholdRow.value = null;
// 						} else {
// 							ElMessage.error(result.message || '更新失败');
// 						}
// 					} catch (error) {
// 						console.error('更新阈值失败:', error);
// 						ElMessage.error('更新阈值失败');
// 					} finally {
// 						// 确保弹窗关闭和清理状态
// 						thresholdDialogVisible.value = false;
// 						currentEditingThresholdRow.value = null;
// 					}
// 				};

// 				// 添加重新加载函数
// 				const reloadBindings = async () => {
// 					try {
// 						if (buttonCooldown.value > 0) {
// 							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
// 							return;
// 						}

// 						await api.log_action("点击了重新加载按钮");
// 						console.log("开始重新加载绑定关系");
						
// 						// 开始倒计时
// 						startCooldown();
						
// 						// 发送CMD5命令
// 						const cmd = "CMD5 0 0 0";
// 						const data = [...cmd].map(c => c.charCodeAt(0)).concat([0x0D, 0x0A]);
// 						const result = await api.send_data(data);
						
// 						if (result.status === 'Success') {
// 							ElMessage.success('已发送重新加载命令');
// 						} else {
// 							console.error("发送重新加载命令失败:", result);
// 							ElMessage.error('发送重新加载命令失败');
// 						}
// 					} catch (error) {
// 						console.error('重新加载失败:', error);
// 						ElMessage.error('重新加载失败');
// 					}
// 				};

// 				const queryMainboardId = async () => {
// 					try {
// 						if (!isConnected.value) {
// 							ElMessage.warning('请先连接串口');
// 							return;
// 						}

// 						await api.log_action("点击了查询主板ID按钮");
// 						const result = await api.query_mainboard_id();
						
// 						if (result.status === 'success') {
// 							ElMessage.success('已发送查询命令');
							
// 							// 等待接收数据的处理会在receive_worker中进行
// 							// 当接收到类似"ID=5"的数据时，更新tempMainboardId的值
// 							// 这部分逻辑需要在receive_worker中实现
// 						} else {
// 							ElMessage.error(result.message || '查询失败');
// 						}
// 					} catch (error) {
// 						console.error('查询主板ID失败:', error);
// 						ElMessage.error('查询主板ID失败');
// 					}
// 				};

// 				const querySubboardId = async () => {
// 					try {
// 						if (!isConnected.value) {
// 							ElMessage.warning('请先连接串口');
// 							return;
// 						}

// 						await api.log_action("点击了查询子板ID按钮");
// 						// 发送查询子板ID命令：0x55 0x01 0x00 0x00
// 						const data = [0x55, 0x01, 0x00, 0x00];  // 修改第二个字节为0x01
// 						const result = await api.send_data(data);
						
// 						if (result.status === 'Success') {
// 							ElMessage.success('已发送查询命令');
// 						} else {
// 							ElMessage.error(result.message || '查询失败');
// 						}
// 					} catch (error) {
// 						console.error('查询子板ID失败:', error);
// 						ElMessage.error('查询子板ID失败');
// 					}
// 				};

// 				const updateSubboardId = async () => {
// 					try {
// 						if (!isConnected.value) {
// 							ElMessage.warning('请先连接串口');
// 							return;
// 						}

// 						await api.log_action("点击了设置子板ID按钮");
// 						// 发送设置子板ID命令：0x55 0x02 ID 0x00
// 						const data = [0x55, 0x02, tempSubboardId.value, 0x00];
// 						const result = await api.send_data(data);
						
// 						if (result.status === 'Success') {
// 							ElMessage.success('已发送设置命令');
// 						} else {
// 							ElMessage.error(result.message || '设置失败');
// 						}
// 					} catch (error) {
// 						console.error('设置子板ID失败:', error);
// 						ElMessage.error('设置子板ID失败');
// 					}
// 				};

// 				const showSubboardDialog = () => {
// 					subboardDialogVisible.value = true;
// 				};

// 				const restartSystem = async () => {
// 					try {
// 						if (buttonCooldown.value > 0) {
// 							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
// 							return;
// 						}

// 						await api.log_action("点击了重启系统按钮");
						
// 						// 开始倒计时
// 						startCooldown();
						
// 						// 发送重启命令，确保加上\r\n
// 						const cmd = "CMD9 0 0 0\r\n";  // 修改这里
// 						const data = [...cmd].map(c => c.charCodeAt(0));
// 						const result = await api.send_data(data);
						
// 						if (result.status === 'Success') {
// 							ElMessage.success('已发送重启命令');
// 						} else {
// 							ElMessage.error(result.message || '发送重启命令失败');
// 						}
// 					} catch (error) {
// 						console.error('发送重启命令失败:', error);
// 						ElMessage.error('发送重启命令失败');
// 					}
// 				};

// 				const openErrorLog = async () => {
// 					try {
// 						if (buttonCooldown.value > 0) {
// 							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
// 							return;
// 						}

// 						await api.log_action("点击了错误记录按钮");
						
// 						// 开始倒计时
// 						startCooldown();
						
// 						// 发送打开错误记录命令，确保加上\r\n
// 						const cmd = "CMD7 0 0 0\r\n";  // 修改这里
// 						const data = [...cmd].map(c => c.charCodeAt(0));
// 						const result = await api.send_data(data);
						
// 						if (result.status === 'Success') {
// 							ElMessage.success('已发送打开错误记录命令');
// 						} else {
// 							ElMessage.error(result.message || '发送打开错误记录命令失败');
// 						}
// 					} catch (error) {
// 						console.error('发送打开错误记录命令失败:', error);
// 						ElMessage.error('发送打开错误记录命令失败');
// 					}
// 				};

// 				const openSystemLog = async () => {
// 					try {
// 						if (buttonCooldown.value > 0) {
// 							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
// 							return;
// 						}

// 						await api.log_action("点击了系统日志按钮");
						
// 						// 开始倒计时
// 						startCooldown();
						
// 						// 发送打开系统日志命令，确保加上\r\n
// 						const cmd = "CMD8 0 0 0\r\n";  // 修改这里
// 						const data = [...cmd].map(c => c.charCodeAt(0));
// 						const result = await api.send_data(data);
						
// 						if (result.status === 'Success') {
// 							ElMessage.success('已发送打开系统日志命令');
// 						} else {
// 							ElMessage.error(result.message || '发送打开系统日志命令失败');
// 						}
// 					} catch (error) {
// 						console.error('发送打开系统日志命令失败:', error);
// 						ElMessage.error('发送打开系统日志命令失败');
// 					}
// 				};

// 				const generateFirmware = async () => {
// 					await api.log_action("点击了生成固件按钮");
// 					try {
// 						const result = await api.generate_firmware();
// 						if (result.status === 'Success') {
// 							ElMessage.success("固件生成成功");
// 						} else {
// 							ElMessage.error("生成固件失败: " + result.message);
// 						}
// 					} catch (error) {
// 						console.error("生成固件失败:", error);
// 						ElMessage.error("生成固件失败");
// 					}
// 				};

// 				const sendConfig = async () => {
// 					await api.log_action("点击了一键配置按钮");
// 					try {
// 						const result = await api.send_config();
// 						if (result.status === 'Success') {
// 							ElMessage.success("配置已发送");
// 						} else {
// 							ElMessage.error("发送配置失败: " + result.message);
// 						}
// 					} catch (error) {
// 						console.error("发送配置失败:", error);
// 						ElMessage.error("发送配置失败");
// 					}
// 				};

// 				return {
// 					serialPorts,
// 					selectedPort,
// 					isConnected,
// 					receivedData,
// 					sendData,
					
// 					searchSerialPorts,
// 					connectMainboard,
					
// 					disconnectSerialPort,
// 					sendFrame,
// 					getBackendData,
// 					startDataPolling,
// 					sendText,
// 					sendTextData,
// 					handleSelect,
// 					menuItems,
// 					currentMenu,
// 					selectedMainboardId,
// 					selectedSubboardId,
// 					showMainboardData,
// 					showSubboardData,
// 					mainboardTableData,
// 					subboardTableData,
// 					handleMainboardControl,
// 					handleSubboardControl,
// 					mainboardRows,
// 					subboardRows,
// 					triggerDialogVisible,
// 					selectedMainboardTriggers,
// 					selectedDetectorTriggers,
// 					selectedSubboardTriggers,
// 					onlineDetectors,
// 					onlineSubboards,
// 					handleAddTrigger,
// 					confirmTriggerSelection,
// 					deleteDialogVisible,
// 					handleDeleteTrigger,
// 					confirmDeleteTrigger,
// 					handleReset,
// 					availableTriggers,
// 					selectedWebTriggers,
// 					mainboardIdInput,
// 					showTriggerLists,
// 					startStatusPolling,
// 					tempMainboardId,
// 					currentMainboardId,
// 					updateMainboardId,
// 					output_map,
// 					sendTriggerConfig,
// 					mapPosition,
// 					mapValue,
// 					triggerInput,
// 					triggerOutput,
// 					handleTriggerQuery,
// 					clearAllConfig,
// 					writeToFlash,
// 					buttonCooldown,
// 					handleThresholdChange,
// 					thresholdDialogVisible,
// 					selectedThreshold,
// 					showThresholdDialog,
// 					confirmThresholdChange,
// 					reloadBindings,
// 					queryMainboardId,
// 					subboardDialogVisible,
// 					tempSubboardId,
// 					showSubboardDialog,
// 					connectMainboard,
// 					querySubboardId,
// 					updateSubboardId,
// 					restartSystem,
// 					openErrorLog,
// 					openSystemLog,
// 					generateFirmware,
// 					sendConfig,
// 				};
// 			}
// 		});

// 		window.vueApp = null;

// 		app.use(ElementPlus, {
// 			locale: ElementPlusLocaleZhCn
// 		});

// 		const vm = app.mount('#app');
// 		window.vueApp = vm;
// 		startStatusPolling();  // 启动状态轮询
		
// 	} else {
// 		console.log("启动失败");
// 	}
// }, 500);



//为了延迟加载，防止js快于pywebview
setTimeout(function(){
	if (typeof(pywebview) != "undefined") {
		console.log("启动成功");
		api = window.pywebview.api;
		const ElMessage = {
			success: (message) => ElementPlus.ElMessage({ type: 'success', message, offset: 80, duration: 2500 }),
			error: (message) => ElementPlus.ElMessage({ type: 'error', message, offset: 80, duration: 3000 }),
			warning: (message) => ElementPlus.ElMessage({ type: 'warning', message, offset: 80, duration: 2500 }),
			info: (message) => ElementPlus.ElMessage({ type: 'info', message, offset: 80, duration: 2500 })
		};
		const ElMessageBox = ElementPlus.ElMessageBox;
		
		const app = Vue.createApp({
			setup() {
				const serialPorts = Vue.ref({});
				const selectedPort = Vue.ref('');
				const isConnected = Vue.ref(false);
				const receivedData = Vue.ref({});
				const sendData = Vue.ref({
					frameType: 1,
					mainboardId: 1,
					subboardId: 1,
					dataValues: [0, 0, 0, 0, 0, 0, 0, 0]
				});
				let dataPollingInterval = null;
				const sendText = Vue.ref('');
				const menuItems = Vue.ref({});
				const currentMenu = Vue.ref('default');
				let menuPollingInterval = null;
				const triggerDialogVisible = Vue.ref(false);
				const selectedMainboardTriggers = Vue.ref([]);
				const selectedDetectorTriggers = Vue.ref([]);
				const selectedSubboardTriggers = Vue.ref([]);
				const currentEditingRow = Vue.ref(null);
				const deleteDialogVisible = Vue.ref(false);
				const currentDeletingRow = Vue.ref(null);
				const selectedWebTriggers = Vue.ref([]);
				const currentEditingType = Vue.ref(null);
				const mainboardIdInput = Vue.ref(1);  // 默认值为1
				const currentMainboardId = Vue.ref(1);  // 当前使用的主板ID
				const tempMainboardId = Vue.ref(1);     // 临时存储用户输入的主板ID
				const output_map = Vue.ref({});
				const mapPosition = Vue.ref('');  // 存储输入的位置
				const mapValue = Vue.ref('');     // 存储显示的值
				const triggerInput = Vue.ref('');  // 改名
				const triggerOutput = Vue.ref(''); // 改名
				const flashButtonCooldown = Vue.ref(0);  // 写入Flash按钮冷却时间
				const clearButtonCooldown = Vue.ref(0);  // 清空配置按钮冷却时间
				const buttonCooldown = Vue.ref(0);  // 共享的冷却时间
				const thresholdDialogVisible = Vue.ref(false);
				const selectedThreshold = Vue.ref(99);
				const currentEditingThresholdRow = Vue.ref(null);
				const subboardDialogVisible = Vue.ref(false);
				const tempSubboardId = Vue.ref(1);
				const settingFailed = Vue.ref(false);

				// 格式化触发描述（须在 connect / 表格刷新之前定义）
				function formatTriggerDescription(triggers, type) {
					if (!triggers || !triggers.length) return '无';
					return triggers.map(id => {
						if (type === 'web') {
							return `网页触发${id}号`;
						} else if (id >= 32 && id <= 39) {
							return `主板入${id-31}号`;
						} else if (id >= 100 && id <= 299) {
							return `探测器${id-99}号`;
						} else if (id >= 300) {
							const subboardId = Math.floor((id - 300) / 3) + 1;
							const inputNo = (id - 300) % 3 + 1;
							return `子板${subboardId - 1}输入${inputNo}号`;
						}
						return `触发${id}号`;
					}).join(', ');
				}

				const buildOutputRow = (output) => ({
					outputNo: output.outputNo,
					web_triggers: output.web_triggers || [],
					level2_triggers: output.level2_triggers || [],
					level3_triggers: output.level3_triggers || [],
					threshold: output.threshold ?? 99,
					webTriggerDescription: formatTriggerDescription(output.web_triggers || [], 'web'),
					level2TriggerDescription: formatTriggerDescription(output.level2_triggers || [], 'level2'),
					level3TriggerDescription: formatTriggerDescription(output.level3_triggers || [], 'level3')
				});

				// pywebview 返回的列表有时是类数组对象，统一转为数字数组
				const normalizeTriggerList = (val) => {
					if (Array.isArray(val)) return val.map(v => Number(v));
					if (val && typeof val === 'object') return Object.values(val).map(v => Number(v));
					return [];
				};

				const parseBackendOutputs = (data) => {
					if (!data || !data.outputs) return [];
					return Array.isArray(data.outputs) ? data.outputs : Object.values(data.outputs);
				};

				const applyRowToTable = (outputNo, cfg, isSubboard = false) => {
					const row = buildOutputRow({ outputNo, ...cfg });
					if (isSubboard) {
						subboardRows.value = subboardRows.value.map(r =>
							r.outputNo === outputNo ? row : r
						);
					} else {
						mainboardRows.value = mainboardRows.value.map(r =>
							r.outputNo === outputNo ? row : r
						);
					}
					output_map.value = {
						...output_map.value,
						[outputNo]: {
							web_triggers: [...row.web_triggers],
							level2_triggers: [...row.level2_triggers],
							level3_triggers: [...row.level3_triggers],
							threshold: row.threshold
						}
					};
				};

				const createDefaultMainboardRows = () => Array.from({ length: 8 }, (_, i) => buildOutputRow({
					outputNo: i + 1,
					web_triggers: [],
					level2_triggers: [],
					level3_triggers: [],
					threshold: 99
				}));

				const mainboardRows = Vue.ref(createDefaultMainboardRows());
				const subboardRows = Vue.ref([]);

				// 供 Python evaluate_js 直接注入表格数据
				window.__vueSetMainboardRows = (rows) => {
					if (!rows || !rows.length) return;
					mainboardRows.value = JSON.parse(JSON.stringify(rows));
					const newMap = { ...output_map.value };
					rows.forEach(row => {
						newMap[row.outputNo] = {
							web_triggers: row.web_triggers || [],
							level2_triggers: row.level2_triggers || [],
							level3_triggers: row.level3_triggers || [],
							threshold: row.threshold ?? 99
						};
					});
					output_map.value = newMap;
					console.log('[UI] 主板表格已更新');
				};
				// 若 Python 在 Vue 就绪前注入了配置，此处补发
				if (window.__pendingMainboardRows) {
					window.__vueSetMainboardRows(window.__pendingMainboardRows);
					window.__pendingMainboardRows = null;
				}

				const refreshMainboardRows = async (mainboardId) => {
					try {
						const display = await api.get_mainboard_display_rows();
						if (display && display.status === 'success' && display.rows && display.rows.length > 0) {
							mainboardRows.value = JSON.parse(JSON.stringify(display.rows));
							const newMap = { ...output_map.value };
							display.rows.forEach(row => {
								newMap[row.outputNo] = {
									web_triggers: normalizeTriggerList(row.web_triggers),
									level2_triggers: normalizeTriggerList(row.level2_triggers),
									level3_triggers: normalizeTriggerList(row.level3_triggers),
									threshold: row.threshold ?? 99
								};
							});
							output_map.value = newMap;
							return;
						}
					} catch (e) {
						console.error('刷新主板数据失败:', e);
					}
					if (mainboardRows.value.length === 0) {
						mainboardRows.value = createDefaultMainboardRows();
					}
				};

				const refreshSubboardRows = async (subboardId) => {
					const sid = subboardId || selectedSubboardId.value;
					if (!sid) {
						subboardRows.value = [];
						return;
					}
					try {
						const display = await api.get_subboard_display_rows(sid);
						if (display && display.status === 'success' && display.rows) {
							subboardRows.value = JSON.parse(JSON.stringify(display.rows));
							const newMap = { ...output_map.value };
							display.rows.forEach(row => {
								newMap[row.outputNo] = {
									web_triggers: normalizeTriggerList(row.web_triggers),
									level2_triggers: normalizeTriggerList(row.level2_triggers),
									level3_triggers: normalizeTriggerList(row.level3_triggers),
									threshold: row.threshold ?? 99
								};
							});
							output_map.value = newMap;
							return;
						}
					} catch (e) {
						console.error('刷新子板数据失败:', e);
					}
					subboardRows.value = [];
				};

				const applySavedMapToMainboard = (savedMap) => {
					if (!savedMap) return 0;
					let count = 0;
					const newMap = { ...output_map.value };
					mainboardRows.value = createDefaultMainboardRows().map(row => {
						const cfg = savedMap[String(row.outputNo)] || savedMap[row.outputNo];
						if (!cfg) return row;
						const normalized = {
							web_triggers: normalizeTriggerList(cfg.web_triggers),
							level2_triggers: normalizeTriggerList(cfg.level2_triggers),
							level3_triggers: normalizeTriggerList(cfg.level3_triggers),
							threshold: cfg.threshold ?? 99
						};
						if (normalized.level2_triggers.length || normalized.level3_triggers.length || normalized.web_triggers.length) {
							count++;
						}
						newMap[row.outputNo] = normalized;
						return buildOutputRow({ outputNo: row.outputNo, ...normalized });
					});
					output_map.value = newMap;
					return count;
				};

				const searchSerialPorts = async () => {
					try {
						await api.log_action("点击了搜索串口按钮");
						const ports = await api.search_serial_ports();
						
						serialPorts.value = ports;
						console.log("可用串口:", ports);
					} catch (error) {
						console.error("搜索串口失败:", error);
						
						ElMessage.error("搜索串口失败");
					}
				};

				const connectMainboard = async () => {
					await api.log_action("点击了连接主板按钮");
					if (!selectedPort.value) {
						ElMessage.warning("请先选择串口");
						return;
					}
					try {
						const result = await api.connect_serial_port(selectedPort.value);
						if (result.status === 'Connected') {
							isConnected.value = true;
							ElMessage.success("主板连接成功");
							// 默认显示仓内主机视图
							currentMenu.value = `Board_${tempMainboardId.value}`;
							// 配置加载与界面注入由后端 connect_serial_port -> load_saved_config -> push_mainboard_ui 完成
							try {
								await api.load_saved_config();
							} catch (loadError) {
								console.error("加载保存配置失败:", loadError);
							}
							getMenuConfig();
							startDataPolling();
							startMenuPolling();
						} else {
							ElMessage.error("连接失败: " + result.error);
						}
					} catch (error) {
						console.error("连接主板失败:", error);
						ElMessage.error("连接主板失败");
					}
				};

				const disconnectSerialPort = async () => {
					await api.log_action("点击了断开连接按钮");
					try {
						const result = await api.disconnect_serial_port();
						if (result.status === 'Disconnected') {
							isConnected.value = false;
							ElMessage.success("串口已断开");
							stopDataPolling();
							stopMenuPolling();
							menuItems.value = { default: '等待数据...' };
							currentMenu.value = 'default';
						}
					} catch (error) {
						console.error("断开串口失败:", error);
						ElMessage.error("断开串口失败");
					}
				};

				const sendFrame = async () => {
					try {
						const result = await api.send_frame(
							sendData.value.frameType,
							sendData.value.mainboardId,
							sendData.value.subboardId,
							sendData.value.dataValues
						);
						console.log("发送结果:", result);
						if (result.status === 'Success') {
							ElMessage.success("发送成功");
						}
					} catch (error) {
						console.error("发送数据失败:", error);
						ElMessage.error("发送数据失败");
					}
				};

				const getBackendData = async () => {
					if (!isConnected.value) return;
					try {
						const data = await api.get_all_data();
						console.log("获取到的原始数据:", data);
						console.log("当前选中的主板ID:", selectedMainboardId.value);
						if (data && selectedMainboardId.value) {
							console.log("当前主板的数据:", data[selectedMainboardId.value]);
						}
						receivedData.value = data || {};
					} catch (error) {
						console.error("获取数据失败:", error);
					}
				};

				const startDataPolling = () => {
					if (dataPollingInterval) return;
					updateOutputData();
					dataPollingInterval = setInterval(updateOutputData, 1000);
				};

				const stopDataPolling = () => {
					if (dataPollingInterval) {
						clearInterval(dataPollingInterval);
						dataPollingInterval = null;
					}
				};

				const sendTextData = async () => {
					await api.log_action("点击了发送数据按钮");
					if (!sendText.value) return;
					try {
						// 将输入的16进制字符串转换为数组
						const hexArray = sendText.value.trim().split(/[\s,]+/);
						// 验证每个输入是否为有效的16进制
						const isValid = hexArray.every(hex => /^[0-9A-Fa-f]{2}$/.test(hex));
						
						if (!isValid) {
							ElMessage.error("请输入有效的16进制数据，每个字节用空格分隔");
							return;
						}
						
						// 转换为数值数组
						const data = hexArray.map(hex => parseInt(hex, 16));
						
						// 发送数据
						const result = await api.send_data(data);
						if (result.status === 'Success') {
							ElMessage.success("发送成功");
							console.log("发送的数据:", data.map(num => '0x' + num.toString(16).toUpperCase().padStart(2, '0')));
							sendText.value = '';  // 清空输入框
						} else {
							ElMessage.error("发送失败: " + (result.message || '未知错误'));
						}
					} catch (error) {
						console.error("发送数据失败:", error);
						ElMessage.error("发送数据失败: " + error);
					}
				};

				const handleSelect = async (index) => {
					console.log('选中菜单项:', index);
					currentMenu.value = index;
					if (!isConnected.value) return;
					if (index.includes('_', 6)) {
						await refreshSubboardRows();
					} else if (index.startsWith('Board_')) {
						await refreshMainboardRows();
					}
				};

				const getMenuConfig = async () => {
					try {
						// 固定生成1个主板和39个分区控制器的菜单
						const config = {};
						
						// 仓内主机不在侧边栏显示，连接后由 currentMenu 默认展示主板表格
						// config[`Board_${tempMainboardId.value}`] = `仓内主机${tempMainboardId.value}`;
						
						// 添加39个分区控制器菜单项
						for (let i = 1; i <= 39; i++) {  // 1-39的分区控制器
							config[`Board_${tempMainboardId.value}_${i}`] = `分区控制器${i}号`;
						}
						
						menuItems.value = config;
						
						// 如果当前没有选中菜单，默认选中主板
						if (currentMenu.value === 'default') {
							currentMenu.value = `Board_${tempMainboardId.value}`;
						}
						
					} catch (error) {
						console.error('获取菜单配置失败:', error);
						ElMessage.error('获取菜单配置失败');
					}
				};

				const startMenuPolling = () => {
					getMenuConfig();
					if (menuPollingInterval) return;
					menuPollingInterval = setInterval(getMenuConfig, 1000);
				};

				const stopMenuPolling = () => {
					if (menuPollingInterval) {
						clearInterval(menuPollingInterval);
						menuPollingInterval = null;
					}
				};

				searchSerialPorts();
				startMenuPolling();

				// 添加计算属性
				const selectedMainboardId = Vue.computed(() => {
					if (!currentMenu.value) return null;
					// 从菜单项中提取主板ID
					const match = currentMenu.value.match(/Board_(\d+)/);
					return match ? parseInt(match[1]) : null;
				});

				const selectedSubboardId = Vue.computed(() => {
					if (!currentMenu.value) return null;
					// 从"子板X"格式中提取子板ID
					const match = currentMenu.value.match(/Board_\d+_(\d+)/);
					return match ? parseInt(match[1]) : null;
				});

				const showMainboardData = Vue.computed(() => {
					return selectedMainboardId.value !== null && 
						   receivedData.value[selectedMainboardId.value] &&
						   receivedData.value[selectedMainboardId.value][3];
				});

				const showSubboardData = Vue.computed(() => {
					return selectedMainboardId.value !== null && 
						   selectedSubboardId.value !== null &&
						   receivedData.value[selectedMainboardId.value] &&
						   receivedData.value[selectedMainboardId.value][2] &&
						   receivedData.value[selectedMainboardId.value][2][selectedSubboardId.value];
				});

				const mainboardTableData = Vue.computed(() => {
					return Array.from({length: 8}, (_, i) => ({
						name: `继电器 ${i + 1}`,
						control: false,  // 控制开关状态
						status: false    // 实际状态
					}));
				});

				const subboardTableData = Vue.computed(() => {
					return Array.from({length: 2}, (_, i) => ({
						name: `传感器 ${i + 1}`,
						control: false,  // 制开关状态
						status: false    // 实际状态
					}));
				});

				// 加控制处理函
				const handleMainboardControl = (index) => {
					const row = mainboardTableData.value[index];
					console.log(`主板继电器 ${index + 1} 控制状态: ${row.control}`);
					// 这里可以添加发送控制命令的逻辑
				};

				const handleSubboardControl = (index) => {
					const row = subboardTableData.value[index];
					console.log(`子板传感器 ${index + 1} 制状态: ${row.control}`);
					// 这里可以添加发送控制命令的逻辑
				};

				// 添加触发条件的编号范围常
				const TRIGGER_RANGES = {
					LEVEL1: { start: 0, end: 31 },      // 1级控制（网页）
					DETECTOR: { start: 100, end: 299 },  // 探测器触发
					SUBBOARD: { start: 300, end: 419 }   // 子板触发（每个子板3个，40个子板）
				};

				// 获取子板的触发件编范围
				const getSubboardTriggerRange = (subboardId) => {
					const baseIndex = TRIGGER_RANGES.SUBBOARD.start;
					const start = baseIndex + (subboardId - 1) * 3;  // 每个子板占3个编号
					return {
						start,
						end: start + 2  // 3个编号：start, start+1, start+2
					};
				};

				// 修改算在线设备的逻辑
				const onlineDetectors = Vue.computed(() => {
					// 返回所有可能的探测器ID (1-200)
					return Array.from({ length: 200 }, (_, i) => i + 1);
				});

				const onlineSubboards = Vue.computed(() => {
					// 返回所有可能的子板ID (1-39)
					return Array.from({ length: 39 }, (_, i) => i + 1);
				});

				// 修改计算属性，获取触发条件
				const availableTriggers = Vue.computed(() => {
					const triggers = {
						mainboard: [],  // 格式: [{id: 32, name: '主板1输入1号'}, ...]
						detectors: [],  // 格式: [{id: 101, name: '探测器1号'}, ...]
						subboards: []   // 格式: [{id: 300, name: '子板1输入1号'}, ...]
					};

					// 主板输入触发（固定8个输入）
					triggers.mainboard = Array.from({ length: 8 }, (_, i) => ({
						id: i + 32,
						name: `主板${selectedMainboardId.value}输入${i + 1}号`
					}));

					// 探测器触发（显示有200个探测器）
					triggers.detectors = Array.from({ length: 200 }, (_, i) => ({
						id: i + 100,
						name: `探测器${i + 1}号`
					}));

					// 子板触发（显示所有40个子板的3个输入）
					for (let id = 1; id <= 40; id++) {
						const baseId = 300 + (id - 1) * 3;
						for (let i = 0; i < 3; i++) {
							triggers.subboards.push({
								id: baseId + i,
								name: `子板${id}输入${i + 1}号`
							});
						}
					}

					return triggers;
				});

				// 修改处理添加钮击函数
				const handleAddTrigger = async (row, type) => {
					await api.log_action(`点击了添加触发条件按钮，类型: ${type}`);
					currentEditingRow.value = row;
					currentEditingType.value = type;
					
					// 重置所有选择
					selectedWebTriggers.value = [];
					selectedMainboardTriggers.value = [];
					selectedDetectorTriggers.value = [];
					selectedSubboardTriggers.value = [];
					
					// 根据类型显示不同触发条件选择
					switch(type) {
						case 'web':
							selectedWebTriggers.value = [...(row.web_triggers || [])];
							break;
						case 'level2':
							const level2Triggers = row.level2_triggers || [];
							selectedMainboardTriggers.value = level2Triggers.filter(id => id >= 32 && id <= 39);
							selectedDetectorTriggers.value = level2Triggers.filter(id => id >= 100 && id <= 299);
							selectedSubboardTriggers.value = level2Triggers.filter(id => id >= 300);
							break;
						case 'level3':
							const level3Triggers = row.level3_triggers || [];
							selectedMainboardTriggers.value = level3Triggers.filter(id => id >= 32 && id <= 39);
							selectedDetectorTriggers.value = level3Triggers.filter(id => id >= 100 && id <= 299);
							selectedSubboardTriggers.value = level3Triggers.filter(id => id >= 300);
							break;
					}
					
					triggerDialogVisible.value = true;
				};

				// 修改确认选函数
				const confirmTriggerSelection = async () => {
					try {
						await api.log_action("点击了触发条件选择对话框的确定按钮");
						if (currentEditingRow.value) {
							const config = {};

							switch(currentEditingType.value) {
								case 'web':
									config.web_triggers = selectedWebTriggers.value;
									// 保持其他触发条件不变
									config.level2_triggers = currentEditingRow.value.level2_triggers;
									config.level3_triggers = currentEditingRow.value.level3_triggers;
									config.threshold = currentEditingRow.value.threshold;
									break;
								case 'level2':
									config.level2_triggers = [
										...selectedMainboardTriggers.value,
										...selectedDetectorTriggers.value,
										...selectedSubboardTriggers.value
									];
									// 保持其他触发条件不变
									config.web_triggers = currentEditingRow.value.web_triggers;
									config.level3_triggers = currentEditingRow.value.level3_triggers;
									config.threshold = currentEditingRow.value.threshold;
									break;
								case 'level3':
									config.level3_triggers = [
										...selectedMainboardTriggers.value,
										...selectedDetectorTriggers.value,
										...selectedSubboardTriggers.value
									];
									// 保持其他触发件不变
									config.web_triggers = currentEditingRow.value.web_triggers;
									config.level2_triggers = currentEditingRow.value.level2_triggers;
									config.threshold = currentEditingRow.value.threshold;
									break;
							}

							// 更新配置（转为纯 JSON 对象，避免 pywebview 序列化失败）
							const plainConfig = JSON.parse(JSON.stringify(config));
							const result = await api.update_output_config(
								currentEditingRow.value.outputNo,
								plainConfig
							);

							if (result.status === 'success') {
								const outputNo = currentEditingRow.value.outputNo;
								const isSubboard = currentMenu.value.includes('_', 6);
								const cfg = {
									web_triggers: normalizeTriggerList(plainConfig.web_triggers),
									level2_triggers: normalizeTriggerList(plainConfig.level2_triggers),
									level3_triggers: normalizeTriggerList(plainConfig.level3_triggers),
									threshold: plainConfig.threshold ?? 99
								};
								// 立即更新表格显示（不依赖后端回读，避免 pywebview 序列化问题）
								applyRowToTable(outputNo, cfg, isSubboard);
								ElMessage.success('更新成功');
							} else {
								settingFailed.value = true;
								ElMessage.error('更新失败');
							}
						}
					} catch (error) {
						console.error('更新触发条件失败:', error);
						settingFailed.value = true;
						ElMessage.error('更新失败');
					} finally {
						triggerDialogVisible.value = false;
						// 清空选择状态
						selectedWebTriggers.value = [];
						selectedMainboardTriggers.value = [];
						selectedDetectorTriggers.value = [];
						selectedSubboardTriggers.value = [];
						currentEditingRow.value = null;
						currentEditingType.value = null;
					}
				};

				// 恢复原来的删除函数
				const handleDeleteTrigger = (row) => {
					currentDeletingRow.value = row;
					deleteDialogVisible.value = true;
				};

				const confirmDeleteTrigger = (triggerId) => {
					if (currentDeletingRow.value) {
						// 从triggers数组中除选中的触发条件
						const index = currentDeletingRow.value.triggers.indexOf(triggerId);
						if (index > -1) {
							currentDeletingRow.value.triggers.splice(index, 1);
							
							// 重新生成描述文本
							const description = currentDeletingRow.value.triggers.map(id => {
								if (id >= 32 && id <= 39) {
									return `主板输入${id-31}号`;
								} else if (id >= 100 && id <= 299) {
									return `探测器${id-100}号`;
								} else if (id >= 300) {
									const subboardId = Math.floor((id - 300) / 3) + 1;
									const inputNo = (id - 300) % 3 + 1;
									return `子板${subboardId}输入${inputNo}`;
								}
								return `触发条件${id}`;
							}).join(', ');
							
							currentDeletingRow.value.triggerDescription = description;
						}
					}
				};

				// 修改重置函数
				const handleReset = async (row) => {
					await api.log_action("点击了重置按钮");
					
					// 清空当前行的所有触发条件
					const config = {
						web_triggers: [],
						level2_triggers: [],
						level3_triggers: [],
						threshold: 99  // 重置阈值默认值
					};
					
					// 更新配置
					const result = await api.update_output_config(row.outputNo, config);
					
					if (result.status === 'success') {
						ElMessage.success('已重置触发条件');
						const isSubboard = currentMenu.value.includes('_', 6);
						applyRowToTable(row.outputNo, {
							web_triggers: [],
							level2_triggers: [],
							level3_triggers: [],
							threshold: 99
						}, isSubboard);
						if (isSubboard) {
							await refreshSubboardRows();
						} else {
							await refreshMainboardRows();
						}
					} else {
						settingFailed.value = true;
						ElMessage.error('重置失败');
					}
				};

				// 添加子板触发信号范围的计算属性
				const subboardTriggerRange = Vue.computed(() => {
					return {
						start: 303,  // 从303开始
						end: 419
					};
				});

				// 控制触发选择对话框显示的计算属性
				const showTriggerLists = Vue.computed(() => {
					if (!currentEditingType.value) return {};
					
					switch (currentEditingType.value) {
						case 'web':
							return {
								webTrigger: true,
								mainboardTrigger: false,
								detectorTrigger: false,
								subboardTrigger: false
							};
						case 'level2':
						case 'level3':
							return {
								webTrigger: false,
								mainboardTrigger: true,
								detectorTrigger: true,
								subboardTrigger: true
							};
						default:
							return {};
					}
				});

				// 添加一个定时输出函数
				const outputControlStatus = async () => {
					try {
						// 获取主板1的输出1号的控制配置
						const result = await api.get_output_status('1', 0);  // 0 表示第一个输出
						if (result.status === 'Success') {
							console.log('主板1输出1号触发条件:');
							console.log('一级触发:', result.level1);
							console.log('二级触发:', result.level2);
							console.log('三级触发:', result.level3);
							console.log('三级阈值:', result.threshold);
						}
					} catch (error) {
						console.error('获取输出状态失败:', error);
					}
				};

				// 在 setup 函数中添加定时器
				const startStatusPolling = () => {
					// 5秒输出一次状态
					setInterval(outputControlStatus, 5000);
				};

				// 修改更新主板ID的方法
				const updateMainboardId = async () => {
					try {
						if (!isConnected.value) {
							ElMessage.warning('请先连接串口');
							return;
						}

							await api.log_action("点击了设置主板ID按钮");
							
							// 构造命令字符串：ID 1 <tempMainboardId>
							const cmd = `ID 1 ${tempMainboardId.value}`;
							const data = [...cmd].map(c => c.charCodeAt(0)).concat([0x0D, 0x0A]);
							const result = await api.send_data(data);
							if (result.status === 'Success') {
								ElMessage.success('已发送设置ID命令');
								// 更新当前主板ID
								currentMainboardId.value = tempMainboardId.value;
							} else {
								settingFailed.value = true;
								ElMessage.error(result.message || '设置失败');
							}
						} catch (error) {
							console.error('设置主板ID失败:', error);
							settingFailed.value = true;
							ElMessage.error('设置主板ID失败');
						}
					};

				// 添加获数据的函数
				const updateOutputData = async () => {
					try {
						if (currentMenu.value.startsWith('Board_')) {
							const parts = currentMenu.value.split('_');
							if (parts.length === 2) {
								await refreshMainboardRows(parseInt(parts[1]));
							} else if (parts.length === 3) {
								await refreshSubboardRows(parseInt(parts[2]));
							}
						}
					} catch (error) {
						console.error('更新输出数据失败:', error);
					}
				};

				// 在setup函数中添加sendTriggerConfig方法
				const sendTriggerConfig = async () => {
					try {
						if (buttonCooldown.value > 0) {
							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
							return;
						}

						await api.log_action("点击了更新触发映射按钮");
						
						// 开始倒计时
						startCooldown();
						
						// 调用后更新trigger_map
						const result = await api.send_trigger_config();
						
						if (result.status === 'success') {
							ElMessage.success('触发映射已更新');
						} else {
							settingFailed.value = true;
							ElMessage.error(result.message || '更新失败');
						}
					} catch (error) {
						console.error('更新触发映射失败:', error);
						settingFailed.value = true;
						ElMessage.error('更新触发映射失败');
					}
				};

				// 修改查询方法
				const handleTriggerQuery = async () => {
					try {
						// 验证输入是否为数字
						const triggerId = parseInt(triggerInput.value);
						if (isNaN(triggerId)) {
							triggerOutput.value = '';
							return;
						}
						
						const result = await api.get_trigger_map_element(triggerId);
						if (result.status === 'success') {
							if (triggerId < 32) {
								// 网页触发
								triggerOutput.value = `输出: ${result.value.join(', ') || '无'}`;
							} else {
								// 二级和三级触发
								const level2 = result.value.level2.join(', ') || '无';
								const level3 = result.value.level3.join(', ') || '无';
								triggerOutput.value = `二级输出: ${level2}; 三级输出: ${level3}`;
							}
						} else {
							triggerOutput.value = '无效';
						}
					} catch (error) {
						console.error('获取触发输出失败:', error);
						triggerOutput.value = '错误';
					}
				};

				// 修改倒计时处理函数
				const startCooldown = () => {
					buttonCooldown.value = 1;  // 设置5秒冷却时间
					const timer = setInterval(() => {
						buttonCooldown.value--;
						if (buttonCooldown.value <= 0) {
							clearInterval(timer);
						}
					}, 1000);
				};

				// 修改writeToFlash函数
				const writeToFlash = async () => {
					try {
						if (buttonCooldown.value > 0) {
							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
							return;
						}

						await api.log_action("点击了写入Flash按钮");
						console.log("开始写入Flash");
						
						// 开始倒计时
						startCooldown();
						
						// 直接发送指令
						const cmd = "CMD0 0 0 0";
						const data = [...cmd].map(c => c.charCodeAt(0)).concat([0x0D, 0x0A]);
						const result = await api.send_data(data);
						const flashOk = result && result.status === 'Success';
						if (flashOk && !settingFailed.value) {
							ElMessage.success('参数设置成功');
							ElMessageBox.alert('参数设置成功', '提示', {
								type: 'success',
								confirmButtonText: '确定'
							}).catch(() => {});
						} else {
							if (!flashOk) {
								console.error("发送写入Flash命令失败:", result);
							}
							ElMessage.error('参数设置失败');
							ElMessageBox.alert('参数设置失败', '提示', {
								type: 'error',
								confirmButtonText: '确定'
							}).catch(() => {});
						}
						settingFailed.value = false;
					} catch (error) {
						console.error('写入Flash失败:', error);
						settingFailed.value = false;
						ElMessage.error('参数设置失败');
						ElMessageBox.alert('参数设置失败', '提示', {
							type: 'error',
							confirmButtonText: '确定'
						}).catch(() => {});
					}
				};

				// 修改clearAllConfig函数
				const clearAllConfig = async () => {
					try {
						if (buttonCooldown.value > 0) {
							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
							return;
						}

						await api.log_action("点击了清空配置按钮");
						console.log("开始清空配置");
						
						// 开始倒计时
						startCooldown();
						
						// 发送清空命令
						const cmd = "CMD4 0 0 0";
						const data = [...cmd].map(c => c.charCodeAt(0)).concat([0x0D, 0x0A]);
						const result = await api.send_data(data);
						
						if (result.status === 'Success') {
							// 清空所有配置
							// 1. 清空主板配置（1-8号输出）
							for (let i = 1; i <= 8; i++) {
								output_map.value[i] = {
									web_triggers: [],
									level2_triggers: [],
									level3_triggers: [],
									threshold: 99
								};
							}
							// 2. 清空子板配置（11-90号输出）
							for (let i = 11; i <= 90; i++) {
								output_map.value[i] = {
									web_triggers: [],
									level2_triggers: [],
									level3_triggers: [],
									threshold: 99
								};
							}
							
							// 3. 重置last_matrix
							await api.clear_all_config();
							
							ElMessage.success('已清空所有配置');
							
							// 刷新当前显示的数据
							if (currentMenu.value.startsWith('Board_')) {
								const parts = currentMenu.value.split('_');
								if (parts.length === 2) {
									// 主板面，刷新主板数据
									const data = await api.get_mainboard_data(parseInt(parts[1]));
									if (data && data.outputs) {
										data.outputs.forEach(output => {
											output_map.value[output.outputNo] = output;
										});
									}
								} else if (parts.length === 3) {
									// 子板页面，刷新子板数据
									const data = await api.get_subboard_data(parseInt(parts[2]));
									if (data && data.outputs) {
										data.outputs.forEach(output => {
											output_map.value[output.outputNo] = output;
										});
									}
								}
							}
						} else {
							console.error("发送清空配置命令失败:", result);
							ElMessage.error('发送清空配置命令失败');
						}
					} catch (error) {
						console.error('清空配置失败:', error);
						ElMessage.error('清空配置失败');
					}
				};

				// 修改阈值处理函数
				const handleThresholdChange = async (row, delta) => {
					try {
						// 计算新的阈值
						const newThreshold = Math.max(0, Math.min(99, row.threshold + delta));
						if (newThreshold === row.threshold) return;
						
						await api.log_action(`修改输出${row.outputNo}的阈值: ${row.threshold} -> ${newThreshold}`);
						
						// 更新本地数据
						row.threshold = newThreshold;
						
						// 更新output_map
						const config = {
							threshold: newThreshold
						};
						
						const result = await api.update_output_config(row.outputNo, config);
						if (result.status === 'success') {
							// 立即发送更新命令
							await sendTriggerConfig();
						} else {
							settingFailed.value = true;
							ElMessage.error(result.message || '更新失败');
						}
					} catch (error) {
						console.error('更新阈值失败:', error);
						settingFailed.value = true;
						ElMessage.error('更新阈值失败');
					}
				};

				// 显示阈值选择对话框
				const showThresholdDialog = (row) => {
					currentEditingThresholdRow.value = row;
					selectedThreshold.value = row.threshold;
					thresholdDialogVisible.value = true;
				};

				// 确认阈值修改
				const confirmThresholdChange = async () => {
					try {
						const row = currentEditingThresholdRow.value;
						if (!row) return;
						
						await api.log_action(`修改输出${row.outputNo}的阈值为${selectedThreshold.value}`);
						
						// 更新output_map
						const config = {
							threshold: selectedThreshold.value
						};
						
						// 先关闭弹窗
						thresholdDialogVisible.value = false;
						
						const result = await api.update_output_config(row.outputNo, config);
						if (result.status === 'success') {
							// 更新本地数据
							row.threshold = selectedThreshold.value;
							ElMessage.success(`已更新输出${row.outputNo}的阈值`);
							// 清空当前编辑行
							currentEditingThresholdRow.value = null;
						} else {
							settingFailed.value = true;
							ElMessage.error(result.message || '更新失败');
						}
					} catch (error) {
						console.error('更新阈值失败:', error);
						settingFailed.value = true;
						ElMessage.error('更新阈值失败');
					} finally {
						// 确保弹窗关闭和清理状态
						thresholdDialogVisible.value = false;
						currentEditingThresholdRow.value = null;
					}
				};

				// 添加重新加载函数
				const reloadBindings = async () => {
					try {
						if (buttonCooldown.value > 0) {
							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
							return;
						}

						await api.log_action("点击了重新加载按钮");
						console.log("开始重新加载绑定关系");
						
						// 开始倒计时
						startCooldown();
						
						// 发送CMD5命令
						const cmd = "CMD5 0 0 0";
						const data = [...cmd].map(c => c.charCodeAt(0)).concat([0x0D, 0x0A]);
						const result = await api.send_data(data);
						
						if (result.status === 'Success') {
							ElMessage.success('已发送重新加载命令');
						} else {
							console.error("发送重新加载命令失败:", result);
							ElMessage.error('发送重新加载命令失败');
						}
					} catch (error) {
						console.error('重新加载失败:', error);
						ElMessage.error('重新加载失败');
					}
				};

				const queryMainboardId = async () => {
					try {
						if (!isConnected.value) {
							ElMessage.warning('请先连接串口');
							return;
						}

						await api.log_action("点击了查询主板ID按钮");
						const result = await api.query_mainboard_id();
						
						if (result.status === 'success') {
							ElMessage.success('已发送查询命令');
							
							// 等待接收数据的处理会在receive_worker中进行
							// 当接收到类似"ID=5"的数据时，更新tempMainboardId的值
							// 这部分逻辑需要在receive_worker中实现
						} else {
							ElMessage.error(result.message || '查询失败');
						}
					} catch (error) {
						console.error('查询主板ID失败:', error);
						ElMessage.error('查询主板ID失败');
					}
				};

				const querySubboardId = async () => {
					try {
						if (!isConnected.value) {
							ElMessage.warning('请先连接串口');
							return;
						}

						await api.log_action("点击了查询子板ID按钮");
						// 发送查询子板ID命令：0x55 0x01 0x00 0x00
						const data = [0x55, 0x01, 0x00, 0x00];  // 修改第二个字节为0x01
						const result = await api.send_data(data);
						
						if (result.status === 'Success') {
							ElMessage.success('已发送查询命令');
						} else {
							ElMessage.error(result.message || '查询失败');
						}
					} catch (error) {
						console.error('查询子板ID失败:', error);
						ElMessage.error('查询子板ID失败');
					}
				};

				const updateSubboardId = async () => {
					try {
						if (!isConnected.value) {
							ElMessage.warning('请先连接串口');
							return;
						}

						await api.log_action("点击了设置子板ID按钮");
						// 发送设置子板ID命令：0x55 0x02 ID 0x00
						const data = [0x55, 0x02, tempSubboardId.value, 0x00];
						const result = await api.send_data(data);
						
						if (result.status === 'Success') {
							ElMessage.success('已发送设置命令');
						} else {
							settingFailed.value = true;
							ElMessage.error(result.message || '设置失败');
						}
					} catch (error) {
						console.error('设置子板ID失败:', error);
						settingFailed.value = true;
						ElMessage.error('设置子板ID失败');
					}
				};

				const showSubboardDialog = () => {
					subboardDialogVisible.value = true;
				};

				const restartSystem = async () => {
					try {
						if (buttonCooldown.value > 0) {
							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
							return;
						}

						await api.log_action("点击了重启系统按钮");
						
						// 开始倒计时
						startCooldown();
						
						// 发送重启命令，确保加上\r\n
						const cmd = "CMD9 0 0 0\r\n";  // 修改这里
						const data = [...cmd].map(c => c.charCodeAt(0));
						const result = await api.send_data(data);
						
						if (result.status === 'Success') {
							ElMessage.success('已发送重启命令');
						} else {
							ElMessage.error(result.message || '发送重启命令失败');
						}
					} catch (error) {
						console.error('发送重启命令失败:', error);
						ElMessage.error('发送重启命令失败');
					}
				};

				const openErrorLog = async () => {
					try {
						if (buttonCooldown.value > 0) {
							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
							return;
						}

						await api.log_action("点击了错误记录按钮");
						
						// 开始倒计时
						startCooldown();
						
						// 发送打开错误记录命令，确保加上\r\n
						const cmd = "CMD7 0 0 0\r\n";  // 修改这里
						const data = [...cmd].map(c => c.charCodeAt(0));
						const result = await api.send_data(data);
						
						if (result.status === 'Success') {
							ElMessage.success('已发送打开错误记录命令');
						} else {
							ElMessage.error(result.message || '发送打开错误记录命令失败');
						}
					} catch (error) {
						console.error('发送打开错误记录命令失败:', error);
						ElMessage.error('发送打开错误记录命令失败');
					}
				};

				const openSystemLog = async () => {
					try {
						if (buttonCooldown.value > 0) {
							ElMessage.warning(`请等待${buttonCooldown.value}秒后再试`);
							return;
						}

						await api.log_action("点击了系统日志按钮");
						
						// 开始倒计时
						startCooldown();
						
						// 发送打开系统日志命令，确保加上\r\n
						const cmd = "CMD8 0 0 0\r\n";  // 修改这里
						const data = [...cmd].map(c => c.charCodeAt(0));
						const result = await api.send_data(data);
						
						if (result.status === 'Success') {
							ElMessage.success('已发送打开系统日志命令');
						} else {
							ElMessage.error(result.message || '发送打开系统日志命令失败');
						}
					} catch (error) {
						console.error('发送打开系统日志命令失败:', error);
						ElMessage.error('发送打开系统日志命令失败');
					}
				};

				const generateFirmware = async () => {
					await api.log_action("点击了生成固件按钮");
					try {
						const result = await api.generate_firmware();
						if (result.status === 'Success') {
							ElMessage.success("固件生成成功");
						} else {
							ElMessage.error("生成固件失败: " + result.message);
						}
					} catch (error) {
						console.error("生成固件失败:", error);
						ElMessage.error("生成固件失败");
					}
				};

				const sendConfig = async () => {
					await api.log_action("点击了一键配置按钮");
					try {
						const result = await api.send_config();
						if (result.status === 'Success') {
							ElMessage.success("配置已发送");
						} else {
							ElMessage.error("发送配置失败: " + result.message);
						}
					} catch (error) {
						console.error("发送配置失败:", error);
						ElMessage.error("发送配置失败");
					}
				};


				// 添加新的数据属性（在其他 const 声明附近）
				const ipConfigText = Vue.ref('');
				let ipConfigTimer = null;

				// 添加处理设置IP的函数
				// const handleSetIp = async () => {
				// 	try {
				// 		await api.log_action("点击了设置IP按钮");
						
				// 		// 检查是否已连接
				// 		if (!isConnected.value) {
				// 			ElMessage.warning("请先连接串口");
				// 			return;
				// 		}
						
				// 		if (!ipConfigText.value.trim()) {
				// 			ElMessage.warning("请输入IP配置信息");
				// 			return;
				// 		}
						
				// 		// 验证输入格式
				// 		const regex = /^SetIp:\d+,\S+$/;
				// 		if (!regex.test(ipConfigText.value)) {
				// 			ElMessage.error("请输入正确的格式：SetIp:端口号,域名");
				// 			return;
				// 		}
						
				// 		// 先发送IP配置命令
				// 		const ipConfigData = [...ipConfigText.value].map(c => c.charCodeAt(0)).concat([0x0D, 0x0A]);
				// 		console.log("发送IP配置命令:", ipConfigText.value);
				// 		const ipResult = await api.send_data(ipConfigData);
				// 		if (ipResult.status !== 'Success') {
				// 			ElMessage.error('发送IP配置失败: ' + (ipResult.message || '未知错误'));
				// 			return;
				// 		}
						
				// 		// 显示处理中消息
				// 		ElMessage.info("IP配置已发送，3秒后发送确认命令...");
						
				// 		// 清除之前的定时器
				// 		if (ipConfigTimer) {
				// 			clearTimeout(ipConfigTimer);
				// 		}
						
				// 		// 设置3秒后的发送
				// 		ipConfigTimer = setTimeout(async () => {
				// 			try {
				// 				// 发送确认命令
				// 				const confirmData = "SetConfirm=1";
				// 				const data = [...confirmData].map(c => c.charCodeAt(0)).concat([0x0D, 0x0A]);
				// 				console.log("发送确认命令:", confirmData);
								
				// 				const result = await api.send_data(data);
				// 				if (result.status === 'Success') {
				// 					ElMessage.success('IP设置成功');
				// 				} else {
				// 					ElMessage.error('发送确认命令失败: ' + (result.message || '未知错误'));
				// 				}
				// 			} catch (error) {
				// 				console.error('发送确认命令失败:', error);
				// 				ElMessage.error('发送确认命令失败: ' + error.message);
				// 			}
				// 		}, 3000);
						
				// 	} catch (error) {
				// 		console.error('处理IP设置失败:', error);
				// 		ElMessage.error('处理失败: ' + error.message);
				// 	}
				// };

				// //直接判断输入框，是就发送
				// const handleSetIp = async () => {
				// 	console.log("=== 最简化版本 ===");
					
				// 	// 简单检查输入
				// 	if (!ipConfigText.value) {
				// 		console.log("输入为空");
				// 		return;
				// 	}
					
				// 	console.log("输入内容:", ipConfigText.value);
					
				// 	// 如果是特定格式，设置定时器
				// 	if (ipConfigText.value.trim() === "SetIp:2346,cn.bazhxf.com") {
				// 		console.log("格式匹配，设置3秒定时器");
						
				// 		// 最简单的定时器
				// 		setTimeout(() => {
				// 			console.log("3秒后，发送SetConfirm=1");
							
				// 			// 直接发送
				// 			const confirmData = "SetConfirm=1";
				// 			const data = [...confirmData].map(c => c.charCodeAt(0)).concat([0x0D, 0x0A]);
							
				// 			api.send_data(data).then(result => {
				// 				console.log("发送结果:", result);
				// 			});
				// 		}, 3000);
				// 	} else {
				// 		console.log("格式不匹配");
				// 	}
				// };
				
				// 替换原来的 handleSetIp 函数
				const handleSetIp = async () => {
					try {
						await api.log_action("点击了设置IP按钮");
						
						if (!isConnected.value) {
							ElMessage.warning("请先连接串口");
							return;
						}
						
						if (!ipConfigText.value.trim()) {
							ElMessage.warning("请输入IP配置信息");
							return;
						}
						
						// 验证输入格式
						const regex = /\d+,\S+$/;
						if (!regex.test(ipConfigText.value)) {
							ElMessage.error("按顺序输入端口，域名：端口号,域名");
							return;
						}
						//在ipConfigText.value前添加SetIp:
						//ipConfigText.value = `SetIp:${ipConfigText.value}`;
						
						// 调用后端API设置IP配置
						const result = await api.set_ip_config(`SetIp:${ipConfigText.value}`);
						
						if (result.status === 'success') {
							ElMessage.success(result.message);
						} else {
							settingFailed.value = true;
							ElMessage.error("设置失败: " + (result.message || '未知错误'));
						}
						
					} catch (error) {
						console.error('设置IP失败:', error);
						settingFailed.value = true;
						ElMessage.error('设置失败: ' + error.message);
					}
				};

				return {
					serialPorts,
					selectedPort,
					isConnected,
					receivedData,
					sendData,
					
					searchSerialPorts,
					connectMainboard,
					
					disconnectSerialPort,
					sendFrame,
					getBackendData,
					startDataPolling,
					sendText,
					sendTextData,
					handleSelect,
					menuItems,
					currentMenu,
					selectedMainboardId,
					selectedSubboardId,
					showMainboardData,
					showSubboardData,
					mainboardTableData,
					subboardTableData,
					handleMainboardControl,
					handleSubboardControl,
					mainboardRows,
					subboardRows,
					triggerDialogVisible,
					selectedMainboardTriggers,
					selectedDetectorTriggers,
					selectedSubboardTriggers,
					onlineDetectors,
					onlineSubboards,
					handleAddTrigger,
					confirmTriggerSelection,
					deleteDialogVisible,
					handleDeleteTrigger,
					confirmDeleteTrigger,
					handleReset,
					availableTriggers,
					selectedWebTriggers,
					mainboardIdInput,
					showTriggerLists,
					startStatusPolling,
					tempMainboardId,
					currentMainboardId,
					updateMainboardId,
					output_map,
					sendTriggerConfig,
					mapPosition,
					mapValue,
					triggerInput,
					triggerOutput,
					handleTriggerQuery,
					clearAllConfig,
					writeToFlash,
					buttonCooldown,
					handleThresholdChange,
					thresholdDialogVisible,
					selectedThreshold,
					showThresholdDialog,
					confirmThresholdChange,
					reloadBindings,
					queryMainboardId,
					subboardDialogVisible,
					tempSubboardId,
					showSubboardDialog,
					connectMainboard,
					querySubboardId,
					updateSubboardId,
					restartSystem,
					openErrorLog,
					openSystemLog,
					generateFirmware,
					sendConfig,

					ipConfigText,
                    handleSetIp,
				};
			}
		});

		window.vueApp = null;

		app.use(ElementPlus, {
			locale: ElementPlusLocaleZhCn
		});

		const vm = app.mount('#app');
		window.vueApp = vm;
		startStatusPolling();  // 启动状态轮询
		
	} else {
		console.log("启动失败");
	}
}, 500);