# API.md — PyWebView 后端接口文档（供前端对接）

本页对应 `can_init.py`、`data_storage.py` 和 `base/www/` 的现有上位机，适配交接资料中的 `Stm32f205_CUSOR` 主板固件。硬件源码和 CAN 协议未改动。

## 1. 调用约定

- **正常模式**　在项目根目录运行 `python can_init.py` 或启动用当前源码打包的程序。收到 `pywebviewready` 后，使用 `await` 调用 `window.pywebview.api` 上的方法。Python 的 `dict`、`list` 和 `None` 分别对应 JS 对象、数组和 `null`。
- **模拟模式**　用普通浏览器通过 `file://` 打开 `base/www/index.html`，确认首页左框底部显示「模拟环境」（`api.isDemo === true`）。连接演示通道后可查看主机 1 的分区触发和探测器故障，主机 2 保持离线。操作仅更新演示数据，不访问 PCAN。通过 HTTP 打开页面不会自动加载 `browser-api.js`。
- 首页左框底部和详情页顶部常驻 CAN 状态与通道。页面约每秒依次读取连接状态和当前页面数据。主站接口读取失败或超时会暂停实时显示和控制并重试。**CAN 已连接仅表示适配器连接状态**，主机在线和主板数据有效性需分别判断。

```js
const api = window.pywebview.api;
const connection = await api.get_connection_status();
const { hostStatus, hostProblems } = await api.get_all_hosts();
```

---

## 2. 连接与设备

### 2.1 `search_serial_ports()`

未连接时打开「连接设置」会搜索 PCAN。无设备返回 `{}`，已连接时返回当前设备信息。示例为单通道结果。

```json
{
  "Device_name": "PEAK-System PCAN USB",
  "Channel": "PCAN_USBBUS1",
  "Interface": "pcan",
  "devices": [
    { "Device_name": "PEAK-System PCAN USB", "Channel": "PCAN_USBBUS1", "Interface": "pcan" }
  ]
}
```

有多个通道时另带 `warning`。使用 `devices` 构建下拉框，以 `Channel` 区分同名适配器。切换通道前先断开。

### 2.2 `connect_serial_port(port_name=None)`

前端传所选 `Channel`，例如 `await api.connect_serial_port("PCAN_USBBUS1")`。省略参数时后端沿用已选通道或扫描默认项。旧调用传设备名仅在唯一匹配时有效。总线使用经典 CAN，波特率 250 kbit/s。

成功返回 `status: "Connected"`、`is_connected: true`、`pcan_info` 和 `error: null`。失败返回 `status: "Error"` 和 `error`。接收监听器启动失败会关闭总线。

### 2.3 `disconnect_serial_port()`

成功返回 `{"status":"Disconnected","is_connected":false,"current_port":null,"error":null}`。断开时清除本次连接发现的主机集合，主板与外设实时数据失效。曾接入或从历史恢复的主机继续显示为离线，仍可查阅历史。

### 2.4 `get_connection_status()`

返回 `{is_connected, pcan_info, error}`。断开后 `pcan_info` 可能保留设备信息，连接状态读 `is_connected`。检测到接收线程异常会断开连接，并在本次查询的 `error` 中说明原因。

---

## 3. 主机列表

### 3.1 `get_all_hosts()`

返回按主机号排列的 `hostStatus` 和按主机汇总的 `hostProblems`。首页左框底部的「筛选主机」可按主机号、状态筛选列表，右框优先显示火警。点「进入主机」或「查看」进入 `detail.html?hid=<zhujiid>`。以下为节选。

```json
{
  "hostStatus": [
    {
      "hostname": "主机1", "zhujiid": 1, "status": "火警",
      "is_online": true, "is_offline": false, "has_board_status": true,
      "sensorCount": 12, "subboardCount": 1,
      "faultCount": 0, "alertCount": 1, "alertLevel": 0,
      "is_fire_alarm": true, "is_auto_mode": false
    }
  ],
  "hostProblems": [
    { "hostname": "主机1", "zhujiid": 1, "problem": "火警；1 个警报", "severity": "alert" }
  ]
}
```

| 字段 | 说明 |
|------|------|
| `zhujiid` | 数字主机 ID，允许 0。进入详情时直接传递，避免从名称提取 |
| `is_online` / `last_frame_time` | 本机任一有效上报在 10 秒内到达 / 最近接收时间 |
| `has_board_status` / `last_update_time` | 主板 `0x01` 在 10 秒内有效 / 最近一次 `0x01` 接收时间 |
| `sensorCount` / `subboardCount` | 主板报告的在线探测器、在线分区控制器数量 |
| `boardFaultCount` / `boardAlertCount` / `boardAlertLevel` | 主板原始故障数、警报数和最高等级 |
| `inputs` / `outputs` / `is_auto_mode` | 8 个输入、8 个输出和整机模式。数组下标 0 对应第 1 路 |
| `seen_this_session` / `session_host_count` | 本次连接是否收到该机上报 / 发现过的不同主机数。超时不会减少此计数 |

时间字段用上位机接收时的 Unix 秒，0 表示无时间。`0x01` 缺失或过期时，主板原始计数、等级及模式为 `null`，输入输出返回 `[]`。其他帧可维持主机在线，但不能延长 `0x01` 有效期。

### 3.2 告警统计

- `faultCount`、`alertCount` 分别按探测器编号合并有效的实时上报和未解除事件。主板原始故障数包含启动和初始化。若有对应的有效 `0x03` 明细，启动计入告警，初始化作为提示，二者不额外计故障。`unexplainedFaultCount` 是尚未匹配到设备的主板故障数，仍计入故障。离线、主电、备电、总线等独立故障另计。
- 分区按「分区号 + 输入序号」计警报。同一输入的 `0x02` 触发与 `0x10` 事件仅算一次。**即使最高等级为 0，分区触发也可显示火警**，如上例。
- `alertLevel` 取有效主板与探测器总体等级的最大值。单独收到 1 至 3 级总体预警时显示「预警」，4 级为报警。火灾类事件、实体手报、分区触发、温度或烟雾分项报警、总体 4 级、主板第 3 路输出（bit 2）可独立标记火警。离线优先于火警，故障和其他分项告警优先于单纯预警。只有初始化时显示「初始化」。

---

## 4. 主机详情

### 4.1 `get_host_data(hid)`

`hid` 为 0–255 的整数或对应十进制字符串。编号无效或主机未知时返回 `{}`。已知主机离线仍会返回详情。页面核对 `selectedHostInfo.hostId` 与 URL 中的 `hid`，并在标题和操作确认中显示主机名。

| 字段 | 说明 |
|------|------|
| `selectedHostInfo` | 包含 `hostId`、`hostname`、`status`、`isOnline`、`hasBoardStatus`、`lastUpdateTime`（主板）和 `lastFrameTime`（任意有效上报） |
| `selectedHostInfo` 的计数 | `onlineSensors`、`onlineSubboards`、`faultCount`、`alertCount`、`alertLevel` 与总览一致。`problemCount` 统计告警、故障明细行，排除初始化提示。同一探测器可有多条明细 |
| `currentHostFaults` | 每项有 `name`、`description` 和 `level`（`warning`、`fault` 或 `info`）。合并当前事件、有效探测器和分区状态。主板报告的台数多于已知设备时补充「主板汇总」 |
| `detectors` / `subboards` | 按 `detectorId` / `subboardId` 排序。每行有 `isOnline`、`hasStatus`、`lastUpdateTime`。`signalStrength` 取自固件在线倒计数，不能按信号百分比解释 |
| `isAutoMode` / `inputsStatus` / `outputsStatus` | 对应主板模式、输入、输出。模式 `true` 表示自动，`false` 表示手动，`null` 表示未知 |
| `fireStatus` | 取 `0x01 Data[5]` 的 bit 3、4（第 4、5 路）。两位同为 1 显示「开启」，同为 0 显示「关闭」，不同显示「不一致」，主板状态无效显示「未知」 |
| `fireExtinguishers` | 为兼容旧页面保留，当前固定返回 `[]`。旧版依据本会话 MCU `0x10` 事件识别 `[{id, name, on}]`，不从历史恢复分路。该版主板仅上报整组动作，页面使用 `fireStatus` |

探测器状态、测量值和报警位分别依赖 `0x03`、`0x04`、`0x05`，各自超过 10 秒失效。分别检查 `hasStatus`、`hasValues`、`hasAlarms`。`0x03` 的五个分项值按 bit 0、1、2 依次表示低、中、高报警，允许同时置位。`alarmFlagsActive` 为真时，独立的 `0x05` 标志也能让设备行显示报警。测量值无效时 `temperature`、`co`、`smoke`、`voc`、`hydrogen` 显示「—」。分区离线时 `inputs` 与 `outputs` 为空数组。收到设备离线事件时立即作废该设备读数。

---

## 5. 控制

### 5.1 `send_host_control(hostid, command, param1=0, param2=0, revision=None)`

控制面板只使用此接口。扩展 ID 为 `0x02 | board_id | 0xF5 | 0`（按字节排列）。`Data[1..7]` 均为 0。`param1`、`param2` 必须为 0，拒绝单路控制、`lock` 和 `trigger`。旧 `control_dc` 接口已移除。

| command | Data[0] | 操作 |
|---------|---------|------|
| `manual` / `auto` | `0x00` / `0x01` | 切换到手动 / 自动模式 |
| `fire_on` / `fire_off` | `0x02` / `0x03` | 设置 / 撤销整组远程启动请求 |
| `reset` | `0x06` | 请求主板复位，重启期间通信可能中断 |

### 5.2 控制限制与结果

`selectedHostInfo` 返回以下禁用原因，空字符串表示该项未限制。后端在发送前重新判断。

| 字段 | 判定 |
|------|------|
| `controlBlockedReason` | 未连接 PCAN、主机离线、本次连接未唯一确认目标主机或主板状态无效时，禁止全部控制 |
| `fireBlockedReason` | 在通用限制基础上，自动模式禁止远程启停灭火 |
| `fireStartBlockedReason` | 另禁止在输出未知、两路不一致或已开启时启动。仅在确认输出关闭时允许启动 |
| `controlRevision` | 当前主机的操作版次。页面确认时传为第 5 个参数，不写入 CAN。模式、火警位、输出、现场按键、指令或连接上下文变化时，原确认失效 |
| `controlReasons` | 按命令名返回禁用原因。页面和实际发送前都使用这组限制 |
| `controlPending` / `controlFeedback` | 等待回读的命令名或 `null`，以及当前操作提示。刷新页面不清除等待 |

页面要求核对主机、单机接线和现场条件并二次确认。`status: "error"` 时查看 `message`。**`status: "success"` 只表示 CAN 发送调用成功**。上位机不提前改写模式或输出，也不补写操作历史。旧四参数调用仍做相同发送检查，但无法比对页面版次。

- 初连、重连或主板状态过期后，至少观察两次有效主板上报，首尾间隔不小于 0.8 秒。未发现第二台不能证明物理隔离。
- 使用单调时钟，仅接纳提交之后、10 秒内的本机 `0x01` 作为模式或输出回读。等待时拒绝重复和冲突操作。等待启动时，仍可在单机、手动、通信正常且重新确认后主动关闭。不自动补发或切换模式。
- 本进程发出过启动且尚未确认撤销，禁止再启动或切模式。即使先前两路均关，也要主动撤销后至少 1 秒再看回读。超时不自动解锁该风险。回读仅说明主板报告的输出。
- 现场急停按键事件会限制启动和模式切换。现场急启事件会限制重复启动。按键记录依据本进程实际收到的 `0x10`，不会从 D6 推断。急停、急启、远程请求、剩余延时均无独立实时状态回传。不可假定配置的灭火延时有效。
- 复位观察到至少 3 秒主板状态中断再重新上报后，只提示通信恢复，仍需核实重启。迟到帧会更新现场状态，但不会把已超时的请求改判为成功。

---

## 6. 历史记录

### 6.1 `get_history(main_board_id, limit=50)`

后端按写入顺序返回当前主机最近 `limit` 条记录。详情页按时间倒序显示最近 50 条。「查询记录」一次读取最多 2000 条，可按本地日期、事件类型、设备、关键词或事件 ID 筛选，每页 30 条。查询期间保留快照，点击「刷新」重新读取。

`time` 为上位机首次记录该事件的时间。故障和警报发生时即加入历史，恢复或复位时保留原时间并在原记录补充 `resolvedTime`，悬停时间字段可查看解除时间。历史不作为重连后现场状态的依据。对于保留原始载荷的旧版未识别文案，读取时按已知事件码兼容显示，不需要手工清空历史。

### 6.2 `load_history_file(main_board_id, limit=200)`

兼容旧前端，与 `get_history` 一样读取内存数据。历史文件由后端统一管理。

### 6.3 `save_history_file(main_board_id, records)`

兼容旧前端，调用会覆盖指定主机的整份历史。新页面不应将筛选结果或当前分页回写。

后端先写临时文件，再用 `os.replace` 原子替换 `data/history.json`。文件按主机 ID 存储，格式为 `{ "1": [ {...}, ... ], "2": [ ... ] }`。

---

## 7. 笔记

### 7.1 `save_notes(title, content)` → `{"status":"success"}` / error  

### 7.2 `get_notes()` → `{ "title": "...", "content": "..." }`

---

## 8. 调试

### 8.1 `get_latest_frame()`

从内部队列取出一帧已解析的 CAN 数据。示例返回值如下。

```json
{ "has_frame": true, "frame": { "frame_type": 1, "main_board_id": 5, "sub_board_id": 0, "data": [0,1,2,3,4,5,6,7] } }
```

或 `{ "has_frame": false, "frame": null }`。

---

## 9. CAN 帧约定

扩展 ID 按字节排列为 `cmd | board_id | 0xF5 | ex_id`。接收端检查扩展帧、固定字节和 8 字节长度，丢弃错误帧、远程帧以及 `0x02` 且 `ex_id=0` 的下行控制帧，避免将其误判为分区或主机心跳。

| frame_type | 含义 |
|------------|------|
| `0x01` | 主板状态。`Data[0..4]` 为在线探测器数、在线分区数、故障数、警报数、最高等级。`Data[5..7]` 为输出、输入、自动/手动 |
| `0x02` | 分区控制器。`ex_id` 从 1 开始。`Data[0]` 为在线倒计数，随后为两路输出和三路报警输入 |
| `0x03` / `0x04` / `0x05` | 探测器状态、测量值、报警位 |
| `0x10` | `Data[0..3]` 依次为 `param0`、`param1`、事件 ID、事件类型。分区报警类型 1，`param0=33`（十进制），事件 ID 为分区号 × 3 + 输入下标（0–2） |

---

## 附录 A：现场使用边界

1. **多主机仅监看。** 当前固件的 CAN2 控制处理未按目标主机号隔离。本次连接发现过多台主机后，即使只剩一台在线也禁止控制。只收到一台上报无法排除同总线还有未上报的主机，操作前仍需确认实际接线。
2. **灭火输出仅反映主板上报的继电器状态。** 现场紧急启动可能维持输出。手动模式下，远程启动请求可能在现场急停后仍然有效，也可能在重新切入手动时生效。不要把关闭请求或输出回读当作现场装置已停止的证明。
3. **晚接入时可能缺少事件明细。** 周期帧可补充当前状态和数量，无法还原错过的 `0x10` 及原始发生时间。分区触发的显示与统计由上位机完成，固件的联动、延时和启停逻辑保持原样。

---

## 附录 B：前端封装示例

```js
const api = window.pywebview.api;

export async function Api_SearchPcan() {
  return await api.search_serial_ports();
}
export async function Api_Connect(channel) {
  return await api.connect_serial_port(channel);
}
export async function Api_GetAllHosts() {
  return await api.get_all_hosts();
}
export async function Api_GetHostData(id) {
  return await api.get_host_data(id);
}
export async function Api_HostControl(hostid, command) {
  return await api.send_host_control(hostid, command, 0, 0);
}
export async function Api_GetHistory(hostid, limit = 50) {
  return await api.get_history(hostid, limit);
}
```
