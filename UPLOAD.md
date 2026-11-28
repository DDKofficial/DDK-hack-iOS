# GitHub 上传清单

将本目录中的文件按原层级上传到仓库根目录。随附 ZIP 用于传输，解压后提交其内容即可。`.gitignore` 为隐藏文件，使用 Git 提交时一并纳入。

| 上传位置 | 文件 | 用途 |
| --- | --- | --- |
| 仓库根目录 | `README.md`、`UPLOAD.md`、`.gitignore`、`.gitattributes` | 项目介绍、上传清单、二进制忽略规则和换行符保护 |
| 仓库 | `device/` | MIX 4 设备层、SM8350 配置 |
| 仓库 | `patches/` | XNU、触摸、A660、用户态、加载器、Mu-Silicium、Mu_Basecore 和 Mesa 源码差异 |
| 仓库 | `uefi-overlay/` | Odin UEFI 平台新增源码和配置 |
| 仓库 | `scripts/` | 诊断、打包参考和校验脚本 |
| 仓库 | `docs/` | 上游版本、构建依赖、实测现象及摘录 |
| 仓库 | `licenses/` | 上游许可文本和第三方声明 |
| 仓库 | `manifests/` | 上游提交 ID、实验参数、镜像大小和 SHA-256 清单 |

## 本地构建产物

- `xnu-odin-rescue35.img.img`、`xnu-odin-rescue45.img.img`、`xnu-odin-rescue46.img.img`、`xnu-odin-usb-host47.img`、`xnu-odin-usb-host48.img` 是历史实验镜像。先单独核对其中 Qualcomm/Xiaomi 固件和其他载荷的再分发授权。若授权明确且决定对外提供，按实验版本发布为 GitHub Release 附件，并附 `manifests/local-artifacts.tsv` 对应的校验值和 `docs/STATUS.md` 的实测状态。
- `system-gl.apfs` 约 2.46 GiB，包含系统用户态，留在本地。`root*.apfs`、IPSW、厂商 DXE/固件、原始手机 DTB、分区转储和崩溃照片也留在本地。公开包只包含必要的诊断摘录和校验信息。
