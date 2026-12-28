"""用内存里的 CAN 帧验证上位机，无需 PCAN、WebView 或现场数据。"""

import sys
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock, patch


# 导入 can_init 时隔离其 DLL 搜索、日志初始化和 data 目录创建。
fake_can = Mock(Message=SimpleNamespace)
fake_can.detect_available_configs.return_value = []
with (
    patch.object(sys, "path", [str(Path(__file__).resolve().parents[1]), *sys.path]),
    patch.dict(sys.modules, {
        "can": fake_can,
        "can.interfaces": fake_can.interfaces,
        "can.interfaces.pcan": fake_can.interfaces.pcan,
        "can.interfaces.pcan.pcan": fake_can.interfaces.pcan.pcan,
        "webview": Mock(),
        "logging": Mock(),
    }),
    patch("os.add_dll_directory", create=True),
    patch("os.makedirs"),
):
    sys.modules.pop("can_init", None)
    import can_init
    import data_storage


class MonitoringTests(unittest.TestCase):
    def setUp(self):
        self.now = Mock(return_value=1000.0)
        self.clock = Mock(return_value=100.0)
        for replacement in (
            patch.object(data_storage, "monotonic", self.clock),
            patch.object(can_init, "monotonic", self.clock),
            patch.object(data_storage, "time", SimpleNamespace(time=self.now)),
            patch.object(data_storage, "print", create=True),
            patch.object(can_init, "print", create=True),
        ):
            replacement.start()
            self.addCleanup(replacement.stop)

        # 跳过历史迁移、加载、退出回调和窗口启动。保留真实收帧和下发编码逻辑。
        self.store = data_storage.DataStorage()
        self.store._flush_history_to_file_locked = Mock()
        self.api = can_init.Can_Api.__new__(can_init.Can_Api)
        self.api.data_storage = self.store
        interface = can_init.CANInterface(data_storage=self.store)
        self.api.can_interface = interface
        interface.is_connected = True
        self.bus = interface.bus = Mock()

    def frame(self, kind, payload, device=0, host=1):
        self.store.update_data({
            "main_board_id": host,
            "sub_board_id": device,
            "frame_type": kind,
            "data": payload + [0] * (8 - len(payload)),
        })

    def board(self, *, host=1, faults=0, alarms=0, level=0, outputs=0, auto=0):
        self.frame(0x01, [1, 1, faults, alarms, level, outputs, 0, auto], host=host)

    def observed_board(self, **kwargs):
        self.board(**kwargs)
        self.clock.return_value += 1
        self.board(**kwargs)

    def summary(self):
        return self.api.get_all_hosts()["hostStatus"][0]

    def blocked(self, command, *args):
        result = self.api.send_host_control(1, command, *args)
        self.assertEqual(result["status"], "error", result)
        self.assertTrue(result["message"])
        self.bus.send.assert_not_called()

    def test_identical_adapters_selected_by_channel(self):
        self.api.can_interface.is_connected = False
        self.api.can_interface.bus = None
        channels = ["PCAN_USBBUS1", "PCAN_USBBUS2"]
        configs = [
            {"channel": ch, "interface": "pcan", "device_name": "PCAN USB"}
            for ch in channels
        ]
        with (
            patch.object(fake_can, "detect_available_configs", return_value=configs),
            patch.object(fake_can, "Bus") as open_bus,
        ):
            devices = self.api.search_serial_ports()["devices"]
            self.assertEqual([d["Channel"] for d in devices], channels)
            self.assertEqual(self.api.connect_serial_port("PCAN USB")["status"], "Error")
            open_bus.assert_not_called()
            result = self.api.connect_serial_port(channels[1])
            self.assertEqual(result["status"], "Connected")
            self.assertEqual(open_bus.call_args.kwargs["channel"], channels[1])
            status = self.api.get_connection_status()
            self.assertTrue(status["is_connected"])
            self.assertEqual(status["pcan_info"]["Channel"], channels[1])

    def test_receiver_failure_rolls_back_connection(self):
        interface = self.api.can_interface
        interface.is_connected = False
        interface.bus = None
        config = {"channel": "PCAN_USBBUS1", "interface": "pcan"}
        failure = {"status": "Error", "error": "接收线程启动失败"}
        with (
            patch.object(fake_can, "detect_available_configs", return_value=[config]),
            patch.object(fake_can, "Bus") as open_bus,
            patch.object(interface, "start_notifier", return_value=failure),
        ):
            result = self.api.connect_serial_port(config["channel"])
            self.assertEqual(result["status"], "Error")
            self.assertFalse(self.api.get_connection_status()["is_connected"])
            open_bus.return_value.shutdown.assert_called_once()
            self.assertIsNone(interface.bus)

    def test_board_counts_without_initial_event(self):
        # 后连接上位机时可能已错过故障初次发生的 0x10。
        self.board(faults=1)
        self.assertEqual(self.summary()["faultCount"], 1)
        self.assertNotEqual(self.summary()["status"], "正常")
        self.board(alarms=2, level=2)
        self.assertEqual(self.summary()["alertCount"], 2)
        self.assertNotEqual(self.summary()["status"], "正常")
        self.board(alarms=1, level=3)
        self.assertEqual(self.summary()["status"], "预警")
        self.board(alarms=1, level=3, outputs=0x04)
        self.assertEqual(self.summary()["status"], "火警")
        self.board(alarms=1, level=4)
        self.assertEqual(self.summary()["status"], "火警")
        self.board()
        self.assertEqual(self.summary()["status"], "正常")

    def test_detector_alarm_is_counted_once_across_status_and_events(self):
        self.board()
        self.frame(0x03, [20, 3], device=1)
        self.assertEqual(self.summary()["faultCount"], 1)
        self.frame(0x03, [20, 0, 0, 2], device=1)
        self.frame(0x05, [0, 0, 0, 0, 0, 1], device=1)
        self.assertEqual(self.summary()["alertCount"], 1)
        self.frame(0x10, [1, 2, 1, 2], device=2)
        self.board(alarms=1)
        self.assertEqual(self.summary()["alertCount"], 1)

    def test_partition_input_and_event_count_once(self):
        self.board()
        self.frame(0x02, [20, 0, 0, 1, 0, 0], device=1)
        self.assertEqual(self.summary()["status"], "火警")
        self.assertEqual(self.summary()["alertCount"], 1)
        self.assertEqual(len(self.api.get_host_data(1)["currentHostFaults"]), 1)
        self.frame(0x10, [33, 3, 3, 1], device=1)
        self.assertEqual(self.summary()["alertCount"], 1)
        detail = self.api.get_host_data(1)
        self.assertEqual(len(detail["currentHostFaults"]), 1)
        self.assertEqual(detail["selectedHostInfo"]["problemCount"], 1)

    def test_late_connect_after_zone_released_but_fire_still_latched(self):
        self.board(outputs=0x04)
        self.frame(0x02, [20, 0, 0, 0, 0, 0], device=1)
        self.assertEqual(self.summary()["status"], "火警")
        self.assertEqual(self.summary()["alertCount"], 1)
        self.assertIn("主板火警", self.api.get_host_data(1)["currentHostFaults"][0]["description"])
        self.frame(0x02, [20, 0, 0, 0, 0, 1], device=1)
        self.assertEqual(self.summary()["alertCount"], 1)
        self.assertEqual(len(self.api.get_host_data(1)["currentHostFaults"]), 1)

    def test_control_frame_cannot_create_host_or_subboard(self):
        msg = SimpleNamespace(
            arbitration_id=0x0201F500, is_error_frame=False, is_remote_frame=False,
            is_extended_id=True, dlc=8, data=[2, 0, 0, 0, 0, 0, 0, 0],
        )
        self.api.can_interface.on_can_msg(msg)
        self.assertEqual(self.api.get_all_hosts()["hostStatus"], [])
        self.assertEqual(self.store.get_all_subboard_status(), [])

    def test_receiver_error_immediately_invalidates_readings(self):
        self.board()
        self.frame(0x04, [31, 1, 65], device=1)
        self.api.can_interface.notifier = Mock(exception=OSError("模拟接收失败"))
        self.assertFalse(self.api.get_connection_status()["is_connected"])
        self.assertEqual(self.summary()["status"], "离线")
        self.assertEqual(self.api.get_host_data(1)["detectors"][0]["temperature"], "—")
        self.blocked("reset")

    def test_already_active_group_cannot_be_started_again(self):
        self.observed_board(outputs=0x18)
        self.blocked("fire_on")

    def test_device_traffic_does_not_refresh_board_status(self):
        self.board(auto=1, outputs=0x18)
        self.now.return_value += 11
        self.frame(0x03, [20], device=1)
        detail = self.api.get_host_data(1)
        info = detail["selectedHostInfo"]
        self.assertEqual(info["hostId"], 1)
        self.assertFalse(info["hasBoardStatus"])
        self.assertIsNone(info["onlineSensors"])
        self.assertIsNone(detail["isAutoMode"])
        self.assertEqual(detail["outputsStatus"], [])
        self.assertEqual(detail["fireStatus"], "未知")
        self.blocked("manual")

    def test_missing_or_expired_measurements_are_not_zero(self):
        self.board()
        self.frame(0x03, [20], device=1)
        self.frame(0x02, [20, 1, 0], device=1)
        self.assertEqual(self.api.get_host_data(1)["detectors"][0]["temperature"], "—")
        self.frame(0x04, [31, 1, 65, 0, 0, 0, 0], device=1)
        self.assertEqual(self.api.get_host_data(1)["detectors"][0]["temperature"], "25℃")
        self.now.return_value += 11
        self.board()
        self.frame(0x03, [20], device=1)
        detail = self.api.get_host_data(1)
        sensor = detail["detectors"][0]
        self.assertTrue(sensor["isOnline"])
        self.assertFalse(sensor["hasValues"])
        for field in ("temperature", "co", "smoke", "voc", "hydrogen"):
            self.assertEqual(sensor[field], "—")
        zone = detail["subboards"][0]
        self.assertFalse(zone["isOnline"])
        self.assertEqual(zone["inputs"], [])
        self.assertEqual(zone["outputs"], [])

    def test_disconnected_and_unseen_boards_cannot_be_controlled(self):
        self.blocked("fire_on")
        self.board()
        self.frame(0x04, [31, 1, 65], device=1)
        self.api.can_interface.is_connected = False
        self.blocked("fire_on")
        self.store.mark_all_boards_offline()
        self.api.can_interface.is_connected = True
        self.assertEqual(self.summary()["status"], "离线")
        self.blocked("fire_on")
        self.frame(0x03, [20], device=1)
        self.blocked("fire_on")
        self.assertFalse(self.api.get_host_data(1)["detectors"][0]["hasValues"])

    def test_explicit_offline_events_invalidate_readings_immediately(self):
        self.board()
        self.frame(0x04, [31, 1, 65], device=41)
        self.frame(0x02, [20, 1, 0], device=1)
        self.frame(0x10, [41, 41, 41, 4], device=4)  # 主电故障
        self.frame(0x10, [1, 41, 41, 4], device=4)   # 同编号探测器离线
        self.frame(0x10, [2, 1, 1, 4], device=4)
        detail = self.api.get_host_data(1)
        self.assertFalse(detail["detectors"][0]["isOnline"])
        self.assertFalse(detail["subboards"][0]["isOnline"])
        self.assertEqual(detail["detectors"][0]["temperature"], "—")
        self.assertEqual(detail["subboards"][0]["outputs"], [])
        self.assertEqual(len(self.store.get_active_faults_list(1)), 3)

    def test_second_host_disables_commands_and_preserves_identity(self):
        self.board()
        self.board(host=2, auto=1)
        for command in ("auto", "fire_on", "fire_off", "reset"):
            self.blocked(command)
        info = self.api.get_host_data(2)["selectedHostInfo"]
        self.assertEqual(info["hostId"], 2)
        self.assertTrue(info["controlBlockedReason"])
        self.now.return_value += 11
        self.board()
        self.blocked("fire_on")  # 第二台超时并不能证明总线已隔离。

    def test_auto_mode_or_channel_target_prevents_fire_commands(self):
        self.observed_board(auto=1)
        self.blocked("fire_on")
        self.blocked("fire_off")
        self.board(auto=0)
        self.blocked("fire_on", 1)
        self.blocked("fire_on", 0, 1)

    def test_mode_change_waits_for_readback(self):
        self.observed_board(auto=1)
        self.assertEqual(self.api.send_host_control(1, "manual")["status"], "success")
        self.bus.send.assert_called_once()
        self.assertTrue(self.api.get_host_data(1)["isAutoMode"])
        self.assertEqual(self.api.get_history(1), [])
        self.clock.return_value += 1
        self.board(auto=0)
        self.assertFalse(self.api.get_host_data(1)["isAutoMode"])

    def test_fire_command_does_not_create_fake_state_or_history(self):
        self.observed_board(outputs=0x03)  # 低两位并非灭火继电器。
        self.assertEqual(self.api.send_host_control(1, "fire_on")["status"], "success")
        self.bus.send.assert_called_once()
        message = self.bus.send.call_args.args[0]
        self.assertEqual(message.arbitration_id, 0x0201F500)
        self.assertEqual(list(message.data), [2] + [0] * 7)
        self.assertEqual(self.api.get_host_data(1)["fireStatus"], "关闭")
        self.assertEqual(self.api.get_history(1), [])
        self.frame(0x10, [3, 1, 0, 3], device=3)
        self.assertEqual(len(self.api.get_history(1)), 1)
        self.clock.return_value += 1
        self.board(outputs=0x18)
        self.assertEqual(self.api.get_host_data(1)["fireStatus"], "开启")

    def test_disagreeing_relay_bits_block_start_but_allow_stop(self):
        for bits in (0x08, 0x10):
            self.observed_board(outputs=bits)
            self.assertEqual(self.api.get_host_data(1)["fireStatus"], "不一致")
            self.blocked("fire_on")
        self.assertEqual(self.api.send_host_control(1, "fire_off")["status"], "success")
        self.bus.send.assert_called_once()


if __name__ == "__main__":
    unittest.main()
