<p align="center">
  <img src="docs/SideFlash.png" width="108" alt="SideFlash">
</p>

<h1 align="center">SideFlash</h1>

<p align="center"><strong>High refresh for Sidecar. An iPad-only desktop for Mac mini.</strong></p>

<p align="center">
  <a href="README.zh-Hans.md">简体中文</a> ·
  <a href="https://github.com/XiequnWang/SideFlash/releases/download/v1.16.5/SideFlash-1.16.5-arm64.dmg"><strong>Download v1.16.5 for Apple silicon</strong></a> ·
  <a href="https://github.com/XiequnWang/SideFlash/releases/latest">Releases</a> ·
  <a href="docs/Guide.md">User guide</a> ·
  <a href="https://github.com/XiequnWang/SideFlash/issues">Issues</a>
</p>

SideFlash is a free, open-source Mac menu bar app. It creates a 120 Hz virtual display and mirrors it to your iPad over [Apple Sidecar](https://support.apple.com/en-us/102597). Your main monitor keeps its own refresh rate. Everything runs on the Mac.

**[New in 1.16.5](https://github.com/XiequnWang/SideFlash/releases/tag/v1.16.5)** · The menu bar shows when the iPad is locked. You can also have SideFlash disconnect when you lock the iPad and reconnect when you unlock it.

<p align="center">
  <img src="docs/FPS.en.png" width="46%" alt="USB test showing the frame rate reported by the iPad">
  <img src="docs/WiFi.en.png" width="46%" alt="Wi-Fi test showing the Mac encoder rate and video round trip">
</p>

## Install

On an **Apple silicon Mac running macOS 14 or later**, [download the DMG](https://github.com/XiequnWang/SideFlash/releases/download/v1.16.5/SideFlash-1.16.5-arm64.dmg), drag SideFlash to **Applications**, then open it from there. Look for the iPad icon in your menu bar.

**First launch.** SideFlash uses an ad hoc signature and hasn’t been notarized by Apple. If macOS can’t verify the developer, check that you downloaded the [official release](https://github.com/XiequnWang/SideFlash/releases/tag/v1.16.5). If you trust the copy, dismiss the alert and go to **System Settings → Privacy & Security → Open Anyway** next to SideFlash. [Apple’s guide to opening apps](https://support.apple.com/en-us/102445) covers the different alerts.

**Updates.** In 1.16 and later, choose **Check for Updates…** from the menu. If you use iPad only, reconnect a monitor before restarting SideFlash. For earlier versions, install the DMG once to get the updater.

<details>
<summary>Verify the download or build from source</summary>

Save the [SHA-256 file](https://github.com/XiequnWang/SideFlash/releases/download/v1.16.5/SideFlash-1.16.5-arm64.dmg.sha256) next to the DMG. In that folder, run `shasum -a 256 -c SideFlash-1.16.5-arm64.dmg.sha256`.

To build with Xcode Command Line Tools, run these commands in a fresh directory.

```sh
git clone --depth 1 --branch v1.16.5 https://github.com/XiequnWang/SideFlash.git
cd SideFlash
sh Source/make.sh
```

[Build and test guide](CONTRIBUTING.md) · [MIT license](LICENSE)

</details>

## First connection

Use the same Apple Account with two-factor authentication on both devices. With your monitor connected, check that macOS can extend your desktop to the iPad using Sidecar.

- **USB** — Unlock the iPad, plug in a data cable and trust the Mac. If needed, choose **Connect iPad · USB** from the menu.
- **Wi-Fi** — Unplug USB, turn on Wi-Fi, Bluetooth and Handoff, then choose **Connect iPad · Wi-Fi**. If Sidecar reports a conflict, stop iPhone Mirroring or AirPlay first.
- **Already connected?** Choose **Turn on high refresh**. Choose **Turn off high refresh** to go back to native Sidecar.

<p align="center">
  <img src="docs/iPadStatus.en.gif" width="624" alt="Menu bar icons in light and dark mode. Offline, native Sidecar, high refresh, waiting for unlock, switching, error.">
</p>

## Everyday use

| What you want | Where to set it |
| --- | --- |
| Connect when you plug in | Enable **USB auto-connect** in the menu. It also runs on launch and wake. If the iPad is locked, leave it plugged in and unlock it. A manual disconnect pauses auto-connect. |
| End Sidecar when the iPad locks | In **Settings**, turn on **Disconnect when iPad locks**. It’s off by default and applies to USB high refresh with a separate monitor. Enable **USB auto-connect** to reconnect on unlock. |
| Move between USB and Wi-Fi | Enable **Switch between USB and Wi-Fi**. With this off, unplugging ends the paired USB session. You can still connect over Wi-Fi manually. |
| Change text size | Choose **Settings → Display scaling**. |
| Keep your layout and colors | **Settings → Advanced** includes iPad position sync and main display protection for resolution, refresh rate, HDR and color profile. Both are on by default. |
| Hide the menu icon | Turn off **Show in menu bar**. Reopen SideFlash from Finder or Spotlight to get back to Settings. |

### Use your iPad as the only display

1. With a monitor attached, pair your iPad over USB. Turn on **USB auto-connect** and **Settings → iPad only**.
2. Keep the Mac awake, signed in and unlocked. Leave the iPad connected and unplug the monitor’s video cable.
3. The first time you see the desktop, click **Keep virtual display** within 15 seconds. SideFlash remembers that iPad.

Keep a monitor handy for startup, FileVault login and recovery. [Mac mini setup and recovery](docs/Guide.md#setting-up-ipad-only)

## How fast is it?

The virtual display runs at **120 Hz**. Your iPad’s panel and the Sidecar session determine how many frames you see. Going beyond 60 FPS requires an iPad with ProMotion.

Here’s what one wired iPad Pro reported with a Mac mini during scrolling tests.

| Setup | Average FPS |
| --- | ---: |
| Native Sidecar | 59.98 |
| SideFlash with a separate monitor | 110.21 |
| iPad only, starting at 120 Hz | 113.37 |
| iPad only, unplugging the monitor during high refresh | 113.72 |

Open **Settings → FPS** to try it. USB reports frames displayed by the iPad. Wi-Fi reports frames encoded by the Mac. Round trip measures the video link. [Measurements and test method](docs/Measurements.md) · [Sample data](docs/samples.csv)

## Compatibility and privacy

SideFlash uses private macOS interfaces for Sidecar and virtual displays. We’ve tested one iPad Pro with an Apple silicon Mac mini running macOS 27.3. The app manages one iPad at a time.

Settings and pairing information stay on your Mac. USB auto-connect checks a lock flag. With **Disconnect when iPad locks** enabled, SideFlash also checks it during wired high refresh. A USB frame test filters video counters from the iPad log stream in memory. SideFlash saves no raw logs and collects no telemetry.

Sparkle checks [GitHub Pages](https://xiequnwang.github.io/SideFlash/appcast.xml) for updates and verifies signatures on the feed and installer.

## Contribute

[Report an issue](https://github.com/XiequnWang/SideFlash/issues) · [Build and test](CONTRIBUTING.md) · [Troubleshooting](docs/Guide.md)

Thanks to the [BetterDisplay community](https://github.com/waydabber/BetterDisplay/discussions/5609) for exploring Sidecar frame rates. Related projects include [sidecarctl](https://github.com/tsilenzio/sidecarctl) and [SidecarKeeper](https://github.com/EMOEMOJAI/SidecarKeeper).
