<h1 align="center"><img src="src/01-guide.svg" width="42" height="42" align="absmiddle" alt=""> HomeLab Rescue CD</h1>

<p align="center">现实赤石科技—— 700 MB 的 CD-R改造的幽默硬核周边<br>包含定制化 Linux 桌面和四份镜像</p>

![千纸 D5 主题的 Slax 虚拟机实测桌面，左上角为系统状态，右下角为星芒菜单](gallery/desktop.png)

<p align="center"><a href="gallery/">实测图集</a>　·　<a href="src/">桌面与图稿</a>　·　<a href="MAKING.md">制作笔记</a>　·　<a href="disc.json">实盘数据</a></p>

## 按需启动

**从光驱启动时进入Linux桌面。系统运行中插盘则打开虚拟机镜像库。**

> 我特地删除了内存挂载，保留了一点原汁原味，现在弹出光驱系统自动崩溃，**这样你才能知道你用的是光盘**

这里记录了 **v1.4 D5 · 菱星长折线** 从桌面设计到实盘刻录的过程。仓库包含核心源码、矢量图稿和校验工具。

[下载 ISO 生成工具包](https://github.com/luo390/HomeLab-Rescue-CD/releases/latest)　解压后在 Windows x64 上运行 `build.cmd`。需要 Node.js 24 和 7-Zip。工具会从上游下载所需组件，在本机生成完整 ISO，并与实盘读回的 SHA-256 比对。整个过程无需光驱。

## 扣 B 回城

| 从光驱启动 | 传送到其他工具 |
| --- | --- |
| ![启动页](gallery/boot.png) | ![回城菜单](gallery/return.png) |
| 倒计时结束进入 Slax，按 Enter 跳过等待。 | 按 B 或 Esc 选择网络安装、内存检测或文本模式。 |

系统从光盘持续读取文件，使用时要保持光驱连接。已有系统运行时插入光盘，可以直接打开 `HOMELAB_CD`。盘内的 `VM/IMG` 放着 OpenWrt，`VM/ISO` 放着 Alpine、Debian mini 和 netboot.xyz。网络安装需要可用的上游源。

## 反正明天Token重置，连桌面一起定制算了

空闲时只留六枚图标。左上角的星轨接着网络、内存和时钟，右下角的金色星芒负责打开菜单。启动第一个应用时 Dock 才浮起来，最小化后保留图标，全屏时让出屏幕。

| 星芒菜单 | 三个应用最小化后 |
| --- | --- |
| ![星芒菜单展开](gallery/menu.png) | ![悬停在运行状态图标上](gallery/dock.png) |

## 光盘面装饰——纹样与数据面结合

取角色裙摆的纹样做一点设计，具体怎么画就看Astra大人了

| 宏碁 CD-R 实拍 | 成品 ISO 反读 |
| --- | --- |
| ![光盘数据面实拍，边缘可见菱星长折线](gallery/disc-photo.jpg) | ![从成品 ISO 反读的完整外圈](gallery/disc.png) ![菱星长折线局部](gallery/detail.png) |

看实拍图的左上和正下方，折线和菱星就藏在那圈反光里。转一转光盘，换个角度会更明显。放大看 [实拍原图](gallery/disc-photo.jpg) · [整圈反读图](gallery/disc.png) · [120 mm 矢量原稿](src/stars.svg)

想自己改一圈试试？装有 Node.js 就能重绘原稿，无需安装依赖或连接光驱。

```sh
node src/ribbon.cjs my-stars.svg
node src/ribbon.cjs --check
node src/check.cjs
```

## 刻出来以后

| 检查 | 结果 |
| --- | --- |
| QEMU 启动 | BIOS 模拟 USB 光驱、UEFI 均进入桌面，也测试了系统运行中插盘 |
| 实体 CD-R | HP DU8A6SH，选择 10×，写入 8 分 37 秒 |
| 光驱读回 | 359,000 个数据扇区与 ISO 逐字节一致，校验程序重试 0 次 |
| 文件与外圈 | 79 个文件的哈希全部一致，77,608 个纹样扇区另做 SHA-256 校验 |

实体盘做过读取和外观检查。启动测试在虚拟机中完成，尚未验证实体 NAS 从光盘启动。

## 致谢

- [Disc Image Studio](https://github.com/JiaFeiMiao-K-Cat/DiscImageStudio) 提供了光盘图案编码与反读工具。本次使用 v1.8.0。
- 感谢 [Ld-yc 分享的标定参数 #189](https://github.com/JiaFeiMiao-K-Cat/DiscImageStudio/issues/189)。这次试刻的参数与合版过程写在[制作笔记](MAKING.md)里。
- 桌面基于 [Slax](https://www.slax.org/) 和 Fluxbox。感谢 [OpenWrt](https://openwrt.org/)、[Alpine](https://alpinelinux.org/)、[Debian](https://www.debian.org/) 和 [netboot.xyz](https://netboot.xyz/)。

这是独立的个人作品展示。第三方项目的代码、商标与发行包遵循各自的许可。

