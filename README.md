# 百安消防主板固件 · STM32F205

这里保存交接版 `Stm32f205_CUSOR` 的主板应用工程。与之配套的 PC 主站代码在 [pw_dev 分支](https://github.com/Wayneplp/Fire_UI-main/tree/pw_dev)。两个分支的提交历史彼此独立。

本分支基于 [firmware-stm32f205 交接备份](https://github.com/Wayneplp/Fire_UI-main/tree/firmware-stm32f205)，只调整主板打印路径。公开副本已替换现场配置，不能直接用于现场恢复。旧固件镜像、引导程序、独立分区板工程、设备 Flash 配置和联动表均不在此分支。

## 打印修复与验证

- 保留 UART5 的 115200、8N1 和原 GBK 文本。DMA 从独立缓冲区读取，避免函数返回或下一条记录改写正在发送的数据。等待上一次传输有超时限制。
- 每次自检重新生成编号列表，按 28 列分行，完整保留每个编号与“号”。打印队列使用 16 位计数和索引，覆盖原有 300 个槽位。没有匹配模板的事件不重复打印上一条内容。
- 默认按支持中文的 ESC/POS 打印机处理。每张自检单、每批打印日志开始时，以及检测到 DMA 异常后的下一笔发送前，使用 `1B 40 1C 26 1C 53 00 00` 初始化、启用多字节模式并把汉字左右间距设为零。此命令不切换打印机内部字库。型号和指令兼容性仍需实机确认。若设备不支持这组指令，在 Keil 的 C/C++ 宏定义中加入 `PRINTER_USE_ESC_POS=0` 后重编即可只发文本。
- 在装有 Python 3 和支持 GBK 的 GCC 的主机上执行 `py -3 tests/test_printer.py`。脚本提取打印函数，模拟 DMA 和自检任务，分别核对两种模式的字节流、连续自检、两批各 300 条日志、超时与异常恢复。测试不会访问设备。
- DMA 提交成功只代表固件已安排发送。传输中断后不会自动重打已提交的半行。实机验证时可对照连续两张自检单和一批日志，检查中文、日期、英文 ID、连续编号及换行。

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

使用 ARMCC 命令行分别构建交接备份、修复版和纯文本版。每次均编译 41 个 C 文件和 1 个启动汇编文件，完成链接，导出并比对 BIN 和 HEX。各版本均为 0 错误，保留交接工程已有的 3 条编译警告（`swgPrt1.c`）和 2 条链接警告（`L6969W`，固定地址 `0x08025000`、`0x08025400`）。未进行实机烧录或联动测试。

## 公开副本与原始工程的区别

- Wi-Fi 凭据、调试网络地址、升级地址、设备标识及相应示例已替换或移除。涉及 `swgESP8266.c/.h`、`swgBoard.c`、`swgUnit1.c`、`4G.c`、`main.c`、`signal.c` 和 `iap.c`。网络配置使用占位值。恢复部署配置时应以私有备份为准，避免把实际值提交到公开仓库。
- 除打印修复和上述配置外，其余工程文件保留原字节，包括启动汇编、库文件和工程配置。部分 C 文件采用 GBK，编辑时请保留原始编码，避免改变打印机收到的中文数据。
- `SHA256SUMS` 记录本分支公开工程的 132 个文件，路径相对于仓库根目录。使用支持 SHA-256 清单的工具可验证下载内容。
