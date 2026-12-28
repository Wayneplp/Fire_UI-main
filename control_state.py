"""单台主机的下行控制与回读。所有方法在 DataStorage 的同一把锁下调用。"""

COMMANDS = {"manual": 0, "auto": 1, "fire_on": 2, "fire_off": 3, "reset": 6}
NAMES = {"manual": "切换到手动", "auto": "切换到自动", "fire_on": "启动灭火",
         "fire_off": "关闭灭火", "reset": "复位主机"}
READBACK_SECONDS = 10
# 本版主板每秒发送一次状态。连接和长时间无状态后先观察下一周期。
OBSERVE_SECONDS = 0.8


def fire_status(board):
    outputs = board.get("outputs") or []
    if not board.get("has_board_status") or len(outputs) < 5:
        return "未知"
    if outputs[3] != outputs[4]:
        return "不一致"
    return "开启" if outputs[3] else "关闭"


class ControlState:
    def __init__(self):
        self.revision = 1
        self.pending = None
        self.sent_at = None
        self.prior_closed = False
        self.timed_out = False
        self.notice = ""
        self.first_status = self.last_status = None
        self.signature = None
        self.key = None
        # 保留本进程曾发出、尚无撤销回读的启动风险。未收到该标志不代表现场安全。
        self.start_risk = False

    def interrupt(self, message):
        self.pending = None
        self.timed_out = False
        self.first_status = self.last_status = self.signature = None
        self.notice = message
        self.revision += 1

    def submitted(self, command, now, board):
        self.revision += 1
        self.timed_out = False
        self.pending = command
        self.sent_at = now
        self.prior_closed = fire_status(board) == "关闭"
        if command == "fire_on":
            self.start_risk = True
        self.notice = NAMES[command] + "请求已发送，等待主板回读。"
        if command == "reset":
            self.notice = "复位请求已发送，等待主板通信恢复。"

    def _finish(self, message):
        self.pending = None
        self.revision += 1
        self.notice = message

    def _expire(self, now):
        if self.pending and now - self.sent_at >= READBACK_SECONDS:
            self.timed_out = True
            if self.pending == "fire_off":
                self._finish("关闭灭火尚未确认，请立即核实现场急启和两路输出。")
            elif self.pending == "reset":
                self._finish("未确认主机重启，请现场核实。")
            else:
                self._finish(NAMES[self.pending] + "尚未确认，请核实主板状态。")

    def on_key_event(self, data):
        # 仅处理本次实际收到的实体按键事件，不从 D6 或导入的旧历史推断急停。
        if data[2] != 0 or data[3] != 3:
            return
        if data[0] == 2 and data[1] in (1, 2, 3, 4, 5):
            self.key = {1: None, 2: "start", 4: "start", 3: "stop", 5: "stop"}[data[1]]
            self.revision += 1
            if not self.pending and not self.timed_out:
                self.notice = ""
        elif data[0] == 1 and data[1] == 3:
            self.revision += 1
            if self.pending == "reset":
                self.notice = "收到复位事件，等待主板通信恢复。"

    def on_status(self, data, now):
        self._expire(now)
        previous = self.last_status
        if previous is None or now - previous > READBACK_SECONDS:
            self.first_status = now
            if not self.pending and not self.timed_out:
                self.notice = ""
            self.revision += 1
        self.last_status = now
        # 总火警、两路灭火输出和模式改变时作废先前勾选。普通周期帧不打断确认。
        signature = (data[5] & 0x1C, data[7])
        if self.signature != signature:
            self.signature = signature
            if not self.pending and not self.timed_out:
                self.notice = ""
            self.revision += 1

        action = self.pending
        if not action or now <= self.sent_at:
            return
        mode = data[7]
        group = data[5] & 0x18
        if action == "reset":
            # 没有专用重启 ACK。正常周期不会解锁复位，静默后也只报告通信恢复。
            if previous is not None and now - max(previous, self.sent_at) >= 3:
                self.first_status = now
                self._finish("主板通信已恢复，请现场核实复位结果。")
        elif action in ("auto", "manual") and mode == COMMANDS[action]:
            self._finish("主板回读：主机模式" + ("自动。" if mode else "手动。"))
        elif action == "fire_on" and not mode and group == 0x18:
            self._finish("主板回读：灭火输出开启。请核实现场。")
        elif action == "fire_off" and not mode and group == 0:
            # 如果发送前已经显示关闭，避免将紧随其后的旧输出当作撤销证明。
            if not self.prior_closed or now - self.sent_at >= 1:
                self.start_risk = False
                self._finish("主板回读：灭火输出关闭。请核实现场，远程请求位无回传。")

    def describe(self, board, connected, now):
        self._expire(now)
        reason = ""
        if not connected:
            reason = "PCAN 未连接"
        elif not board.get("is_online"):
            reason = "主机离线，无法控制"
        elif board.get("session_host_count", 0) > 1:
            reason = "本次连接已发现多台主机，主板无法隔离控制指令，请使用独立总线"
        elif not board.get("seen_this_session") or board.get("session_host_count") != 1:
            reason = "本次连接尚未确认目标主机"
        elif (not board.get("has_board_status") or self.last_status is None
              or now - self.last_status > READBACK_SECONDS):
            reason = "主板状态未同步或已过期，请等待有效状态帧"
        elif self.last_status - self.first_status < OBSERVE_SECONDS:
            reason = "等待下一周期的主板状态，核对总线主机。"

        auto = board.get("is_auto_mode")
        output = fire_status(board)
        deny = dict.fromkeys(COMMANDS, "")
        if auto:
            deny["auto"] = "当前已是自动模式"
            deny["fire_on"] = deny["fire_off"] = "自动模式下无法远程启停灭火装置"
        else:
            deny["manual"] = "当前已是手动模式"
            if output != "关闭":
                deny["fire_on"] = ("灭火输出已开启，禁止重复启动" if output == "开启"
                                   else "灭火输出未知或不一致，请先现场核实")
                deny["auto"] = "请先核实并关闭两路灭火输出，再切换自动。"
            if self.key == "start":
                deny["fire_on"] = "已收到现场急启事件，请核实现场。"
        if self.start_risk:
            risk = ("此前有远程启动请求，切回手动可能重新启动，请现场核实。"
                    if auto else "请先一键关闭灭火器并核实回读，再切换模式或重新启动。")
            deny["auto"] = deny["manual"] = risk
            if not auto:
                deny["fire_on"] = risk
        if self.key == "stop":
            deny["fire_on"] = deny["auto"] = deny["manual"] = "已收到现场急停事件，禁止远程启动或切换模式。"
        if (self.key == "start" and not auto and output != "关闭"
                and not self.start_risk):
            deny["auto"] = "已收到现场急启，请先核实两路输出和现场状态。"
        if self.pending:
            for action in deny:
                if self.pending == "fire_on" and action == "fire_off":
                    continue  # 允许用户明确撤销尚在等待的启动，不自动发帧
                deny[action] = self.notice
        if reason:
            deny = dict.fromkeys(COMMANDS, reason)
        message = self.notice
        if self.pending == "fire_off" and output != "关闭":
            message = "关闭已请求，输出尚未确认关闭，请核实现场急启。"
        elif self.pending == "fire_on" and self.key == "stop":
            message = "收到急停事件，已发送的远程启动可能仍会生效，请立即核实并撤销。"
        elif not self.pending and self.key == "start" and output == "开启":
            message = "已收到现场急启，远程关闭可能无法停止现场输出。" if not message else message
        return {
            "controlRevision": self.revision,
            "controlPending": self.pending,
            "controlFeedback": message if not reason or self.pending or self.timed_out else "",
            "controlReasons": deny,
            "controlBlockedReason": reason,
            "fireBlockedReason": deny["fire_off"],
            "fireStartBlockedReason": deny["fire_on"],
        }
