# 从一条折线到一张光盘

[返回首页](../README.md) · [制作笔记](../MAKING.md)

## 可直接运行

在仓库根目录使用 Node.js 22.2 或更新版本，无需安装依赖。下面三条命令只操作本地文件，不访问光驱。

```sh
node src/ribbon.cjs --check
node src/ribbon.cjs my-stars.svg
node src/check.cjs
```

- [ribbon.cjs](ribbon.cjs) 将七种折线片段映射到一圈，生成 [stars.svg](stars.svg)。修改片段后请指定新的输出文件名。校验模式把重绘结果与原稿逐字节比较。
- [check.cjs](check.cjs) 复核 [disc.json](../disc.json) 中的几何和哈希记录。如果额外传入成品 ISO 路径，会实际计算整盘与纹样区 SHA-256。

## 供阅读的实现

- [replay.cjs](replay.cjs) 在内存重放本项目的合版步骤，要求原始 v1.4 D5 基线和扇区对齐的图案来源。仓库没有附带这两个大文件。
- [orbit.c](orbit.c) 与 [orbit-windows.h](orbit-windows.h) 是救援桌面的绘制、系统状态和窗口管理逻辑。运行依赖 Slax 会话、X11、Fluxbox、Cairo、Pango、指定目录下的资源和应用启动器。此处只收录核心实现。

## 六枚桌面图标

| 工作台 | 镜像 | 网络 | 状态 | 分区 | 终端 |
| --- | --- | --- | --- | --- | --- |
| ![工作台](01-guide.svg) | ![镜像](02-files.svg) | ![网络](04-net.svg) | ![状态](03-health.svg) | ![分区](06-disks.svg) | ![终端](05-maint.svg) |

[左上角星轨](orbit.svg) · [右下角星芒](start.svg)
