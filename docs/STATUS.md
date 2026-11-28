# 实机状态

以下记录来自 `odin` 实机与构建清单。最后一次纳入的实机试验是 2026-11-24。

| 试验 | 实机或构建结果 |
| --- | --- |
| `rescue34` | 能滑动、点击并打开设置。该轮 RB 寄存器表达式有位移错误。 |
| `rescue35` | 修正 A660 RB 寄存器为 `0x816`。用户实测滑动、设置与返回桌面可用，仍有些卡。 |
| `rescue41` | GL 渲染器 `FD660`。100 帧后已记录的 2360 次慢 `glFlush` 中，中位数 45.1 ms，90 分位数 100.8 ms。243 次至少 100 ms 的停顿里，12 次与采到的慢内核 GPU 请求时间重叠。这组统计仅覆盖已记录的慢样本。 |
| `rescue45/46` | 已校验共用的 loader、内核和系统镜像。两组都使用手势回放，`rescue46` 给 SpringBoard 设置 `GALLIUM_THREAD=false`。没有可比较的实机 A/B 结果。 |
| `usb-host47`，电脑数据线对照 | 进入 UEFI 加载器。60 秒内每次采样均为 `HC=0 USB=0 disk=0 FAT=0`，随后走复位路径。 |
| `usb-host48`，OTG | 2026-11-24 21:32（UTC+8）Fastboot 接受临时启动，21:34 照片记录 UEFI Data Abort，用户手动重启。回读 `logdump` 与先前数据线对照逐字节相同。 |

## UEFI 异常摘录

```text
ELR = 0xA6B83FC0
LR  = 0xA6B842C4
ESR = 0x96000006
FAR = 0x21
Data abort: Translation fault, second level
ASSERT [ArmCpuDxe] CpuExceptionHandlerLib.c(438)
```

回溯可见 `DxeCore`、`ShmBridgeDxeLA` 和 `ScmDxeLA`。断言来自异常处理过程。读回的日志没有 `usb-host48: loader entry`，尚无该轮加载器入场落盘证据。故障指令所属模块及 OTG 的触发关系仍待确认。原厂 Android 可识别同一 OTG 与 U 盘。

接下来的实机顺序是运行同一 `usb-host48` 镜像的无 OTG 对照，定位 UEFI 停点，确认控制器、磁盘、FAT 和 APFS 首块可读，再跑 `rescue45/46`。GPU 对照以同一组八次横滑、慢 `glFlush` 次数、无出帧区间和交互反馈为准。Wi‑Fi 等 GPU 验收后开始。
