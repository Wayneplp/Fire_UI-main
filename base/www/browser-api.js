// 浏览器 file:// 调试用：模拟 window.pywebview.api，形状对齐 can_init.Can_Api
(function () {
	"use strict";

	var connected = false;
	var pcanInfo = {
		Device_name: "PEAK-System PCAN USB (mock)",
		Channel: "PCAN_USBBUS1",
		Interface: "pcan",
	};

	// 内存态：模拟自动/手动，便于控制面板联调
	var mockAutoModeByHost = { 1: true, 2: false };
	var mockHistoryByHost = {
		1: [
			{
				time: Date.now() / 1000 - 60,
				type: 3,
				id: 1,
				param0: 2,
				param1: 6,
				level: "info",
				message: "自动模式",
				raw: [2, 6, 1, 3, 0, 0, 0, 0],
			},
		],
		2: [],
	};

	function bool8(pattern) {
		return pattern.map(function (x) {
			return !!x;
		});
	}

	function hostRow(id, status, opts) {
		opts = opts || {};
		return {
			hostname: "主机" + id,
			zhujiid: id,
			sensorCount: opts.sensorCount != null ? opts.sensorCount : 2,
			faultCount: opts.faultCount != null ? opts.faultCount : 0,
			alertCount: opts.alertCount != null ? opts.alertCount : 0,
			alertLevel: opts.alertLevel != null ? opts.alertLevel : 0,
			inputs: bool8([0, 1, 0, 0, 0, 0, 0, 0]),
			outputs: bool8([1, 0, 0, 0, 0, 0, 0, 0]),
			is_auto_mode: mockAutoModeByHost[id] !== false,
			status: status,
		};
	}

	window.pywebview = {
		api: {
			search_serial_ports: async function () {
				console.log("浏览器模式：search_serial_ports");
				return Object.assign({}, pcanInfo);
			},

			connect_serial_port: async function (port_name) {
				console.log("浏览器模式：connect_serial_port", port_name);
				connected = true;
				return {
					status: "Connected",
					pcan_info: Object.assign({}, pcanInfo),
					is_connected: true,
					error: null,
				};
			},

			disconnect_serial_port: async function () {
				console.log("浏览器模式：disconnect_serial_port");
				connected = false;
				return {
					status: "Disconnected",
					is_connected: false,
					current_port: null,
				};
			},

			get_connection_status: async function () {
				return {
					is_connected: connected,
					pcan_info: connected ? Object.assign({}, pcanInfo) : {},
				};
			},

			get_all_hosts: async function () {
				// 曾接入主机始终返回；未连接时标离线并进故障栏
				var hostStatus = connected
					? [
							hostRow(1, "正常", {
								sensorCount: 2,
								faultCount: 0,
								alertCount: 0,
								alertLevel: 0,
							}),
							hostRow(2, "异常", {
								sensorCount: 1,
								faultCount: 1,
								alertCount: 0,
								alertLevel: 0,
							}),
						]
					: [
							hostRow(1, "离线", {
								sensorCount: 2,
								faultCount: 1,
								alertCount: 0,
								alertLevel: 0,
							}),
							hostRow(2, "离线", {
								sensorCount: 1,
								faultCount: 2,
								alertCount: 0,
								alertLevel: 0,
							}),
						];
				var hostProblems = [];
				hostStatus.forEach(function (h) {
					if (h.status === "离线") {
						hostProblems.push(
							Object.assign({}, h, {
								problem: "主板离线",
								severity: "fault",
							})
						);
					} else if (h.faultCount > 0 || h.alertCount > 0 || h.alertLevel > 0) {
						hostProblems.push(
							Object.assign({}, h, {
								problem: "出现" + h.faultCount + "个故障",
								severity: "fault",
							})
						);
					}
				});
				return { hostStatus: hostStatus, hostProblems: hostProblems };
			},

			get_host_data: async function (hid) {
				hid = Number(hid);
				if (!Number.isFinite(hid)) {
					return {};
				}
				var isAuto = mockAutoModeByHost[hid] !== false;
				var offline = !connected;
				var faults =
					hid === 2
						? [{ name: "故障", description: "探测器1号离线" }]
						: [];
				if (offline) {
					faults = [{ name: "故障", description: "主板离线" }].concat(faults);
				}
				return {
					selectedHostInfo: {
						onlineSensors: offline ? 0 : 2,
						problemCount: faults.length,
						alertLevel: 0,
					},
					detectors: [
						{
							hostname: "主机" + hid,
							zhujiid: hid,
							detectorId: "1",
							signalStrength: 10,
							faultStatus: 0,
							alarmLevel: 0,
							coAlarmLevel: 0,
							smokeAlarmLevel: 0,
							tempAlarmLevel: 0,
							vocAlarmLevel: 0,
							hydrogenAlarmLevel: 0,
							sensorEnable: 1,
							vocEnable: 1,
							temperature: "25℃",
							co: "0.1ppm",
							smoke: "0.002dbm",
							voc: "30ppm",
							hydrogen: "0ppm",
							tempRiseAlarm: 0,
							tempExceedAlarm: 0,
							smokeDetected: 0,
							smokeExceedAlarm: 0,
							coRiseAlarm: 0,
							coExceedAlarm: 0,
							h2RiseAlarm: 0,
							h2ExceedAlarm: 0,
							vocRiseAlarm: 0,
							vocExceedAlarm: 0,
							name: "探测器1",
							signal: "10",
						},
					],
					subboards: [
						{
							hostname: "主机" + hid,
							zhujiid: hid,
							subboardId: "1",
							signalStrength: 80,
							outputs: [true, false],
							inputs: [true, false, true],
							id: "分区控制器1",
							signal: "80",
						},
					],
					currentHostFaults: faults,
					outputsStatus: bool8([1, 0, 0, 0, 0, 0, 0, 0]),
					isAutoMode: isAuto,
					inputsStatus: bool8([0, 1, 0, 0, 0, 0, 0, 0]),
				};
			},

			send_host_control: async function (hostid, command, param1, param2) {
				console.log("浏览器模式：send_host_control", {
					hostid: hostid,
					command: command,
					param1: param1,
					param2: param2,
				});
				hostid = Number(hostid);
				command = String(command || "").toLowerCase();
				if (command === "auto") {
					mockAutoModeByHost[hostid] = true;
				} else if (command === "manual") {
					mockAutoModeByHost[hostid] = false;
				}
				if (
					command === "auto" ||
					command === "manual" ||
					command === "fire_on" ||
					command === "fire_off"
				) {
					if (!mockHistoryByHost[hostid]) {
						mockHistoryByHost[hostid] = [];
					}
					var msg =
						command === "auto"
							? "自动模式"
							: command === "manual"
								? "手动模式"
								: command === "fire_on"
									? "灭火器开启"
									: "灭火器关闭";
					mockHistoryByHost[hostid].push({
						time: Date.now() / 1000,
						type: 3,
						id: command === "auto" ? 1 : 0,
						param0: command.indexOf("fire") === 0 ? 3 : 2,
						param1: command === "fire_on" ? 1 : command === "fire_off" ? 0 : 6,
						level: "info",
						message: msg,
						raw: [0, 0, 0, 3, 0, 0, 0, 0],
					});
				}
				return { status: "success" };
			},

			get_history: async function (main_board_id, limit) {
				limit = limit || 50;
				var list = mockHistoryByHost[Number(main_board_id)] || [];
				return list.slice(-limit);
			},

			load_history_file: async function (main_board_id, limit) {
				return window.pywebview.api.get_history(main_board_id, limit || 200);
			},

			save_history_file: async function (main_board_id, records) {
				mockHistoryByHost[Number(main_board_id)] = Array.isArray(records)
					? records.slice()
					: [];
				return { status: "success" };
			},

			save_notes: async function (title, content) {
				window.__mockNotes = { title: title || "", content: content || "" };
				return { status: "success" };
			},

			get_notes: async function () {
				return window.__mockNotes || { title: "", content: "" };
			},

			get_latest_frame: async function () {
				if (!connected) {
					return { has_frame: false, frame: null };
				}
				return {
					has_frame: true,
					frame: {
						frame_type: 1,
						main_board_id: 1,
						sub_board_id: 0,
						data: [2, 1, 0, 0, 0, 1, 2, 1],
					},
				};
			},
		},
	};

	console.log("browser-api.js：已注入 mock pywebview.api（形状对齐 Can_Api）");
})();
