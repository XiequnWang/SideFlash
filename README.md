<p align="center">
  <img src="docs/SideFlash.png" width="112" alt="SideFlash app icon">
</p>

<h1 align="center">SideFlash</h1>

<p align="center"><strong>Give Sidecar a 120 Hz desktop. Check how many frames reach your iPad.</strong></p>

<p align="center">
  <a href="README.zh-Hans.md">简体中文</a> ·
  <a href="https://github.com/XiequnWang/SideFlash/releases/download/v1.16.4/SideFlash-1.16.4-arm64.dmg"><strong>Download v1.16.4 DMG · Apple silicon</strong></a> ·
  <a href="https://github.com/XiequnWang/SideFlash/releases/latest">Latest release</a> ·
  <a href="docs/Guide.md">User guide</a> ·
  <a href="https://github.com/XiequnWang/SideFlash/issues">Report an issue</a>
</p>

SideFlash is a free, open-source menu bar app for macOS. It creates a 120 Hz virtual display on your Mac and mirrors it to an iPad over Apple Sidecar. You can keep your main monitor at its own refresh rate or try using an iPad as the only display for an unlocked Mac mini.

No iPad app, subscription or third-party display driver is required.

**[New in 1.16.4](https://github.com/XiequnWang/SideFlash/releases/tag/v1.16.4)** · With a separate main display, turn off **Switch between USB and Wi-Fi** to end Sidecar when you unplug your iPad. Choose **Connect iPad · Wi-Fi** whenever you want to reconnect wirelessly.

<p align="center">
  <img src="docs/FPS.en.png" width="46%" alt="USB test showing the frame rate reported by the iPad receiver">
  <img src="docs/WiFi.en.png" width="46%" alt="Wi-Fi test showing the Mac encoder rate and video round trip">
</p>

*USB measures frames the iPad reports displaying. Wi-Fi measures frames encoded on the Mac. The screenshots use sample readings from separate runs.*

## Get SideFlash

**[Download SideFlash 1.16.4 for Mac](https://github.com/XiequnWang/SideFlash/releases/download/v1.16.4/SideFlash-1.16.4-arm64.dmg)** · Apple silicon (M series) · macOS 14 or later. Check **Apple menu → About This Mac** if you're unsure which chip you have.

1. Double-click `SideFlash-1.16.4-arm64.dmg` and drag **SideFlash** into **Applications**.
2. Once the copy finishes, eject the disk image and open **SideFlash** from **Applications** in Finder.
3. Click the iPad icon in the menu bar to connect. SideFlash runs without a Dock icon.

**Using 1.16 or later?** Choose **Check for Updates…** from the SideFlash menu. If the iPad is your only display, reconnect a monitor first. Disconnect Sidecar to let SideFlash restart.

**Coming from 1.15 or earlier?** Install the DMG once. Reconnect a monitor if needed, quit SideFlash, replace the copy in Applications and reopen it. Your settings carry over.

### If macOS blocks the first launch

This build is ad hoc signed. It has no Developer ID signature or Apple notarization. If macOS **cannot verify the developer** or **cannot check the app for malicious software**, proceed only if you trust SideFlash and obtained it from [this project's GitHub release](https://github.com/XiequnWang/SideFlash/releases/tag/v1.16.4).

1. Dismiss the alert. Open **Apple menu → System Settings → Privacy & Security**.
2. Scroll to **Security**, find the message naming **SideFlash**, and click **Open Anyway**.
3. Authenticate if prompted. Check the app name again and click **Open**. This creates an exception for this app only. Leave system security protections enabled.

Missing the button? Try opening SideFlash from Applications again, then return to Privacy & Security. [The button is available for about an hour](https://support.apple.com/guide/mac-help/mh40616/mac). On a managed Mac, contact your administrator.

> **Stop if macOS reports malware, damage or that the app will harm your computer.** Delete that copy and check the source. See [Apple's safety guidance](https://support.apple.com/en-us/102445).

<details>
<summary>Optional · Verify the download or build from source</summary>

Download the [SHA-256 checksum](https://github.com/XiequnWang/SideFlash/releases/download/v1.16.4/SideFlash-1.16.4-arm64.dmg.sha256) into the same folder as the DMG. Keep both filenames unchanged. Run `shasum -a 256 -c SideFlash-1.16.4-arm64.dmg.sha256` there in Terminal. Stop if it fails. A matching checksum confirms file integrity, but cannot provide Apple notarization.

[Download v1.16.4 source](https://github.com/XiequnWang/SideFlash/archive/refs/tags/v1.16.4.zip) · [Build script](Source/make.sh) · [MIT license](LICENSE)

1. If needed, run `xcode-select --install` in Terminal and finish the installation.
2. Unzip the download. In Terminal type `cd` followed by a space, drag the extracted folder into Terminal and press Return.
3. Run `sh Source/make.sh`. Move the generated `SideFlash.app` to Applications and open it. Look for the iPad icon in the menu bar. The first build downloads [Sparkle](https://sparkle-project.org/) from GitHub and checks its pinned SHA-256 digest.

If you prefer Git, you can clone and build the release directly.

```sh
git clone --depth 1 --branch v1.16.4 https://github.com/XiequnWang/SideFlash.git
cd SideFlash
sh Source/make.sh
```

</details>

## First connection

Keep a monitor attached. Confirm [Apple Sidecar](https://support.apple.com/en-us/102597) can extend your desktop to the iPad. Use the same Apple Account with two-factor authentication on both devices.

- **USB** — Unlock the iPad, connect a data cable and trust the Mac. Choose **Connect iPad · USB** if it hasn't connected automatically.
- **Wi-Fi** — Unplug the cable, enable Wi-Fi, Bluetooth and Handoff, then choose your iPad from the menu. If another mirroring session is using the connection, stop it first.
- **Already using Sidecar?** Choose **Turn on high refresh**. Choose **Turn off high refresh** to return to the native Sidecar desktop without ending the session.

<p align="center">
  <img src="docs/iPadStatus.gif" width="328" alt="Menu bar states from left to right — high refresh on, off, switching and error">
  <br>
  <sub>High refresh on · Off · Switching · Error</sub>
</p>

## What you can do

| Feature | How it works |
| --- | --- |
| High refresh and HiDPI | Mirror a 120 Hz desktop at the default or a supported scaled size. Double arrows appear once SideFlash verifies the mirror. |
| Switch between USB and Wi-Fi | When on, try Wi-Fi on unplug and prefer USB on reattachment. When off, unplugging disconnects the paired iPad. Manual Wi-Fi stays available in the menu. |
| USB auto-connect | Connect on launch, cable attachment or wake after unlock. A manual disconnect pauses automatic attempts. |
| Menu bar icon | Turn off **Show in menu bar** in Settings. Reopen SideFlash from Finder for settings and the **•••** menu. |
| Advanced → Sync iPad position | Keep native Sidecar and high refresh aligned when using one monitor and one iPad. On by default. |
| Advanced → Keep main display settings | Check HDR before mirroring and try to restore the same monitor’s resolution, refresh rate, HDR and color profile after switching. On by default. |
| [Updates](docs/Guide.md#updates) | Daily checks are on by default. Automatic installation is off. Change either option in **Settings → Updates**. |
| FPS and round trip | Run a moving test for about 20 seconds from **Settings → FPS**. Round trip covers the video link. It does not measure keypress-to-screen delay. |

### Does your iPad switch sides when it reconnects?

macOS can remember separate positions for native Sidecar and the high refresh desktop. If your iPad briefly appears on the wrong side, try this with one monitor and one iPad.

1. With high refresh on, place the iPad desktop where you want it in **System Settings → Displays → Arrange**. Close System Settings.
2. Under **Settings → Advanced**, leave **Sync iPad position** on. The next time high refresh starts, SideFlash saves the matching position to native Sidecar. The iPad may move once during that first sync.
3. Leave **Keep main display settings** on in the same section if your monitor briefly goes black. SideFlash can correct an HDR change before mirroring. Some monitors may still flash while the signal changes.

[See the settings](docs/Guide.md#options) · [USB reconnect test](docs/Measurements.md#usb-reconnect)

### Can I use just an iPad with a Mac mini?

Yes. Pair once with a monitor attached, enable **USB auto-connect** and turn on **Settings → iPad only**. The Mac must already be awake, signed in and unlocked with SideFlash running.

With high refresh running over USB, **leave the iPad plugged in and unplug just the monitor**. SideFlash tries to keep the existing 120 Hz mirror. You can also connect the paired iPad over USB after removing the monitor.

**Keep a monitor within reach.** When prompted, choose **Keep virtual display** within 15 seconds if the desktop works. SideFlash remembers the paired USB iPad on this Mac. Turn off **iPad only** to clear that choice. Reconnect a monitor if the desktop disappears or before quitting. Startup login and FileVault unlock are unavailable. [Setup and recovery](docs/Guide.md#setting-up-ipad-only).

## Does it run at 120 FPS?

**120 Hz is the virtual display's refresh rate.** Actual output depends on the iPad, the Sidecar session and the workload. A 60 Hz iPad stays limited to 60 Hz. SideFlash flags known 60 Hz models and leaves unrecognized models unclassified.

Here are receiver counts from one wired iPad Pro. The first two rows are an early comparison using the same scrolling pattern. The iPad-only runs were a separate experiment on a Mac mini.

| Setup | Displayed frames | Sample time | Mean FPS |
| --- | ---: | ---: | ---: |
| Native Sidecar | 1,081 | 18.023 s | 59.98 |
| SideFlash with a separate monitor | 1,985 | 18.011 s | 110.21 |
| iPad only, starting at 120 Hz | 2,722 | 24.009 s | 113.37 |
| iPad only, unplugging the monitor during USB high refresh | 1,366 | 12.0115 s | 113.72 |

These are short tests on one Mac mini. The previous 60 Hz startup path measured 62.91 FPS in a separate comparison. The receiver counters cannot confirm physical panel timing. [Frame counts](docs/samples.csv) · [Test notes and limitations](docs/Measurements.md) · [How to reproduce](CONTRIBUTING.md)

## Compatibility and privacy

- The build targets macOS 14 or later. Testing so far covers one Apple silicon Mac mini on macOS 27.3 and one iPad Pro. Other hardware and system versions need testing.
- SideFlash uses private macOS interfaces, including SidecarCore and virtual display APIs. An OS update can break connections or measurements. Use one iPad at a time.
- Settings, pairing identifiers and display layout stay on the Mac. Only a manual test reads video statistics and, over USB, the iPad log stream. SideFlash filters counters in memory and never saves or uploads raw logs. There is no telemetry.
- Update checks contact [GitHub Pages](https://xiequnwang.github.io/SideFlash/appcast.xml) over HTTPS. GitHub can see normal request data such as the IP address and app version. Sparkle system profiling is disabled. SideFlash verifies signatures on both the feed and the downloaded DMG.

## Contribute

[Build and test](CONTRIBUTING.md) · [中文测试指南](docs/Contributing.md) · [Troubleshooting](docs/Guide.md) · [Issues](https://github.com/XiequnWang/SideFlash/issues)

Reports from other Mac and iPad combinations are especially useful. Please omit personal identifiers and raw logs.

Thanks to the [BetterDisplay community](https://github.com/waydabber/BetterDisplay/discussions/5609) for exploring Sidecar frame rates. Related projects include [sidecarctl](https://github.com/tsilenzio/sidecarctl) and [SidecarKeeper](https://github.com/EMOEMOJAI/SidecarKeeper). SideFlash is an independent project.
