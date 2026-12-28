"""在模拟总线和可控时钟下验证控制确认、互锁与主板回读。"""

import unittest
from concurrent.futures import ThreadPoolExecutor
from threading import Barrier

if __package__:
    from . import test_monitoring as fixture
else:
    import test_monitoring as fixture


class ControlStateTests(unittest.TestCase):
    def setUp(self):
        self.env = fixture.MonitoringTests()
        self.addCleanup(self.env.doCleanups)
        self.env.setUp()
        self.api = self.env.api
        self.bus = self.env.bus

    def advance(self, seconds):
        self.env.clock.return_value += seconds
        self.env.now.return_value += seconds

    def status(self, after=1, *, auto=0, outputs=0, host=1):
        self.advance(after)
        self.env.frame(0x01, [0, 0, 0, 0, 0, outputs, 0, auto], host=host)

    def ready(self, **fields):
        self.status(0, **fields)
        self.status(1, **fields)
        self.assertFalse(self.info()["controlBlockedReason"])

    def info(self):
        return self.api.get_host_data(1)["selectedHostInfo"]

    def request(self, action, *, blocked=False, revision=None):
        if revision is None:
            revision = self.info()["controlRevision"]
        before = self.bus.send.call_count
        result = self.api.send_host_control(1, action, 0, 0, revision)
        self.assertEqual(result["status"], "error" if blocked else "success", result)
        self.assertEqual(self.bus.send.call_count, before + (0 if blocked else 1))

    def test_control_needs_two_separated_board_reports(self):
        self.status(0)
        self.request("reset", blocked=True)
        self.status(0.5)
        self.request("fire_on", blocked=True)
        self.status(0.5)
        confirmed = self.info()["controlRevision"]
        self.status()  # 同内容的普通周期不作废确认。
        self.request("auto", revision=confirmed)

    def test_changed_fire_indicator_invalidates_confirmation(self):
        self.ready()
        original = self.info()["controlRevision"]
        self.status(outputs=0x04)
        self.request("reset", revision=original, blocked=True)
        self.request("reset")

    def test_concurrent_submissions_transmit_once(self):
        self.ready()
        revision = self.info()["controlRevision"]
        both_ready = Barrier(2, timeout=5)

        def submit():
            both_ready.wait()
            return self.api.send_host_control(1, "fire_on", 0, 0, revision)["status"]

        with ThreadPoolExecutor(max_workers=2) as pool:
            results = [pool.submit(submit) for _ in range(2)]
            self.assertCountEqual([f.result(timeout=5) for f in results], ["success", "error"])
        self.bus.send.assert_called_once()
        self.assertEqual(self.info()["controlPending"], "fire_on")

    def test_only_new_status_after_send_can_confirm_mode(self):
        self.ready()
        self.request("auto")
        sent = self.env.clock.return_value
        self.advance(0.5)
        # 模拟接收线程已收帧，等发送锁释放才进入存储层。
        old = {"frame_type": 1, "main_board_id": 1, "sub_board_id": 0,
               "data": [0, 0, 0, 0, 0, 0, 0, 1]}
        for received in (sent - 0.1, sent):
            self.api.can_interface.process_parsed_frame(old, received_at=received)
            self.assertEqual(self.info()["controlPending"], "auto")
        self.env.frame(0x10, [2, 6, 1, 3], device=3)
        self.assertEqual(self.info()["controlPending"], "auto")
        self.request("reset", blocked=True)
        self.status(auto=1)
        self.assertIsNone(self.info()["controlPending"])
        self.assertIn("自动", self.info()["controlFeedback"])

    def test_late_matching_report_does_not_confirm_expired_command(self):
        self.ready()
        self.request("auto")
        self.status(9)
        self.assertEqual(self.info()["controlPending"], "auto")
        # 期间没有页面轮询，恰在十秒期限收到目标状态。
        self.status(1, auto=1)
        self.assertIsNone(self.info()["controlPending"])
        self.assertNotIn("主板回读", self.info()["controlFeedback"])
        self.assertIn("尚未确认", self.info()["controlFeedback"])
        self.assertTrue(self.api.get_host_data(1)["isAutoMode"])
        self.status(1, auto=1)
        self.assertIn("尚未确认", self.info()["controlFeedback"])
        self.request("manual")
        self.assertNotIn("尚未确认", self.info()["controlFeedback"])

    def test_timeout_uses_monotonic_clock_and_keeps_start_risk(self):
        self.ready()
        self.request("fire_on")
        self.env.clock.return_value += 10
        info = self.info()
        self.assertIsNone(info["controlPending"])
        self.assertIn("未确认", info["controlFeedback"])
        self.request("fire_on", blocked=True)
        self.request("auto", blocked=True)
        self.request("fire_off")

    def test_reconnection_invalidates_old_confirmation(self):
        self.ready()
        old = self.info()["controlRevision"]
        self.api.disconnect_serial_port()
        self.assertTrue(self.info()["controlBlockedReason"])
        self.api.can_interface.is_connected = True
        self.api.can_interface.bus = self.bus
        self.status()
        self.request("fire_on", blocked=True)
        self.status()
        self.request("fire_on", revision=old, blocked=True)
        self.request("fire_on")

    def test_new_session_cannot_confirm_outstanding_start(self):
        self.ready()
        self.request("fire_on")
        self.env.store.mark_all_boards_offline()
        self.status(outputs=0x18)
        self.status(outputs=0x18)
        self.assertIsNone(self.info()["controlPending"])
        self.assertNotIn("主板回读", self.info()["controlFeedback"])
        self.status(outputs=0)
        self.request("auto", blocked=True)
        self.request("fire_off")

    def test_physical_stop_blocks_activation_and_auto(self):
        self.ready()
        for key in (3, 5):
            with self.subTest(key=key):
                self.env.frame(0x10, [2, key, 0, 3], device=3)
                self.request("fire_on", blocked=True)
                self.request("auto", blocked=True)
                self.assertFalse(self.info()["controlReasons"]["fire_off"])
                # 手报会清除主板的急启、急停标志。
                self.env.frame(0x10, [2, 1, 0, 3], device=3)
                self.assertFalse(self.info()["controlReasons"]["fire_on"])

    def test_physical_start_blocks_duplicate_and_warns_on_close(self):
        self.ready()
        for key in (2, 4):
            with self.subTest(key=key):
                self.env.frame(0x10, [2, key, 0, 3], device=3)
                self.request("fire_on", blocked=True)
                self.status(outputs=0x18)
                self.assertIn("急启", self.info()["controlFeedback"])
                self.request("fire_off")
                self.status(outputs=0x18)
                self.assertEqual(self.info()["controlPending"], "fire_off")
                self.status(outputs=0)
                self.env.frame(0x10, [2, 1, 0, 3], device=3)
                self.assertFalse(self.info()["controlReasons"]["fire_on"])

    def test_cancel_start_before_output_changes(self):
        self.ready()
        self.request("fire_on")
        for action in ("fire_on", "reset", "auto"):
            self.request(action, blocked=True)
        self.request("fire_off")
        self.assertEqual([c.args[0].data[0] for c in self.bus.send.call_args_list], [2, 3])
        self.status(0.25)
        self.assertEqual(self.info()["controlPending"], "fire_off")
        self.status(0.75)
        self.assertIsNone(self.info()["controlPending"])
        self.request("auto")

    def test_physical_stop_and_failed_cancel_do_not_clear_remote_request(self):
        self.ready()
        self.request("fire_on")
        self.env.frame(0x10, [2, 3, 0, 3], device=3)
        self.assertIn("急停", self.info()["controlFeedback"])
        self.assertFalse(self.info()["controlReasons"]["fire_off"])
        self.bus.send.assert_called_once()  # 急停事件本身不应触发自动发帧。
        self.bus.send.side_effect = OSError("撤销发送失败")
        result = self.api.send_host_control(1, "fire_off", 0, 0, self.info()["controlRevision"])
        self.assertEqual(result["status"], "error")
        self.assertEqual(self.bus.send.call_count, 2)
        self.assertEqual(self.info()["controlPending"], "fire_on")
        self.bus.send.side_effect = None
        self.request("fire_off")
        self.status()
        self.assertIsNone(self.info()["controlPending"])
        self.request("auto", blocked=True)  # 关闭输出不能解除实体急停。

    def test_late_close_does_not_clear_start_risk(self):
        self.ready()
        self.request("fire_on")
        self.status(outputs=0x18)
        self.request("fire_off")
        self.status(9, outputs=0x18)
        self.advance(1)
        self.assertIsNone(self.info()["controlPending"])
        self.assertIn("未确认", self.info()["controlFeedback"])
        self.status(outputs=0)
        self.request("auto", blocked=True)
        self.request("fire_on", blocked=True)
        self.assertEqual(self.bus.send.call_count, 2)
        self.request("fire_off")
        self.status()
        self.request("auto")

    def test_confirmed_start_requires_remote_cancel_and_both_outputs_off(self):
        self.ready()
        self.request("fire_on")
        self.status(outputs=0x18)
        self.assertIsNone(self.info()["controlPending"])
        self.request("auto", blocked=True)
        self.status(outputs=0)  # 单独的关闭读数不能证明撤销过远程请求。
        self.request("auto", blocked=True)
        self.status(outputs=0x18)
        self.request("fire_off")
        self.status(outputs=0x08)
        self.assertEqual(self.info()["controlPending"], "fire_off")
        self.request("auto", blocked=True)
        self.status(outputs=0)
        self.assertIsNone(self.info()["controlPending"])
        self.request("auto")

    def test_reset_requires_communication_gap_and_reobservation(self):
        self.ready()
        self.request("reset")
        self.env.frame(0x10, [1, 3, 0, 3], device=3)
        for _ in range(4):
            self.status()
            self.assertEqual(self.info()["controlPending"], "reset")
        self.status(3)
        self.assertIsNone(self.info()["controlPending"])
        self.request("fire_on", blocked=True)
        self.status()
        self.assertIn("通信", self.info()["controlFeedback"])
        self.assertNotIn("复位成功", self.info()["controlFeedback"])
        self.request("auto")

    def test_second_host_interrupts_command_even_if_it_later_times_out(self):
        self.ready()
        self.request("auto")
        self.env.frame(0x03, [20], device=1, host=2)
        self.assertIsNone(self.info()["controlPending"])
        self.status(auto=1)
        self.status(9, auto=1)
        self.status(1, auto=1)
        self.assertEqual(self.api.get_host_data(2)["selectedHostInfo"]["status"], "离线")
        self.assertTrue(all(self.info()["controlReasons"].values()))
        self.request("manual", blocked=True)
        self.request("reset", blocked=True)

    def test_send_failure_never_becomes_a_pending_or_completed_command(self):
        self.ready()
        self.bus.send.side_effect = OSError("模拟发送失败")
        result = self.api.send_host_control(1, "fire_on", 0, 0, self.info()["controlRevision"])
        self.assertEqual(result["status"], "error")
        self.bus.send.assert_called_once()
        self.assertIsNone(self.info()["controlPending"])
        self.assertEqual(self.api.get_history(1), [])
        self.assertEqual(self.api.get_host_data(1)["fireStatus"], "关闭")
        self.assertNotIn("已发送", self.info()["controlFeedback"])


if __name__ == "__main__":
    unittest.main()
