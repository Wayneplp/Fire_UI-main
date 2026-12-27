# 百安消防主板固件 · STM32F205

这里保存交接版 `Stm32f205_CUSOR` 的主板应用工程。与之配套的 PC 主站代码在 [pw_dev 分支](https://github.com/Wayneplp/Fire_UI-main/tree/pw_dev)。两个分支的提交历史彼此独立。

本次归档保留了交接时的打印、CAN 通信和继电器控制逻辑，未实施故障修复。公开副本已替换现场配置，不能直接用于现场恢复。旧固件镜像、引导程序、独立分区板工程、设备 Flash 配置和联动表均不在此分支。

## 工程入口

| 位置 | 内容 |
| --- | --- |
| [STM32F205M.uvprojx](STM32F205M.uvprojx) | Keil µVision 工程，目标为 `STM32F2XX`，芯片为 `STM32F205RGTx` |
| [USER/STM32/Main](USER/STM32/Main) | 入口、启动汇编、按键与自检、信号处理 |
| [USER/STM32/McuHal](USER/STM32/McuHal) | 串口、CAN、触摸屏、继电器、4G 和任务调度 |
| [USER/swgLIB](USER/swgLIB) | 历史记录、打印队列、系统时间和调度库 |
| [USER/STM32/stLIB](USER/STM32/stLIB) | 外设头文件及工程依赖的 `STM32F20xR.LIB` |
| [USER/iap](USER/iap) | 应用侧升级逻辑 |
| [RTE](RTE) | 工程所用组件头文件 |

## 构建

1. 交接环境使用 Keil µVision 5、ARM Compiler 5.06 update 5（build 528）、Keil.STM32F2xx_DFP 2.9.0 和 ARM.CMSIS 5.0.1。
2. 从本目录打开 `STM32F205M.uvprojx`，选择 `STM32F2XX`。工程使用 MicroLIB。目标内存配置中的应用区起始地址为 `0x08020000`。保留工程原有的存储区选择。
3. 在本机工程副本的 **Options for Target → User → After Build/Rebuild** 中检查 `fromelf.exe` 的位置。交接工程使用原开发机的绝对路径。在路径不同的电脑上，链接成功后也可能无法生成 BIN 文件。也可以在配置好 ARMCC 路径的命令行中从工程根目录执行下列导出命令。

```text
fromelf.exe --bin --output=bin/user.bin tempOut/STM32F20xR.axf
```

首次归档时已在隔离目录以 ARMCC 命令行完成 41 个 C 文件和 1 个启动汇编文件的编译、链接与 BIN 导出。链接器保留了交接工程已有的两条 L6969W 警告，涉及 `0x08025000` 和 `0x08025400` 两处固定地址段。未进行实机烧录或联动测试。

## 公开副本与原始工程的区别

- Wi-Fi 凭据、调试网络地址、升级地址、设备标识及相应示例已替换或移除。涉及 `swgESP8266.c/.h`、`swgBoard.c`、`swgUnit1.c`、`4G.c`、`main.c`、`signal.c` 和 `iap.c`。网络配置使用占位值。恢复部署配置时应以私有备份为准，避免把实际值提交到公开仓库。
- 其余工程文件保留原字节，包括启动汇编、库文件和工程配置。部分 C 文件采用 GBK，编辑时请保留原始编码，避免改变打印机收到的中文数据。
- `SHA256SUMS` 记录首次归档时公开工程的 132 个文件，路径相对于仓库根目录。使用支持 SHA-256 清单的工具可验证下载内容。
