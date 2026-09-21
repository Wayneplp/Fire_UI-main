# API.md — PyWebView 后端接口文档（供前端对接）

> 适用范围：本项目采用 **pywebview** 将 Python 后端对象暴露为 `window.pywebview.api`，前端通过 `await window.pywebview.api.xxx()` 调用。  
> 依据：当前仓库 `can_init.py` / `data_storage.py` / `base/www/index.js`（2026-09 修订）。

---

## 1. 调用约定

- **入口**：`window.pywebview.api`
- **方式**：异步 Promise，前端需 `await`
- **序列化**：Python `dict` / `list` → JS Object / Array
- **曾接入主机**：收到过 CAN 帧或从 `history.json` 恢复的主机会保留在列表中；离线不删除。未连接 PCAN 时 `get_all_hosts()` 仍返回这些主机（`status: 离线`），并在故障栏显示「主板离线」。
- **进详情控制/下发**：需确认 `get_connection_status().is_connected`（查看离线主机详情允许未连接）

```js
const api = window.pywebview.api;
const info = await api.search_serial_ports();
const res = await api.connect_serial_port();
const data = await api.get_all_hosts();
```

---

## 2. 连接与设备

### 2.1 `search_serial_ports()`

**参数**：无  

**返回**：检测到 PCAN 时为设备信息对象；未检测到为 `{}`。

```json
{
  "Device_name": "PEAK-System PCAN USB",
  "Channel": "PCAN_USBBUS1",
  "Interface": "pcan"
}
```

> 多台 PCAN 时选用第一台，并在返回里带 `warning` 提示（不再抛错崩进程）。

### 2.2 `connect_serial_port(port_name=None)`

**参数**：`port_name` 可选，CAN 场景下通常忽略。  

**成功**：

```json
{
  "status": "Connected",
  "pcan_info": { "Device_name": "...", "Channel": "...", "Interface": "pcan" },
  "is_connected": true,
  "error": null
}
```

**失败**：`status` 为 `"Error"`，可能带 `error` 字段；`is_connected` 为 `false`。

### 2.3 `disconnect_serial_port()`

```json
{
  "status": "Disconnected",
  "is_connected": false,
  "current_port": null
}
```

断开后会清除本会话主机「在线痕迹」，列表不再展示仅来自历史文件的幽灵主机。

### 2.4 `get_connection_status()`

```json
{
  "is_connected": true,
  "pcan_info": { "Device_name": "...", "Channel": "...", "Interface": "pcan" }
}
```

---

## 3. 主机列表

### 3.1 `get_all_hosts()`

**返回**：曾接入过的主机（本会话收过帧，或从历史恢复并标记 `ever_seen`）。离线不从列表删除。  
**未连接 PCAN**：同样返回这些主机，`status` 为 `离线`，并进入 `hostProblems`（问题描述含「主板离线」）。

```json
{
  "hostStatus": [
    {
      "hostname": "主机1",
      "zhujiid": 1,
      "sensorCount": 12,
      "faultCount": 1,
      "alertCount": 2,
      "alertLevel": 3,
      "inputs": [false, true, false, false, false, false, false, false],
      "outputs": [true, false, false, false, false, false, false, false],
      "is_auto_mode": true,
      "status": "火警"
    }
  ],
  "hostProblems": [
    {
      "hostname": "主机1",
      "zhujiid": 1,
      "problem": "最高警报级别3；出现2个警报；出现1个故障",
      "severity": "alert"
    }
  ]
}
```

| 字段 | 说明 |
|------|------|
| `zhujiid` | 主机 ID（进详情请用此字段，勿从 hostname 抠数字） |
| `faultCount` / `alertCount` | 来自 `active_faults` 统计（0x10 当前故障表），不是单纯抄 `0x01` 字节 |
| `is_auto_mode` | 整机自动/手动；来自 **0x01 Data[7]**（MCU `get_auto_mode_signal`） |
| `status` | `正常` / `异常` / `火警` / `离线`（约 10 秒无任意该机帧则离线） |
| ~~`outputs_lock`~~ | **已废弃**，勿再使用 |

进详情 URL 推荐：`detail.html?hid=<zhujiid>`。

---

## 4. 主机详情

### 4.1 `get_host_data(hid)`

**参数**：`hid` 主机 ID。  

**主机不存在 / 尚无有效主板数据**：返回 `{}`（前端勿解包 `selectedHostInfo` 等字段）。

**正常**（节选）：

```json
{
  "selectedHostInfo": {
    "onlineSensors": 12,
    "problemCount": 3,
    "alertLevel": 2
  },
  "detectors": [ { "detectorId": "...", "name": "探测器1", "temperature": "25℃", "...": "..." } ],
  "subboards": [ { "subboardId": "...", "id": "分区控制器1", "outputs": [true, false], "inputs": [false, true, false] } ],
  "currentHostFaults": [
    { "name": "故障", "description": "探测器3号离线" }
  ],
  "outputsStatus": [true, false, false, false, false, false, false, false],
  "isAutoMode": true,
  "inputsStatus": [false, true, false, false, false, false, false, false]
}
```

| 字段 | 说明 |
|------|------|
| `isAutoMode` | 布尔；对应 `0x01 Data[7]` |
| `currentHostFaults` | `active_faults`（0x10）与探测器现场故障合并去重后的列表 |
| `outputsStatus` | 主板 `outputs`（`0x01 Data[5]`） |
| `inputsStatus` | 主板 `inputs`（`0x01 Data[6]`） |
| ~~`outputslockStatus`~~ / ~~`dcControlStatus`~~ | **已删除** |

---

## 5. 控制

### 5.1 `send_host_control(hostid, command, param1=0, param2=0)`（控制面板唯一接口）

按 STM32 网页 CAN 协议下发（扩展 ID：`msg_type | board_id | 0xF5 | 0`）。

| command | CAN 含义 |
|---------|----------|
| `manual` | msg_type `0x02`，Data=`[0x00, ...]` 手动 |
| `auto` | msg_type `0x02`，Data=`[0x01, ...]` 自动 |
| `fire_on` | msg_type `0x02`，Data=`[0x02, param1]` 灭火开 |
| `fire_off` | msg_type `0x02`，Data=`[0x03, param1]` 灭火关 |
| `reset` | msg_type `0x02`，Data=`[0x06, ...]` 复位 |
| `lock` | msg_type `0x00` 锁控制（协议保留，当前 UI 未用） |
| `trigger` | msg_type `0x01` 网页触发 |

成功：`{"status":"success"}`；失败：`{"status":"error","message":"..."}`。

> 说明：MCU 侧 `web_signal_fire` 目前是**单一总开关**；`param1` 区分灭火器 1/2 在收包逻辑中可能未使用。自动/手动成功后会乐观更新内存中的 `is_auto_mode`；历史以 MCU `0x10` 为准，上位机对 auto/manual/fire 会短时补写并去重。

~~旧接口 `control_dc`（8 路 IO 面板）已删除，请勿再调用。~~

---

## 6. 历史记录

### 6.1 `get_history(main_board_id, limit=50)`

返回该主机内存中最近 `limit` 条历史（来自 CAN **0x10** 与网页控制补写）。  
前端应**只读展示**，不要再周期性 `save_history_file` 整表回写。

### 6.2 `load_history_file(main_board_id, limit=200)`

兼容旧前端：等价于从内存 `get_history`（历史已由后端统一管理并落盘）。

### 6.3 `save_history_file(main_board_id, records)`

兼容旧前端整表覆盖；**不推荐**新逻辑使用。落盘为原子写（先 `.tmp` 再 `os.replace`）。

磁盘文件：`data/history.json`，格式 `{ "1": [ {...}, ... ], "2": [ ... ] }`。

---

## 7. 笔记

### 7.1 `save_notes(title, content)` → `{"status":"success"}` / error  

### 7.2 `get_notes()` → `{ "title": "...", "content": "..." }`

---

## 8. 调试

### 8.1 `get_latest_frame()`

从内部队列取一帧已解析 CAN：

```json
{ "has_frame": true, "frame": { "frame_type": 1, "main_board_id": 5, "sub_board_id": 0, "data": [0,1,2,3,4,5,6,7] } }
```

或 `{ "has_frame": false, "frame": null }`。

---

## 9. CAN 帧约定

扩展 ID：`cmd | board_id | 0xF5 | ex_id`；仅 `dlc==8` 且非 error/remote。

| frame_type | 含义 |
|------------|------|
| `0x01` | 主板状态：在线数/故障数/警报/IO；**Data[5]=outputs，Data[6]=inputs，Data[7]=自动/手动** |
| `0x02` | 子板（分区控制器） |
| `0x03` | 探测器状态 |
| `0x04` | 探测器数值 |
| `0x05` | 探测器告警位 |
| `0x10` | **事件帧**：`fault`/`warning` **先只进** `active_faults`（中间故障栏），**解决后**（复位/恢复/设备重新上线）再写入历史；`info`（消音/模式/灭火器等）仍直接进历史并落盘 |

任意上述帧都会刷新该主机心跳；约 10 秒无帧则列表判为离线。

---

## 附录 A：对接注意点

1. **进详情用 `zhujiid` / URL `hid`**，不要解析 hostname。  
2. **模式回读用 `isAutoMode` / `is_auto_mode`**，不要用已删除的 `outputs_lock`。  
3. **历史以后端为准**；前端只 `get_history`，避免整表 `save_history_file` 截断。  
4. **晚连 PCAN**：MCU 故障 `0x10` 多为边沿上报，晚连可能看不到已存在故障，需板子复位或 MCU 增加同步。  
5. 控制面板只使用 **`send_host_control`**；旧 `control_dc` / 8 路 IO 面板已从代码中删除。

---

## 附录 B：前端封装示例

```js
const api = window.pywebview.api;

export async function Api_SearchPcan() {
  return await api.search_serial_ports();
}
export async function Api_Connect() {
  return await api.connect_serial_port();
}
export async function Api_GetAllHosts() {
  return await api.get_all_hosts();
}
export async function Api_GetHostData(id) {
  return await api.get_host_data(id);
}
export async function Api_HostControl(hostid, command, param1 = 0, param2 = 0) {
  return await api.send_host_control(hostid, command, param1, param2);
}
export async function Api_GetHistory(hostid, limit = 200) {
  return await api.get_history(hostid, limit);
}
```
