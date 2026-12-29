<p align="center">
  <img src="docs/SideFlash.png" width="108" alt="SideFlash 图标">
</p>

<h1 align="center">SideFlash</h1>

<p align="center"><strong>让随航用上高刷，也能让 iPad 成为 Mac mini 的唯一屏幕。</strong></p>

<p align="center">
  <a href="README.md">English</a> ·
  <a href="https://github.com/XiequnWang/SideFlash/releases/download/v1.16.5/SideFlash-1.16.5-arm64.dmg"><strong>下载 v1.16.5 · Apple 芯片 Mac</strong></a> ·
  <a href="https://github.com/XiequnWang/SideFlash/releases/latest">版本记录</a> ·
  <a href="docs/Guide.zh-Hans.md">使用指南</a> ·
  <a href="https://github.com/XiequnWang/SideFlash/issues">反馈问题</a>
</p>

SideFlash 是一款免费开源的 Mac 菜单栏应用。它在 Mac 上创建一块 120 Hz 虚拟屏，再通过[苹果随航](https://support.apple.com/zh-cn/102597)镜像到 iPad。主屏可以继续用自己的刷新率，iPad 上不用装任何软件。

**[1.16.5 更新](https://github.com/XiequnWang/SideFlash/releases/tag/v1.16.5)** · 现在看一眼菜单栏就能分清原生随航、高刷和等待解锁。你还可以让 iPad 锁屏时自动断开随航，解锁后再连回来。

<p align="center">
  <img src="docs/FPS.zh.png" width="46%" alt="USB 测试显示 iPad 接收端帧率">
  <img src="docs/WiFi.zh.png" width="46%" alt="Wi-Fi 测试显示 Mac 编码帧率和视频链路往返时间">
</p>

## 安装

适用于搭载 **Apple 芯片、运行 macOS 14 或更高版本**的 Mac。[下载 DMG](https://github.com/XiequnWang/SideFlash/releases/download/v1.16.5/SideFlash-1.16.5-arm64.dmg)，双击打开，把 SideFlash 拖到「应用程序」后启动。菜单栏里会出现一个 iPad 图标。

**首次打开**　SideFlash 使用本地签名，尚未经过苹果公证。如果 macOS 提示无法验证开发者，确认安装包来自[项目发布页](https://github.com/XiequnWang/SideFlash/releases/tag/v1.16.5)且你信任这个版本后，关掉提示，前往「系统设置 → 隐私与安全性」，找到 SideFlash，点「仍要打开」。[苹果对不同安全提示的说明](https://support.apple.com/zh-cn/102445)

**更新**　从 1.16 开始，可以直接在菜单栏点「检查更新…」。如果只用 iPad 当屏幕，先接回显示器再重启应用。更早的版本安装一次新版 DMG，就能使用自动更新。

<details>
<summary>校验下载文件或自行编译</summary>

把 [SHA-256 校验文件](https://github.com/XiequnWang/SideFlash/releases/download/v1.16.5/SideFlash-1.16.5-arm64.dmg.sha256) 和 DMG 放在同一目录，在终端进入该目录，运行 `shasum -a 256 -c SideFlash-1.16.5-arm64.dmg.sha256`。

如果想自行编译，安装 Xcode 命令行工具后运行以下命令。

```sh
git clone --depth 1 --branch v1.16.5 https://github.com/XiequnWang/SideFlash.git
cd SideFlash
sh Source/make.sh
```

[构建与测试](docs/Contributing.md) · [MIT 许可证](LICENSE)

</details>

## 第一次连接

在 Mac 和 iPad 上登录同一个已开启双重认证的 Apple 账户。先接着主屏，确认能用系统随航把桌面扩展到 iPad。

- **USB**　解锁 iPad，插上数据线，按提示信任这台 Mac。如果没有自动连接，点菜单栏里的「连接 iPad · USB」。
- **Wi-Fi**　拔掉 USB，打开 Wi-Fi、蓝牙和接力，在菜单里选「连接 iPad · Wi-Fi」。如果系统提示镜像冲突，先停用 iPhone 镜像或隔空播放。
- **已经连上随航**　直接点「开启高刷」。想回到原生随航，点「关闭高刷」即可。

<p align="center">
  <img src="docs/iPadStatus.zh.gif" width="624" alt="浅色与深色菜单栏图标。未连接、原生随航、高刷开启、等待解锁、切换中、连接异常。">
</p>

## 常用设置

| 想做什么 | 怎么设置 |
| --- | --- |
| 插线就连上 | 在菜单栏打开「USB 自动连接」。启动应用、插线或唤醒 Mac 时都会尝试连接。看到小锁时，保持插线并解锁 iPad。手动断开会暂停自动连接。 |
| 锁屏时断开 | 在「设置」首页打开「iPad 锁屏时断开随航」。默认关闭，仅在有独立主屏、通过 USB 使用双屏高刷时生效。配合「USB 自动连接」，解锁后就能自动连回来。 |
| 插拔线时切换连接 | 打开「自动切换 USB 和 Wi-Fi」。关闭后，拔线会断开已配对 iPad 的有线随航，仍可手动连接 Wi-Fi。 |
| 调整文字大小 | 打开「设置 → 高刷缩放」。 |
| 记住屏幕位置和颜色 | 「设置 → 高级设置」里的「同步 iPad 位置」和「保持主屏设置」默认开启，后者会检查主屏分辨率、刷新率、HDR 和色彩描述文件。 |
| 隐藏菜单栏图标 | 关闭「在菜单栏显示图标」。从访达或聚焦搜索重新打开 SideFlash，就能回到设置。 |

### Mac mini 只用 iPad 当屏幕

1. 接着显示器，先用 USB 配对一次。打开「USB 自动连接」和「设置 → iPad 单屏」。
2. 保持 Mac 已登录、已解锁且处于唤醒状态。让 iPad 继续连着 USB，只拔主屏视频线。
3. 首次看到桌面时，在 15 秒内点「保留虚拟主屏」。以后 SideFlash 会记住这台 iPad。

开机登录、解锁 FileVault 或恢复桌面时需要接回显示器。[单屏设置和恢复方法](docs/Guide.zh-Hans.md#无线与单屏)

## 实际能跑多少帧？

虚拟屏以 **120 Hz** 运行。iPad 实际显示的帧率取决于屏幕和随航连接。要看到超过 60 FPS 的画面，需要支持 ProMotion 的 iPad。

下面是 Mac mini 通过 USB 连接一台 iPad Pro，滚动画面时测到的接收端帧率。

| 使用方式 | 平均帧率 |
| --- | ---: |
| 原生随航 | 59.98 FPS |
| 双屏高刷 | 110.21 FPS |
| 直接以 120 Hz 启动 iPad 单屏 | 113.37 FPS |
| 双屏高刷时拔掉主屏 | 113.72 FPS |

想看看自己的设备能跑多少帧，打开「设置 → 帧率」。USB 测的是 iPad 接收端报告的显示帧率，Wi-Fi 测的是 Mac 编码帧率。往返时间只计算视频链路。[测试方法与记录](docs/Measurements.md) · [原始计数](docs/samples.csv)

## 兼容性与隐私

SideFlash 使用随航和虚拟显示器的非公开系统接口。目前已在运行 macOS 27.3 的 Apple 芯片 Mac mini 和 iPad Pro 上实测，一次连接一台 iPad。

偏好和配对信息保存在 Mac 上。USB 自动连接前会读取 iPad 的锁定标志。打开「iPad 锁屏时断开随航」后，有线高刷期间也会检查这个标志。手动测有线帧率时，应用在内存里从 iPad 日志流中提取帧数，不保存原始日志，不收集遥测数据。

Sparkle 从 [GitHub Pages](https://xiequnwang.github.io/SideFlash/appcast.xml) 检查更新，并验证更新清单和安装包的签名。

## 参与项目

[反馈问题](https://github.com/XiequnWang/SideFlash/issues) · [构建与测试](docs/Contributing.md) · [常见问题](docs/Guide.zh-Hans.md)

感谢 [BetterDisplay 社区](https://github.com/waydabber/BetterDisplay/discussions/5609)对随航帧率的探索。相关项目还有 [sidecarctl](https://github.com/tsilenzio/sidecarctl) 和 [SidecarKeeper](https://github.com/EMOEMOJAI/SidecarKeeper)。
