"""主板事件解析与历史持久化。仅使用模拟时钟和隔离的临时目录。"""

import json
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock, patch

import data_storage


class EventHistoryTests(unittest.TestCase):
    def setUp(self):
        with tempfile.NamedTemporaryFile(suffix=".json", delete=False) as isolated:
            self.path = Path(isolated.name)
        self.addCleanup(self.path.unlink, missing_ok=True)
        self.clock = Mock(return_value=1000.0)
        clock = patch.object(data_storage, "time", SimpleNamespace(time=self.clock))
        clock.start()
        self.addCleanup(clock.stop)
        self.store = self.storage()

    def storage(self):
        store = data_storage.DataStorage()
        store.history_file = str(self.path)
        self.addCleanup(store.flush_history_to_file, min_interval_sec=0)
        return store

    def frame(self, kind, device, *values):
        self.store.update_data({
            "main_board_id": 1, "sub_board_id": device, "frame_type": kind,
            "data": list(values) + [0] * (8 - len(values)),
        })

    def event(self, p0, p1, device, kind):
        self.frame(0x10, kind, p0, p1, device, kind)

    def history(self):
        return self.store.get_history(1)

    def active(self):
        return self.store.get_active_faults_list(1)

    def test_legacy_records_are_decoded_only_for_display(self):
        old = {
            "message": "故障事件 id=0x29（p0=0x29, p1=0x2A）（复位清除）",
            "time": 231.0, "resolvedTime": 245.0, "level": "fault",
            "raw": [41, 42, 41, 4, 0, 0, 0, 0], "type": 4, "id": 41, "param0": 41, "param1": 42,
        }
        note = dict(old, message="现场标注，检查接线", time=230.0)
        other = dict(old, message="故障事件 id=0x29（p0=0x29, p1=0x2A）自定义", time=200.0)
        self.path.write_text(json.dumps({"1": [old, note, other]}), encoding="utf-8")
        snapshot = self.path.read_bytes()
        self.store.load_history_from_file()
        self.assertEqual(self.history(), [other, note, dict(old, message="备电故障（复位清除）")])
        self.assertEqual(self.store.get_history(1, 1)[0]["time"], old["time"])
        self.store.flush_history_to_file(min_interval_sec=0)
        self.assertEqual(self.path.read_bytes(), snapshot)
        self.assertEqual(self.active(), [])
        self.store.get_all_mainboard_status()
        self.frame(1, 0, 1)
        self.store.get_all_mainboard_status()
        self.assertEqual(len(self.history()), 3)

    def test_first_alarm_persists_and_is_not_replayed_as_active(self):
        self.event(41, 42, 41, 4)
        self.assertEqual(json.loads(self.path.read_text(encoding="utf-8"))["1"], self.history())
        self.clock.return_value += 5
        self.event(41, 42, 41, 4)
        self.assertEqual(len(self.history()), 1)
        self.assertEqual(self.active()[0]["time"], 1000)
        new = self.storage()
        new.load_history_from_file()
        self.assertEqual(new.get_active_faults_list(1), [])
        self.assertEqual(new.get_history(1), self.history())

    def test_main_and_backup_power_resolve_independently(self):
        self.event(41, 41, 41, 4)
        self.event(41, 42, 41, 4)
        self.event(1, 41, 41, 4)
        self.assertEqual(len(self.active()), 3)
        self.clock.return_value += 2
        self.event(41, 40, 41, 4)
        self.assertEqual({r["description"] for r in self.active()}, {"备电故障", "探测器41号离线"})
        self.frame(3, 41, 20)
        self.assertEqual([r["description"] for r in self.active()], ["备电故障"])
        main, backup, detector = self.history()
        self.assertEqual(main["message"], "主电故障（已恢复）")
        self.assertEqual(main["resolvedTime"], 1002)
        self.assertNotIn("resolvedTime", backup)
        self.assertEqual(detector["time"], 1000)
        self.assertEqual(detector["resolvedTime"], 1002)

    def test_case_9_power_alarm_mute_and_reset(self):
        self.event(41, 41, 41, 4)
        self.event(41, 42, 41, 4)
        self.event(1, 2, 0, 3)
        self.assertEqual(self.store.get_all_mainboard_status()[0]["faultCount"], 2)
        self.clock.return_value += 7
        self.event(1, 3, 0, 3)
        self.assertEqual(self.active(), [])
        rows = self.history()
        self.assertEqual(len(rows), 4)
        self.assertEqual([r["time"] for r in rows], [1000, 1000, 1000, 1007])
        for row in rows[:2]:
            self.assertEqual(row["resolvedTime"], 1007)
            self.assertTrue(row["message"].endswith("（复位清除）"))
        self.assertEqual(json.loads(self.path.read_text(encoding="utf-8"))["1"], rows)

    def test_case_14_mixed_events_keep_occurrence_time_and_raw_bytes(self):
        events = [
            (1, 1, 0, 3), (1, 2, 0, 3), (2, 6, 1, 3), (2, 6, 0, 3),
            (3, 1, 0, 3), (3, 0, 0, 3), (4, 11, 2, 3), (4, 20, 2, 3),
            (1, 1, 2, 4), (2, 1, 1, 4), (33, 5, 5, 1), (51, 4, 3, 1), (1, 1, 5, 2),
        ]
        for event in events:
            self.event(*event)
        self.clock.return_value += 7
        self.event(1, 3, 0, 3)
        rows = self.history()
        self.assertEqual(len(rows), 14)
        self.assertEqual([tuple(row["raw"][:4]) for row in rows[:-1]], events)
        self.assertTrue(all(row["time"] == 1000 for row in rows[:-1]))
        self.assertTrue(all(row["resolvedTime"] == 1007 for row in rows[8:-1]))
        self.assertIn("1号分区3号警报", rows[10]["message"])
        self.assertIn("温度高报警", rows[11]["message"])
        self.assertIn("CO低报警", rows[12]["message"])

    def test_physical_manual_alarm_latches_but_history_is_not_duplicated(self):
        self.event(2, 1, 0, 3)
        self.assertEqual(self.history()[0]["type"], 3)
        self.assertEqual(self.active()[0]["level"], "warning")
        self.assertEqual(self.store.get_all_mainboard_status()[0]["status"], "火警")
        self.event(2, 1, 0, 3)
        self.clock.return_value += 2
        self.event(1, 3, 0, 3)
        self.assertEqual(self.active(), [])
        self.assertEqual(len(self.history()), 2)
        self.assertEqual(self.history()[0]["resolvedTime"], 1002)

    def test_control_flags_and_hydrogen_are_not_inferred(self):
        self.event(1, 0, 5, 3)
        self.event(2, 2, 0, 3)
        self.event(2, 4, 0, 3)
        self.event(3, 1, 0, 3)
        self.event(2, 1, 7, 2)
        self.event(3, 3, 7, 2)
        messages = [row["message"] for row in self.history()]
        self.assertEqual(messages[0], "网页触发（编号 5）")
        self.assertTrue(all("按键" in msg for msg in messages[1:3]))
        self.assertEqual(messages[3], "灭火器开启")
        self.assertIn("氢气超标报警", messages[4])
        self.assertIn("VOC低、中报警", messages[5])

    def test_offline_alarm_resolves_once_and_disconnect_does_not_fake_recovery(self):
        self.frame(1, 0, 1)
        self.clock.return_value += 11
        self.store.get_all_mainboard_status()
        self.clock.return_value += 1
        self.frame(1, 0, 1)
        self.store.get_all_mainboard_status()
        self.assertEqual(self.history()[0]["message"], "主板离线（已恢复）")
        self.assertEqual(self.history()[0]["time"], 1011)
        self.assertEqual(self.history()[0]["resolvedTime"], 1012)
        self.event(41, 42, 41, 4)
        self.store.mark_all_boards_offline()
        self.event(1, 3, 0, 3)
        self.assertEqual(self.history()[1]["message"], "备电故障")
        self.assertNotIn("resolvedTime", self.history()[1])
