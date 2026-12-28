"""按 CAN 数据字节校验首页和详情。复用隔离的 PCAN、WebView、时钟和历史存储。"""

import unittest

if __package__:
    from . import test_monitoring as harness
else:
    import test_monitoring as harness


class AlarmDetailsTests(unittest.TestCase):
    setUp = harness.MonitoringTests.setUp
    frame = harness.MonitoringTests.frame
    board = harness.MonitoringTests.board

    def details(self):
        return self.api.get_host_data(1)["currentHostFaults"]

    def test_general_warning_levels_are_not_channel_bit_masks(self):
        for level in (1, 2, 3, 4):
            with self.subTest(level=level):
                self.board(alarms=1, level=level)
                self.frame(0x03, [20, 0, level], device=7)
                hosts = self.api.get_all_hosts()
                text = f"{level}级预警" if level < 4 else "4级报警"
                self.assertEqual(hosts["hostStatus"][0]["status"], "预警" if level < 4 else "火警")
                self.assertIn(text, hosts["hostProblems"][0]["problem"])
                self.assertEqual([p["description"] for p in self.details()], [text])

    def test_pre_warning_cannot_hide_latched_board_fire(self):
        self.board(alarms=1, level=3, outputs=0x04)
        self.assertEqual(self.api.get_all_hosts()["hostStatus"][0]["status"], "火警")
        text = " ".join(p["description"] for p in self.details())
        self.assertIn("3级预警", text)
        self.assertIn("主板火警", text)

    def test_fire_event_and_pre_warning_share_a_detector_without_losing_either(self):
        self.board(alarms=1, level=2, outputs=0x04)
        self.frame(0x03, [20, 0, 2], device=7)
        self.frame(0x10, [53, 7, 7, 1], device=1)
        row, = self.details()
        self.assertTrue(row["isFire"])
        self.assertIn("2级预警", row["description"])
        self.assertIn("火警", row["description"])

    def test_multiple_latched_masks_survive_in_one_channel_row(self):
        self.board()
        self.frame(0x10, [3, 1, 7, 2], device=2)
        self.frame(0x10, [3, 4, 7, 2], device=2)
        self.frame(0x05, [0, 0, 0, 0, 0, 0, 0, 0x11], device=7)
        row, = self.details()
        for text in ("VOC上升", "VOC超标", "低报警", "高报警"):
            self.assertIn(text, row["description"])

    def test_five_channels_use_independent_low_middle_high_bits(self):
        self.board()
        self.frame(0x03, [20, 0, 0, 1, 2, 3, 4, 5], device=7)
        self.assertCountEqual([p["description"] for p in self.details()], [
            "CO低报警", "烟雾中报警", "温度低、中报警", "VOC高报警", "氢气低、高报警",
        ])

    def test_same_source_combines_mask_indicators_and_event_without_losing_changes(self):
        self.board(alarms=1)
        self.frame(0x10, [1, 3, 7, 2], device=2)
        self.frame(0x03, [20, 0, 0, 4], device=7)
        self.frame(0x05, [0, 0, 0, 0, 1, 1], device=7)
        row, = self.details()
        self.assertEqual(row["detectorId"], 7)
        self.assertEqual(row["param1"], 3)
        for text in ("CO高报警", "CO上升", "CO超标", "低、中报警"):
            self.assertIn(text, row["description"])

    def test_hydrogen_event_means_exceeded_not_low_level(self):
        self.board()
        self.frame(0x10, [2, 1, 7, 2], device=2)
        self.frame(0x03, [20, 0, 0, 0, 0, 0, 0, 4], device=7)
        self.frame(0x05, [0, 0, 0, 0, 0, 0, 0x10, 0x01], device=7)
        rows = {p["sensor"]: p["description"] for p in self.details()}
        self.assertIn("氢气高报警", rows["氢气"])
        self.assertNotIn("低报警", rows["氢气"])
        self.assertIn("上升", rows["氢气"])
        self.assertIn("超标", rows["氢气"])
        self.assertIn("超标", rows["VOC"])

    def test_distinct_devices_and_identical_event_codes(self):
        self.board(alarms=2)
        for device in (7, 8):
            self.frame(0x03, [20, 0, 0, 0, 0, 3], device=device)
            self.frame(0x10, [51, 3, device, 1], device=1)
        self.assertCountEqual([(p["detectorId"], p["description"]) for p in self.details()],
                              [(7, "温度低、中报警"), (8, "温度低、中报警")])

    def test_initialization_is_information_and_explains_a_board_count(self):
        self.board(faults=1)
        self.frame(0x03, [20, 4], device=7)
        detail = self.api.get_host_data(1)
        item, = detail["currentHostFaults"]
        self.assertEqual((item["level"], item["description"]), ("info", "探测器初始化"))
        for field in ("problemCount", "alertCount", "faultCount"):
            self.assertEqual(detail["selectedHostInfo"][field], 0)
        self.assertEqual(self.api.get_all_hosts()["hostProblems"], [])

    def test_board_fault_remainder_excludes_start_initializing_and_known_fault(self):
        self.board(faults=4)
        self.frame(0x03, [20, 1], device=1)
        self.frame(0x03, [20, 4], device=2)
        self.frame(0x03, [20, 3], device=3)
        self.frame(0x10, [0, 1, 1, 4], device=4)
        self.frame(0x10, [0, 3, 3, 4], device=4)
        detail = self.api.get_host_data(1)
        rows = detail["currentHostFaults"]
        self.assertEqual(len(rows), 4)
        self.assertEqual(detail["selectedHostInfo"]["problemCount"], 3)
        self.assertEqual(detail["selectedHostInfo"]["faultCount"], 2)
        self.assertEqual(sum("灭火器启动" in p["description"] for p in rows), 1)
        self.assertTrue(any("尚缺 1 台" in p["description"] for p in rows))
        self.board(faults=3)
        self.assertFalse(any(p["name"] == "主板汇总" for p in self.details()))


if __name__ == "__main__":
    unittest.main()
