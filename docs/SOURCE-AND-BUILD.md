# 源码来源与复现边界

这是从实验检出目录导出的开发快照。上游仓库与提交见 `manifests/upstream-commits.txt`，提交号来自本地 Git 对象。六份编号 Git 补丁均已对对应基准通过 `git apply --check`，四份 HakiOS 补丁也已验证可同时应用。两份 Mesa 补丁已在 25.0.7 源码上通过试应用。整机镜像待完整重建验证。

| 材料 | 目标 |
| --- | --- |
| `patches/01` 至 `04` | `oosexgang/hakios-xnu-kernel`，基准 `63fc2b4633bac3af8e57dadab9f5a8d4cb940438`。内核、用户态、加载器和诊断分别来自实际使用的检出目录。 |
| `device/odin/` | 合并到 HakiOS 的 `devices/odin/`。部分配置注释来自移植早期，当前进度以 [实测状态](STATUS.md) 为准。 |
| `patches/05-mu-silicium.patch`、`uefi-overlay/` | Mu-Silicium，基准 `e51cd877e31c8fbb322032dc4cb6715e83d25ad3`。补丁修改已有文件，overlay 按相对路径添加新文件。 |
| `patches/06-mu-basecore.patch` | Mu-Silicium 的 `Mu_Basecore` 子模块，基准 `cfb93724a06ff86ff5ba971413368a7809ee42a5`。 |
| `patches/odin-*.patch` | Mesa 25.0.7，按 HakiOS 的 Mesa 集成流程应用，涉及 A660 binning 和 restore mode。 |

使用独立的干净检出目录，在各仓库根目录执行 `git apply --check /path/to/patch`，随后用 `git apply /path/to/patch` 应用相应编号补丁。Mesa 补丁在源码根目录使用 `patch -p1`。应用前按提交清单核对子模块版本。

`scripts/` 留存历史实验脚本。脚本中的本地 WSL 路径、工具链位置和中间产物引用反映了当时的工作区，换机器须自行配置。USB 探测脚本依赖本地 UEFI `.fd`、从自备 IPSW 生成的 `identity.h` 和 Odin DTB。GPU 回放脚本是打包路径参考，还依赖历史 `pack-any.sh`、`rescue43/44` ramdisk、已构建的加载器与内核，以及本地 APFS 文件。该目录不足以独立复刻历史镜像。源码快照也可能包含实验镜像生成之后的改动，以各镜像清单为准。

完整构建还需要 HakiOS 上游工具链、设备自有固件、UEFI 子模块及板级输入、本地生成的用户态和 APFS。启动镜像、厂商固件、原始设备树和 Apple 系统载荷由使用者在合法取得并核对授权后自行提供。上游许可证按组件保留在 `licenses/`，补丁沿用所修改组件的许可声明。
