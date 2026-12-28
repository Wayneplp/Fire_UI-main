"""按《CAN 模拟回放实测》的原始顺序，在内存中回放 81 帧，核对 16 台模拟主机。"""

import json
import unittest
from collections import Counter
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import mock_open, patch

if __package__:
    from . import test_monitoring
else:
    import test_monitoring


START = 1_798_369_648  # 模拟时钟 19:07:28 (UTC+8)
MEASUREMENTS = ("temperature", "co", "smoke", "voc", "hydrogen")
OLD_RECORD = {
    "time": 1788765985.4713001, "type": 4, "id": 41, "param0": 41, "param1": 42,
    "level": "fault", "message": "故障事件 id=0x29（p0=0x29, p1=0x2A）",
    "raw": [41, 42, 41, 4, 0, 0, 0, 0],
}


def read_frames():
    lines = Path(__file__).with_name("can_replay_81.txt").read_text(encoding="ascii").splitlines()
    for index, line in enumerate(lines, 1):
        number, address, payload = line.split(maxsplit=2)
        data = bytes.fromhex(payload)
        if int(number) != index or len(data) != 8:
            raise ValueError(f"回放数据第 {index} 行的序号或长度有误")
        yield index, SimpleNamespace(
            arbitration_id=int(address, 16), data=data, dlc=8,
            is_extended_id=True, is_error_frame=False, is_remote_frame=False,
        )


class ReplayTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        # 复用隔离环境，不继承其中的测试方法。只执行一次回放，测试独立检查各阶段快照。
        env = test_monitoring.MonitoringTests()
        try:
            env.setUp()
            api = env.api
            stored = json.dumps({"1": [OLD_RECORD]})
            with patch("os.path.exists", return_value=True), patch("builtins.open", mock_open(read_data=stored)):
                env.store.load_history_from_file("mock-history.json")

            for number, packet in read_frames():
                # 15 号设备的初始帧独立模拟为旧数据，其他主机不随其回拨。
                offset = -12 if 66 <= number <= 69 else (7 if number >= 74 else 0)
                env.now.return_value = START + offset
                api.can_interface.on_can_msg(packet)
                if number == 75:
                    cls.details = {i: api.get_host_data(i) for i in range(1, 17)}
                    cls.boards = {b["zhujiid"]: b for b in api.get_all_hosts()["hostStatus"]}
                elif number == 78:
                    cls.triggered = api.get_host_data(12)
                elif number == 81:
                    cls.cleared = api.get_host_data(12)

            cls.history = {i: api.get_history(i) for i in (1, 7, 9, 12, 14)}
            received = Counter()
            while (frame := api.get_latest_frame()["frame"]) is not None:
                received[frame["frame_type"]] += 1
            if received != {1: 20, 2: 6, 3: 11, 4: 7, 5: 4, 0x10: 33}:
                raise AssertionError(f"接收帧数量异常 {received}")
            env.bus.send.assert_not_called()
        finally:
            env.doCleanups()

    def descriptions(self, host):
        return [p["description"] for p in self.details[host]["currentHostFaults"]]

    def test_01_old_and_live_backup_power_fault(self):
        self.assertIn("备电故障", "".join(self.descriptions(1)))
        old = [row for row in self.history[1] if row["time"] == OLD_RECORD["time"]]
        self.assertEqual(len(old), 1)
        self.assertIn("备电故障", old[0]["message"])
        self.assertEqual(old[0]["raw"], OLD_RECORD["raw"])

    def test_02_keep_original_measurements(self):
        # 以原页面实际显示为准，保留原有倍率、温度下限和单位。
        sensors = self.details[2]["detectors"]
        self.assertFalse(any(row["alarmFlagsActive"] for row in sensors))
        self.assertEqual([tuple(row[k] for k in MEASUREMENTS) for row in sensors], [
            ("25℃", "0.5ppm", "0.150dbm", "30ppm", "70ppm"),
            ("0℃", "1.2ppm", "0.005dbm", "80ppm", "20ppm"),
            ("0℃", "0.0ppm", "0.000dbm", "0ppm", "0ppm"),
        ])

    def test_03_io_mode_and_zone_deduplication(self):
        detail = self.details[3]
        zone, = detail["subboards"]
        self.assertEqual(zone["subboardId"], 2)
        self.assertEqual(zone["inputs"], [False, False, True])
        self.assertEqual(zone["outputs"], [True, False])
        self.assertEqual([n for n, bit in enumerate(detail["inputsStatus"], 1) if bit], [1, 8])
        self.assertEqual([n for n, bit in enumerate(detail["outputsStatus"], 1) if bit], [3, 4, 5])
        self.assertTrue(detail["isAutoMode"])
        self.assertEqual(detail["fireStatus"], "开启")
        self.assertEqual(self.boards[3]["alertCount"], 1)
        self.assertEqual(len(self.descriptions(3)), 1)

    def test_04_sensor_levels_are_masks(self):
        descriptions = self.descriptions(4)
        for channel, levels in (("CO", "高"), ("烟雾", "中"), ("温度", "低"),
                                ("VOC", "低中"), ("氢气", "低高")):
            with self.subTest(channel=channel):
                text = "".join(s for s in descriptions if channel in s)
                self.assertEqual({word for word in "低中高" if word in text}, set(levels), text)

    def test_05_independent_alarm_flags(self):
        sensor, = self.details[5]["detectors"]
        self.assertEqual(sensor["detectorId"], 7)
        self.assertTrue(sensor["hasAlarms"])
        self.assertTrue(sensor["alarmFlagsActive"])
        for flag in ("smokeDetected", "h2RiseAlarm", "vocExceedAlarm"):
            self.assertEqual(sensor[flag], 1)
        self.assertEqual(self.boards[5]["alertCount"], 1)
        descriptions = self.descriptions(5)
        self.assertEqual(len(descriptions), 3)
        for channel in ("烟雾", "氢气", "VOC"):
            self.assertIn(channel, "".join(descriptions))

    def test_06_primary_and_backup_power(self):
        self.assertEqual(self.boards[6]["faultCount"], 2)
        messages = self.descriptions(6)
        self.assertEqual(len(messages), 2)
        for kind in ("主电故障", "备电故障"):
            self.assertIn(kind, "".join(messages))

    def test_07_manual_alarm_and_web_operation(self):
        self.assertEqual(self.boards[7]["alertCount"], 1)
        self.assertRegex("".join(self.descriptions(7)), "手动报警|手报")
        web, = [r for r in self.history[7] if r["type"] == 3 and r["id"] == 6]
        self.assertIn("网页", web["message"])
        self.assertIn("触发", web["message"])
        self.assertNotIn("未知功能键", web["message"])

    def test_08_offline_notifications_clear_readings(self):
        self.assertEqual(self.boards[8]["faultCount"], 2)
        sensor, = self.details[8]["detectors"]
        zone, = self.details[8]["subboards"]
        self.assertFalse(sensor["isOnline"])
        self.assertFalse(zone["isOnline"])
        self.assertEqual(zone["inputs"], [])
        self.assertEqual(zone["outputs"], [])
        self.assertTrue(all(sensor[k] == "—" for k in MEASUREMENTS))

    def test_09_event_time_survives_reset(self):
        rows = self.history[9]
        self.assertEqual(len(rows), 4)
        faults = [row for row in rows if row["type"] == 4]
        self.assertCountEqual([r["param1"] for r in faults], [41, 42])
        for fault in faults:
            self.assertEqual(fault["time"], START)
            self.assertEqual(fault["resolvedTime"], START + 7)
        operations = {r["param1"]: r["time"] for r in rows if r["type"] == 3}
        self.assertEqual(operations, {2: START, 3: START + 7})

    def test_10_level_three_without_fire_indicator(self):
        self.assertEqual(self.boards[10]["alertLevel"], 3)
        self.assertFalse(self.boards[10]["is_fire_alarm"])
        self.assertEqual(self.boards[10]["status"], "预警")
        self.assertIn("预警", "".join(self.descriptions(10)))

    def test_11_measurements_not_yet_received(self):
        row, = self.details[11]["detectors"]
        self.assertTrue(row["isOnline"])
        self.assertFalse(row["hasValues"])
        self.assertTrue(all(row[k] == "—" for k in MEASUREMENTS))

    def test_12_zone_alarm_and_reset_during_polling(self):
        snapshots = [self.details[12], self.triggered, self.cleared]
        self.assertEqual([d["selectedHostInfo"]["status"] for d in snapshots], ["正常", "火警", "正常"])
        self.assertEqual([len(d["currentHostFaults"]) for d in snapshots], [0, 1, 0])
        self.assertEqual([d["subboards"][0]["inputs"][2] for d in snapshots], [False, True, False])
        self.assertCountEqual([r["type"] for r in self.history[12]], [1, 3])

    def test_13_bus_hardware_and_gas_events(self):
        self.assertEqual(self.boards[13]["faultCount"], 3)
        self.assertEqual(self.boards[13]["alertCount"], 1)
        messages = self.descriptions(13)
        self.assertEqual(len(messages), 4)
        for pattern in ("CAN1", "CAN2", "硬件故障", "氢气|H2|H₂"):
            self.assertRegex("".join(messages), pattern)

    def test_14_history_types_and_partition_one(self):
        rows = self.history[14]
        self.assertEqual(Counter(r["type"] for r in rows), {1: 2, 2: 1, 3: 9, 4: 2})
        zone = [r for r in rows if (r["type"] == 1 and r["param0"] == 33 and r["id"] // 3 == 1)
                or (r["type"] == 4 and r["param0"] == 2 and r["id"] == 1)]
        self.assertCountEqual([r["type"] for r in zone], [1, 4])
        self.assertEqual([r["time"] for r in rows if r["param0"] == 1 and r["param1"] == 3], [START + 7])

    def test_15_expired_devices_on_online_board(self):
        self.assertTrue(self.boards[15]["has_board_status"])
        sensor, = self.details[15]["detectors"]
        self.assertFalse(sensor["isOnline"])
        self.assertFalse(sensor["alarmFlagsActive"])
        self.assertFalse(self.details[15]["subboards"][0]["isOnline"])
        self.assertTrue(all(sensor[k] == "—" for k in MEASUREMENTS))

    def test_16_initialization_is_not_a_fault(self):
        self.assertEqual(self.details[16]["detectors"][0]["faultStatus"], 4)
        self.assertEqual(self.boards[16]["status"], "初始化")
        self.assertEqual(self.boards[16]["faultCount"], 0)
        info = self.details[16]["selectedHostInfo"]
        self.assertEqual((info["faultCount"], info["problemCount"]), (0, 0))
        self.assertNotIn("尚缺", "".join(self.descriptions(16)))


if __name__ == "__main__":
    unittest.main()
