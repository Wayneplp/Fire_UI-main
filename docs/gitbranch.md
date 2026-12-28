# Fire_UI-main 分支指南

[GitHub 分支列表](https://github.com/Wayneplp/Fire_UI-main/branches) · [问题与联调清单](./TODO.md)

**改上位机选 `pw_dev`，改配置工具选 `Config_UI-main`，查原始主板程序选 `firmware-stm32f205`。** 验证某个硬件问题时，按下表选择对应的固件修复分支。

仓库里有三套程序。上位机负责监控和发送控制请求，配置工具负责设置参数和联动关系，下位机固件运行在 STM32F205 主板上，负责处理输入和驱动输出。分支名链接到当前代码，提交号链接到核对过的代码版本。只更新文档时，联调仍沿用原代码提交号。

## GitHub 分支上传要求

**先确定改哪套程序、从哪个版本开始、推到哪个分支。** 仓库默认打开 `main`，日常上传按下表选择目标。

| 本次工作 | 开发起点 | 推送目标 |
| --- | --- | --- |
| 更新上位机或项目文档 | `pw_dev` | `pw_dev`。单独试验时可从它新建 `fix/ui-<问题>` |
| 修复配置工具 | `Config_UI-main` | `fix/config-<问题>` |
| 新增下位机单项修复 | 原始固件 `firmware-stm32f205`，核对提交 `7783714` | `fix/stm32f205-<问题>` |
| 继续修同一个问题 | 已有修复分支的最新提交 | 原修复分支，保持修复范围不变 |

### 如何避免混入其他修复

- **下位机一个问题一个分支。** 例如，继续完善急停就向 `fix/stm32f205-remote-stop` 追加提交。继续修普通灭火延时就用 `fix/stm32f205-fire-delay`。新增其他单项修复时从 `7783714` 另开分支。
- **检查基线到分支末端的全部差异。** 即使最后一个提交只改了急停，前面也可能已包含打印、消音等改动。发现混入其他修复时，先从正确基线重新整理。需要联合验证时另建集成分支，列明纳入的提交，保留各单项分支。
- **保留原始版本。** 日常开发不改 `main`、`Fire_UI_v1` 和 `firmware-stm32f205`。保持上位机、配置工具、下位机各自独立。GitHub 出现 `Compare & pull request` 提示时，无需为了消除提示而合并分支。

### 每次上传的核对步骤

1. **确认目标。** 核对仓库 `Wayneplp/Fire_UI-main`、当前分支和远端同名分支。若远端已有新提交，先核对差异，避免覆盖他人的工作。
2. **限定提交范围。** 逐个暂存并复查文件和差异。公开仓库不上传现场配置、设备标识、密码、运行日志、私有备份或本地编译产物。提交说明写清改了什么。
3. **验证改动。** 文档核对链接和提交号。上位机、配置工具运行相关测试。固件同步更新 `SHA256SUMS`，用 Keil 编译并运行对应离线测试。尚未实机验收的项目在 [TODO.md](./TODO.md) 保持未勾选。
4. **只推指定分支。** 先模拟推送，确认只更新目标分支，再推到远端同名分支。日常推送不用 `--all`、`--mirror` 或强制覆盖。确需重写历史时，先取得明确授权、备份旧提交，并用 `--force-with-lease` 指定核对过的旧提交。
5. **核实结果。** 核对本地与 GitHub 的提交号，检查是否误推其他分支。新增分支或更换验收版本时，在 `pw_dev` 同步维护本指南和 [TODO.md](./TODO.md)，记录用途、验收提交及待测项。

## 上位机

| 分支 | 核对提交 | 用途 |
| --- | --- | --- |
| [`pw_dev`](https://github.com/Wayneplp/Fire_UI-main/tree/pw_dev) | [`aeda817`](https://github.com/Wayneplp/Fire_UI-main/commit/aeda817d8cbb7e893813815f3edca415dab54bbd) | 日常开发和联调使用的主站。包含监控界面、CAN 通信、事件历史、灭火总开关和控制保护。 |
| [`main`](https://github.com/Wayneplp/Fire_UI-main/tree/main) | [`689ba6f`](https://github.com/Wayneplp/Fire_UI-main/commit/689ba6f09811121c50344475069f07e555ff18b9) | GitHub 默认打开的上位机版本。保留作旧版对照，尚未包含 `pw_dev` 的最新监控和控制改动。 |
| [`Fire_UI_v1`](https://github.com/Wayneplp/Fire_UI-main/tree/Fire_UI_v1) | [`bb3a718`](https://github.com/Wayneplp/Fire_UI-main/commit/bb3a7182cfeefdaa0ddc79a8b9d0f738e43873c7) | 较早的上位机 V1 快照。排查旧版本行为、比较早期界面和通信实现时使用。 |

## 配置工具与原始固件

| 分支 | 核对提交 | 用途 |
| --- | --- | --- |
| [`Config_UI-main`](https://github.com/Wayneplp/Fire_UI-main/tree/Config_UI-main) | [`828a27f`](https://github.com/Wayneplp/Fire_UI-main/commit/828a27ffa7381951a05cb6bd161d990eb7ecffde) | 电脑端配置软件，用于设置设备参数、输入输出映射和联动表。排查分区编号、按钮绑定、保存和下发问题时看这里。 |
| [`firmware-stm32f205`](https://github.com/Wayneplp/Fire_UI-main/tree/firmware-stm32f205) | [`7783714`](https://github.com/Wayneplp/Fire_UI-main/commit/7783714dab8c743f65ece9027483d820a7def2d2) | 交接时的 STM32F205 主板应用工程和 Keil 构建依赖。用于复现原始行为、比较修复差异。公开版已脱敏，不含现场 Flash 联动表。 |

## 下位机单项修复

这七个分支都以 `7783714` 为共同起点，分别验证不同问题。**目前没有合并全部修复的固件分支。** 例如，测试急停版时，不能同时用它验收打印修复。

| 分支 | 核对提交 | 用途 |
| --- | --- | --- |
| [`fix/stm32f205-host-isolation`](https://github.com/Wayneplp/Fire_UI-main/tree/fix/stm32f205-host-isolation) | [`b2e5d27`](https://github.com/Wayneplp/Fire_UI-main/commit/b2e5d27a601941743b5abf8d414942e76b2a92d9) | **多主机控制隔离**。CAN2 只执行发给本机且格式正确的控制命令，主板和分区的状态上报不会触发控制。上位机发现多主机后仍只允许监看。 |
| [`fix/stm32f205-fire-delay`](https://github.com/Wayneplp/Fire_UI-main/tree/fix/stm32f205-fire-delay) | [`eddc9b9`](https://github.com/Wayneplp/Fire_UI-main/commit/eddc9b970197ea759f29ba8423f8ff8c5d3d8ff8) | **普通灭火延时**适用于主板 4、5 路。按已确认的 0～90 秒计时，撤销后重新启动会从头计时。紧急启动不额外等待。 |
| [`fix/stm32f205-zone-linkage`](https://github.com/Wayneplp/Fire_UI-main/tree/fix/stm32f205-zone-linkage) | [`a35d0f6`](https://github.com/Wayneplp/Fire_UI-main/commit/a35d0f6420130775e2ebb7f2925586e814bb6636) | **分区报警输入**触发后的日志与联动。手动模式只报警，自动模式按原表联动，两种模式都记录报警。也修复了屏幕普通保存 `0x68` 误置复位标志的问题。 |
| [`fix/stm32f205-emergency`](https://github.com/Wayneplp/Fire_UI-main/tree/fix/stm32f205-emergency) | [`29a6421`](https://github.com/Wayneplp/Fire_UI-main/commit/29a6421c439db3db6ebcb3752ea55a90d4ea5d5e) | **实体紧急启动**与分区输出。独立启动键和主机启动键分别按已有绑定控制分区，两种模式均适用。现场绑定情况需另行读表核对。 |
| [`fix/stm32f205-remote-stop`](https://github.com/Wayneplp/Fire_UI-main/tree/fix/stm32f205-remote-stop) | [`a5beac1`](https://github.com/Wayneplp/Fire_UI-main/commit/a5beac1ae04b7bfde4a6c613717b9a88feb15c75) | **上位机远程启动后按实体急停**。两个急停键均可撤销远程请求并关闭主板 4、5 路。按住急停时手报不能解锁，松开后重新按手报可按原规则解除。 |
| [`fix/stm32f205-mute`](https://github.com/Wayneplp/Fire_UI-main/tree/fix/stm32f205-mute) | [`465f026`](https://github.com/Wayneplp/Fire_UI-main/commit/465f0263655ae9fc1f65065f05bc3c6c34ad209a) | **消音灯亮但又响铃**。同一事件重复上报保持消音，出现新火警、气体报警或故障时恢复提示。 |
| [`fix/stm32f205-printer`](https://github.com/Wayneplp/Fire_UI-main/tree/fix/stm32f205-printer) | [`b04904f`](https://github.com/Wayneplp/Fire_UI-main/commit/b04904ffca294eb07752e277fe77f68532b6f4cb) | **打印乱码和复位漏单**。包含自检单、日志打印修复，以及面板或触摸屏复位后待发日志续打。 |

### 联调时如何核对版本

- **多主机隔离**使用 `b2e5d27`。同一总线上各主板的地址须在 0～20 范围内且互不重复。0 只匹配 0 号主板。旧固件仍可能误响应发给其他主板的命令。
- **普通灭火延时**使用 `eddc9b9`。延时设置使用独立的保存路径，其他设置沿用原版逻辑。分区板输出不使用这项计时，主板输出已吸合后的远程急停另用 `a5beac1` 验收。
- **远程急停**使用独立版 `a5beac1`。旧记录中的 `15c0d66` 是拆分前的累计版本，包含其他功能改动。
- **打印**使用 `b04904f` 可同时验证乱码和复位续打。较早的 `5a4ac34` 只包含打印乱码等首轮修复。
- 以上固件已有离线验证记录。现场验收按 [TODO.md](./TODO.md) 记录实际固件提交号、硬件接线与测量结果。软件上报的输出状态不能证明灭火装置的实际动作。
