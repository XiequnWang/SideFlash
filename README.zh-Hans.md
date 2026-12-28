<p align="center">
  <img src="docs/SideFlash.png" width="112" alt="SideFlash 应用图标">
</p>

<h1 align="center">SideFlash</h1>

<p align="center"><strong>给随航一块 120 Hz 虚拟屏，看看 iPad 实际显示了多少帧。</strong></p>

<p align="center">
  <a href="README.md">English</a> ·
  <a href="https://github.com/XiequnWang/SideFlash/releases/download/v1.16.4/SideFlash-1.16.4-arm64.dmg"><strong>下载 v1.16.4 DMG · Apple 芯片</strong></a> ·
  <a href="https://github.com/XiequnWang/SideFlash/releases/latest">最新版本</a> ·
  <a href="docs/Guide.zh-Hans.md">使用指南</a> ·
  <a href="https://github.com/XiequnWang/SideFlash/issues">反馈问题</a>
</p>

SideFlash 是一款免费开源的 macOS 菜单栏应用。它在 Mac 上创建一块 120 Hz 虚拟屏，通过苹果随航镜像到 iPad。你可以让主屏保持原有刷新率，也可以在 Mac mini 已登录并解锁后，尝试只用一台 iPad 当显示器。

iPad 端无需安装应用，也不需要订阅或第三方显示驱动。

**[1.16.4 更新](https://github.com/XiequnWang/SideFlash/releases/tag/v1.16.4)** · 有独立主屏时，关闭「自动切换 USB 和 Wi-Fi」，拔掉 iPad 的 USB 线即可断开随航。需要无线连接时，从菜单选择「连接 iPad · Wi-Fi」。

<p align="center">
  <img src="docs/FPS.zh.png" width="46%" alt="USB 检测显示 iPad 接收端报告的显示帧率">
  <img src="docs/WiFi.zh.png" width="46%" alt="无线检测显示 Mac 编码帧率和视频往返时间">
</p>

*USB 检测的是 iPad 接收端报告的显示帧率，Wi-Fi 检测的是 Mac 编码帧率。截图采用不同轮次的实测样本，两项读数不能直接比较。*

## 下载与安装

**[下载 SideFlash 1.16.4 安装包](https://github.com/XiequnWang/SideFlash/releases/download/v1.16.4/SideFlash-1.16.4-arm64.dmg)**　适用于 Apple 芯片 Mac（M 系列），macOS 14 或更高版本。无需编译。点左上角的苹果菜单，选择「关于本机」即可查看芯片。

1. 双击下载的 `SideFlash-1.16.4-arm64.dmg`，把 **SideFlash** 拖到 **Applications（应用程序）**。
2. 等拷贝完成，推出磁盘映像。在 Finder 的「应用程序」中双击 **SideFlash**。
3. 在屏幕顶部的菜单栏找到 iPad 图标，点开就可以连接。应用没有常驻程序坞图标。

**已在使用 1.16 或更高版本**　点 SideFlash 菜单里的「检查更新…」即可。使用 iPad 单屏时请先接回显示器，断开随航后应用就能重启并完成安装。

**从 1.15 或更早版本升级**　请手动安装一次这个 DMG。如果目前只用 iPad 显示桌面，请先接回主屏。退出 SideFlash，替换「应用程序」里的旧版，再重新打开。原有设置会保留。

### 首次打开时被 macOS 拦截

这个版本使用临时签名，未使用 Developer ID 签名，也未经 Apple 公证。如果提示**无法验证开发者**，或 **Apple 无法检查 App 是否包含恶意软件**，只有在确认下载自[本项目的 GitHub 发布页](https://github.com/XiequnWang/SideFlash/releases/tag/v1.16.4)并信任该应用时，才继续以下步骤。

1. 关闭提示，依次点开苹果菜单 → **系统设置（System Settings）→ 隐私与安全性（Privacy & Security）**。
2. 向下滚动到 **安全性（Security）**，找到提到 **SideFlash** 的提示，点击 **仍要打开（Open Anyway）**。
3. 按系统提示验证身份，再次确认应用名称，点击 **打开（Open）**。此操作只为该应用添加例外，无需关闭系统安全保护。

看不到按钮？先从「应用程序」再打开一次 SideFlash，然后回到「隐私与安全性」。[按钮通常只显示约一小时](https://support.apple.com/zh-cn/guide/mac-help/mh40616/mac)。如果是单位管理的 Mac，请联系管理员。

> **请停止安装**　如果提示「将损坏你的电脑」「已损坏」或检测到恶意软件，请勿强行打开。删除该副本，核对来源，参阅 [Apple 安全说明](https://support.apple.com/zh-cn/102445)。

<details>
<summary>可选 · 校验下载文件或从源码构建</summary>

从同一发布页下载 [SHA-256 校验文件](https://github.com/XiequnWang/SideFlash/releases/download/v1.16.4/SideFlash-1.16.4-arm64.dmg.sha256)，与 DMG 放在同一目录，保留原文件名。在该目录的终端运行 `shasum -a 256 -c SideFlash-1.16.4-arm64.dmg.sha256`。如校验失败，请勿安装。校验值只能帮助确认文件一致，不能替代苹果公证。

[下载 v1.16.4 源码](https://github.com/XiequnWang/SideFlash/archive/refs/tags/v1.16.4.zip) · [构建脚本](Source/make.sh) · [MIT 许可证](LICENSE)

1. 如果还没装命令行工具，在终端执行 `xcode-select --install`，按提示完成安装。
2. 解压源码。在终端输入 `cd` 并加一个空格，把解压后的文件夹拖进终端，再按回车。
3. 运行 `sh Source/make.sh`。把生成的 `SideFlash.app` 移到「应用程序」并打开，菜单栏会出现 iPad 图标。 首次构建会从 GitHub 下载指定版本的 [Sparkle](https://sparkle-project.org/)，并核对预先记录的 SHA-256 摘要。

习惯使用 Git 的话，也可以直接克隆并构建这个版本。

```sh
git clone --depth 1 --branch v1.16.4 https://github.com/XiequnWang/SideFlash.git
cd SideFlash
sh Source/make.sh
```

</details>

## 第一次连接

先接好主屏，确认能用[苹果随航](https://support.apple.com/zh-cn/102597)把 Mac 桌面扩展到 iPad。两台设备需登录同一 Apple 账户，并开启双重认证。

- **USB**　解锁 iPad，接入数据线并信任 Mac。如果没有自动连接，点菜单栏里的「连接 iPad · USB」。
- **Wi-Fi**　拔掉 USB，打开 Wi-Fi、蓝牙和接力，从菜单中选择 iPad。若提示镜像被占用，请先停止 iPhone 镜像或隔空播放。
- **随航已经连上了**　直接点「开启高刷」。点「关闭高刷」可以回到原生随航，保留当前连接。

<p align="center">
  <img src="docs/iPadStatus.gif" width="328" alt="菜单栏图标从左到右依次为高刷开启、高刷关闭、切换中和异常">
</p>

## 主要功能

| 功能 | 使用说明 |
| --- | --- |
| 高刷与 HiDPI | 以 120 Hz 创建虚拟屏，默认跟随随航缩放，也可自选兼容的显示尺寸。确认镜像生效后，图标显示双箭头。 |
| 自动切换 USB 和 Wi-Fi | 开启时，拔线尝试切到 Wi-Fi，插线优先使用 USB。关闭时，拔线断开已配对 iPad 的随航，仍可从菜单手动连接 Wi-Fi。 |
| USB 自动连接 | 应用启动、接入数据线、唤醒解锁后尝试连接。手动断开后暂停。 |
| 菜单栏图标 | 在设置中关闭「在菜单栏显示图标」。从访达重新打开 SideFlash 可进入设置，点右上角「⋯」可使用原来的菜单。 |
| 高级设置 → 同步 iPad 位置 | 默认开启。使用一块主屏和一台 iPad 时，让原生随航和高刷保持相同的排列。 |
| 高级设置 → 保持主屏设置 | 默认开启。在建立镜像前检查 HDR，切换后尝试恢复同一块主屏的分辨率、刷新率、HDR 和色彩描述文件。 |
| [更新](docs/Guide.zh-Hans.md#应用更新) | 默认每天检查一次，自动安装默认关闭。可在「设置 → 更新」中调整。 |
| 帧率与往返时间 | 在「设置 → 帧率」中启动约 20 秒的滚动检测。往返时间只覆盖视频链路，不能据此推算从按键到屏幕亮起的延迟。 |

### iPad 重连时先跑到另一侧，怎么办？

macOS 会分别记住原生随航和高刷桌面的位置。如果只接了一块主屏和一台 iPad，可以这样设置。

1. 开启高刷，在 **系统设置 → 显示器 → 排列** 中把 iPad 桌面拖到想要的位置，然后关闭系统设置。
2. 在 SideFlash 的 **设置 → 高级设置** 中确认「同步 iPad 位置」已开启。下次启动高刷时，SideFlash 会把对应的位置保存到原生随航。首次同步时画面可能还会跳一次。
3. 如果主屏在插线时短暂变黑，请确认同一栏中的「保持主屏设置」已开启。SideFlash 会在建立镜像前尝试纠正 HDR 变化。部分显示器在重新同步信号时仍可能短闪。

[查看设置界面](docs/Guide.zh-Hans.md) · [USB 重连实测](docs/Measurements.md#usb-reconnect)

### Mac mini 可以只接一台 iPad 吗？

可以。先接着显示器完成一次 USB 配对，开启「USB 自动连接」和「设置 → iPad 单屏」。Mac 需已登录、解锁并保持唤醒，SideFlash 需在运行。

已经通过 USB 开启高刷时，**保持 iPad 连线，只拔主屏视频线**。SideFlash 会尝试沿用当前 120 Hz 镜像。也可以先拔显示器，再用 USB 接入已配对的 iPad。

**请备好随时能接回的显示器。** 首次出现提示时，确认桌面可用后，在 15 秒内点「保留虚拟主屏」。这台 Mac 会记住已配对的 USB iPad。关闭「iPad 单屏」可清除记录。若画面消失或准备退出应用，请接回显示器。单屏无法显示开机登录界面或解锁 FileVault。[单屏设置与恢复步骤](docs/Guide.zh-Hans.md#无线与单屏)。

## 能稳定跑到 120 FPS 吗？

**120 Hz 是虚拟屏刷新率。** 实际显示帧率取决于设备、随航会话与负载。60 Hz 的 iPad 仍受屏幕上限约束。SideFlash 会提示已知的 60 Hz 机型，无法确认时会标注未知。

以下是同一台有线 iPad Pro 的接收端计数。前两行来自早期原型使用相同滚动刻度的对照测试，单屏数据来自 Mac mini 上的独立实验。

| 场景 | 显示帧数 | 有效采样 | 平均显示 FPS |
| --- | ---: | ---: | ---: |
| 原生随航 | 1,081 | 18.023 秒 | 59.98 |
| SideFlash 双屏高刷 | 1,985 | 18.011 秒 | 110.21 |
| 单屏，从 120 Hz 启动 | 2,722 | 24.009 秒 | 113.37 |
| 单屏，USB 高刷时直接拔主屏 | 1,366 | 12.0115 秒 | 113.72 |

同一台 Mac mini 的短时对照中，原先从 60 Hz 启动的单屏路径测得 62.91 FPS。接收端计数无法确认物理面板每一帧的实际呈现时刻。[原始计数](docs/samples.csv) · [测量方法与局限](docs/Measurements.md) · [参与测试](docs/Contributing.md)

## 兼容性与隐私

- 最低构建目标为 macOS 14。目前实测覆盖一台运行 macOS 27.3 的 Apple 芯片 Mac mini 和一台 iPad Pro，其他系统与硬件组合仍需验证。
- 应用使用 SidecarCore、虚拟显示器等未公开的 macOS 接口，系统更新可能影响连接或帧率检测。一次仅支持一台 iPad。
- 偏好、配对标识和布局保存在 Mac 本地。只有手动检测时才短暂读取视频统计，有线时还会读取 iPad 的 USB 日志流。应用在内存中过滤所需计数，不保存或上传原始日志，不收集遥测。
- 检查更新时通过 HTTPS 访问 [GitHub Pages](https://xiequnwang.github.io/SideFlash/appcast.xml)。GitHub 会收到 IP 地址、应用版本等常规请求信息。Sparkle 的系统信息收集已关闭。应用会分别验证更新清单和 DMG 的签名。

## 参与项目

[使用指南与故障排查](docs/Guide.zh-Hans.md) · [测试与反馈](docs/Contributing.md) · [提交问题](https://github.com/XiequnWang/SideFlash/issues)

欢迎提供不同 Mac 和 iPad 组合的测试结果。请隐去个人信息和设备标识，不要上传原始日志。

感谢 [BetterDisplay 社区](https://github.com/waydabber/BetterDisplay/discussions/5609)对随航帧率的探索。相关项目还有 [sidecarctl](https://github.com/tsilenzio/sidecarctl) 和 [SidecarKeeper](https://github.com/EMOEMOJAI/SidecarKeeper)。SideFlash 是独立开源项目。
