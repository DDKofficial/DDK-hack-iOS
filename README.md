# HakiOS on Xiaomi MIX 4 (`odin`)

小米 MIX 4（Snapdragon 888+ / SM8350，Adreno 660）的 HakiOS 实验移植。项目公开设备配置、内核和用户态改动、UEFI 平台改动与实机诊断记录。当前是开发快照。

已有实机进入桌面的记录。`rescue35` 实测可滑动、打开设置及返回桌面，仍有卡顿。`rescue45/46` 的 GPU 对照已打包，`rescue45` 的 OTG 启动没有到达可测桌面的状态。最新已核对的异常发生在 UEFI 阶段（2026-11-24，`usb-host48`）。GPU 稳定性待验收，Wi‑Fi 尚未开始。

- [源码来源与复现边界](docs/SOURCE-AND-BUILD.md)
- [设备实测与下一步](docs/STATUS.md)
- [GitHub 上传清单](UPLOAD.md)
- [上游许可证和声明](licenses/)
- [NOTICE：许可证映射与保留声明](NOTICE)

设备端测试使用 `fastboot boot` 临时加载实验镜像。历史 `userdata` 原始写入方案覆盖 Android `/data` 的底层区间，请勿用该方案复现实验。
