# NickelDissolve · Clara Colour

Kobo Clara Colour 原生阅读器的 12 分区翻页动画。点击屏幕左侧，画面从左往右刷新，点击右侧则从右往左刷新。水平滑动时，刷新方向跟随手指。

[下载最新版本](https://github.com/qk740/NickelDissolve-Clara-Colour/releases/latest) · [配置文件](config) · [更新记录](CHANGELOG.md) · [上游项目](https://github.com/nicoverbruggen/NickelDissolve)

这是基于 NickelDissolve v0.7 的独立社区版本。实测环境为 **Kobo Clara Colour、固件 4.46.23852、原生阅读器竖屏**，覆盖文字书、黑白漫画和彩色漫画。其他机型、固件和横屏未经验证。KOReader 使用自己的刷新机制。

## 安装或升级

1. 备份设备数据。如果已经装过 NickelDissolve，请另外保存旧安装包和原配置。这个版本会覆盖同名插件。
2. 在 [Releases](https://github.com/qk740/NickelDissolve-Clara-Colour/releases/latest) 的 **Assets** 下载文件名以 **Clara-Colour-zones** 开头的 ZIP。解压外层 ZIP，保留里面的 **KoboRoot.tgz** 原样。GitHub 自动生成的 Source code 仅供编译。
3. 用 USB 连接 Kobo，显示隐藏文件。确认设备的 `.kobo` 目录内没有待安装的 KoboRoot.tgz。若已有该文件，请先完成原来的更新。
4. 按下表复制两个文件，缺少的配置目录可以手动创建。文件名 config 没有扩展名。
5. 安全弹出 Kobo，等待安装和重启完成。打开图书连续翻几页，观察效果。

| ZIP 中的文件 | 设备上的完整路径 |
| --- | --- |
| config | KOBOeReader/.adds/nickel-dissolve/config |
| KoboRoot.tgz | KOBOeReader/.kobo/KoboRoot.tgz |

**两个文件都要复制。** 安装包只包含插件、说明和卸载标记。配套配置负责启用 12 分区和触控方向。升级时若需要保留个人设置，请先对照新版配置合并。

## 使用与调整

在阅读设置中切换 **Page turn animations** 即可开关动画。手动修改配置后请完整重启。

| 配置 | 作用 |
| --- | --- |
| nds_mode:sweep | 开启动画。改为 off 可停用 |
| nds_direction:touch | 点击时从触摸侧起刷，横滑跟随手指，手势不明确时按翻页方向判断 |
| nds_colour_zones:1 | 启用 Clara Colour 专用的 12 分区路径，包括匹配的灰阶页 |
| nds_strips:12 | 通用动画路径的分区数。专用路径固定 12 条 |
| nds_delay_us:10000 | 基础间隔 10 毫秒，边缘稍慢、中间稍快。驱动耗时会影响实际速度 |
| nds_debug_cfa_skip:0 | 保留色彩处理 |
| nds_log:0 | 默认关闭详细日志。排查时可改成 1，复现后恢复 0 |

插件把匹配的 1072 × 1448 翻页请求拆成 12 条，内部分界按 48 像素对齐。匹配的刷新请求使用驱动的 NTX_SF 色彩映射，减少分区接缝。电子纸仍有可能出现残影、色差或闪烁。开书、唤醒后的部分刷新和系统维护全刷会沿用原生行为。分区提交或等待失败时，插件交还原请求并暂停分区直到重启。

## 排查与卸载

- **没有动画**　核对两个文件的位置、阅读设置开关和固件版本，从第二次连续翻页开始观察。
- **出现竖线或残影**　先关闭动画对比同一页。反馈问题时请说明机型、固件、内容类型、翻页方向以及竖线是否持续。详细日志在 .adds/nickel-dissolve/nickel-dissolve.log，公开前请删去设备标识及个人信息。
- **回退**　用原来的安装包和配置重新执行安装步骤。
- **卸载**　先备份配置，删除设备上的 .adds/nickel-dissolve/uninstall 文件并重启。NickelHook 会移除插件和配置。

## 从源码构建

仓库已包含 NickelHook。Windows 上使用 PowerShell 和支持 Linux 容器的 Docker 或 Podman，在仓库根目录执行以下命令之一。

~~~powershell
.\build-zones.ps1
.\build-zones.ps1 -Engine podman
~~~

脚本使用 ghcr.io/pgaskin/nickeltc:1.0，输出 artifacts/KoboRoot.tgz。安装时搭配仓库根目录的 config。

仅运行模拟测试需要支持 C++11 的 g++。在 Bash 下执行以下命令可测试分区覆盖、手势方向、刷新参数和故障回退。

~~~bash
set -eu
g++ -std=gnu++11 -Wall -Wextra -Werror test/zones.cpp -o zones-test
./zones-test
for wf in 2 3 4 9 10 11; do
  for i in $(seq 1 23); do
    ./zones-test "$i" "$wf"
    ./zones-test "$i" "$wf" complete
  done
done
~~~

## 来源与许可

- [NickelDissolve v0.7](https://github.com/nicoverbruggen/NickelDissolve/tree/3449254ef098a4360ff5264abc34cda92f994de4) · Nico Verbruggen
- [NickelHook](https://github.com/pgaskin/NickelHook/tree/de76894806e4f8a26048b4c9a7370493e68d671d) · Patrick Gaskin

保留上游 [MIT 许可](LICENSE) 和 [NickelHook 许可](NickelHook/LICENSE)。本项目与 Kobo 官方无关联。
