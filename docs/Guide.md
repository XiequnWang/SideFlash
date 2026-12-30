# SideFlash user guide

[Home](../README.md) · [简体中文](Guide.zh-Hans.md) · [Testing](../CONTRIBUTING.md)

## Getting started

1. Verify that [Apple Sidecar](https://support.apple.com/en-us/102597) works as an extended desktop. Keep a primary display connected. Unlock the iPad and sign in with the same Apple Account. For USB, attach a data cable and trust the Mac.
2. Open SideFlash.app. New users see **Quick start**. Click the iPad icon with either mouse button. Choose **Settings…** to open the window on the display under the pointer. Reopening the running app also opens settings.
3. With a cable, choose **Connect iPad · USB** even when auto-connect is off. For wireless use, choose **Connect iPad · Wi-Fi**, or choose a device by name on first use. With an existing Sidecar session, choose **Turn on high refresh** to mirror a 120 Hz virtual display.
4. With a monitor attached, choose **Turn off high refresh** to keep native Sidecar, or **Disconnect & pause** to stop Sidecar. Turn on high refresh or reattach the cable to resume.

<img src="Guide.en.png" width="355" alt="Quick start"> <img src="Settings.en.png" width="355" alt="Settings">

A broken link means the iPad is disconnected. One arrow means native Sidecar and two mean the 120 Hz virtual screen is active. A lock means SideFlash is waiting for you to unlock the iPad. Dots indicate a transition. An exclamation mark means the menu has details about a problem. With Reduce Motion on, the dots stay still.

![Six menu bar icons in English](iPadStatus.en.png) · [Preview the animation](iPadStatus.en.gif)

Actual display FPS can vary even with [ProMotion](https://www.apple.com/newsroom/2017/06/ipad-pro-10-5-and-12-9-inch-models-introduces-worlds-most-advanced-display-breakthrough-performance/). SideFlash checks the connected model locally. The menu and settings flag known 60 Hz panels or unknown models. Both can use the virtual display and iPad-only mode. Test over USB to read receiver statistics.

## Updates

Install the DMG manually once if you have 1.15 or earlier. Run SideFlash from a writable folder such as Applications and eject the disk image.

<img src="Updates.en.png" width="430" alt="Updates with daily checks on and automatic installation off">

- Open **Check for Updates…** from the menu bar to see release notes, install, skip a version or ask for a reminder. If you hide the icon, reopen SideFlash and select **Updates**.
- **Check daily for updates** is on by default while the app runs. Turning it off also turns off automatic downloads. Manual checks still work.
- **Install updates automatically** is off by default. When enabled, Sparkle downloads and verifies updates in the background. A restart waits for an unlocked, stable Mac desktop with no active Sidecar session. If you see **Waiting to install**, reconnect a monitor first in iPad-only mode, then disconnect Sidecar. Turning high refresh off alone leaves native Sidecar connected.
- A prepared update may also install on normal quit, even if automatic installation has since been turned off. Reconnect a monitor before quitting in iPad-only mode. macOS may request authorization if the app is in a protected location.
- SideFlash verifies the signed [feed](https://xiequnwang.github.io/SideFlash/appcast.xml) and DMG. If verification fails, keep the existing version. Retry later or check [official releases](https://github.com/XiequnWang/SideFlash/releases). These signatures are separate from Apple notarization.

## Options

- USB auto-connect runs on app launch, cable attachment and wake after unlock. It remembers one matched iPad. Launch at login is optional.
- **Retrying USB connection…** means the Mac sees your paired iPad before Sidecar can reach it. Leave the cable attached. SideFlash tries again after 1.2 seconds and, if needed, once more after 3 seconds. If it still can’t connect, unlock the iPad and choose **Connect iPad · USB** for a single manual attempt.
- **Unlock iPad to connect** means you can leave the cable attached and unlock the iPad. If the device cannot report its lock state, unlock it before plugging in.
- **Disconnect when iPad locks** is on the main Settings page and is off by default. With a separate monitor and USB high refresh, SideFlash checks the paired iPad’s lock flag. Two consecutive locked readings after an unlocked reading end Sidecar. With USB auto-connect enabled, unlocking resumes the session. Otherwise choose **Connect iPad · USB**. Windows may move when Sidecar disconnects. Wi-Fi, native Sidecar and iPad-only sessions stay connected.
- If the iPad status bar covers the desktop, press **Globe-H** on the iPad Magic Keyboard, unlock the iPad and tap Sidecar to return.
- **Switch between USB and Wi-Fi** is on by default. During high refresh with a separate monitor and the paired iPad, unplug to try Wi-Fi and reattach the cable to prefer USB. This works independently of USB auto-connect. If macOS removes the iPad display, the app briefly retains the virtual display and attempts one recovery for that same iPad. Lock, sleep, cancellation, timeout or an identity change stops recovery.
- **With switching off**, unplugging disconnects the paired iPad that was using USB, even if macOS has already moved that session to Wi-Fi. This requires an awake, unlocked Mac with a separate main display. Turning the option off leaves an existing wireless session alone. Choose **Connect iPad · Wi-Fi** to reconnect manually.
- With a monitor attached, quitting the app or turning off high refresh releases the virtual display while keeping native Sidecar connected. To end the session, choose **Disconnect Sidecar** or **Disconnect & pause**. A display may still flash when macOS changes the layout.
- System Settings uses the macOS language for the virtual display name. The app can use a different language.
- Scaling follows Sidecar or a supported HiDPI size. Changing the size briefly rebuilds the virtual screen. With one main display and an iPad, the last stable placement is reused for a matching setup.
- **Show in menu bar** is on by default. Turn it off to hide the icon. Open SideFlash again from Finder or Spotlight to return to Settings. When hidden, the **•••** button at the top right of the window opens the same menu, including connection controls and Quit.
- The optional Control + Option + Command + I shortcut opens settings.
- Test FPS shows a moving pattern for about 17–20 seconds. Over Wi-Fi it measures complete frames encoded by the Mac. USB provides enqueued and displayed counts on iPad. Both try to read median video round-trip time. This covers only the link. Input-to-display latency also includes other stages. Close the window to stop.

### Advanced

Expand **Settings → Advanced**. Both options default to on. If you previously switched either one off, it stays off.

- **Sync iPad position** saves the last high refresh placement to native Sidecar when high refresh starts. With one monitor and one iPad, the adjoining edges stay aligned even at different scales. The iPad may move once during the first sync. For separate layouts, turn sync off. This leaves the saved position in place. Turn off high refresh and use Displays → Arrange to adjust the native layout.
- **Keep main display settings** tries to restore the monitor’s settings when Sidecar connects or disconnects. Turn it off if you prefer different settings for each layout. If the collapsed row says **Check main display**, expand it to see which items still differ.

## Why one high refresh switch?

On one wired iPad Pro, the default stream delivered 110.49 displayed FPS. Explicitly requesting 120 FPS delivered 110.97. Both runs lasted about 36 seconds. This gap was smaller than the variation within each run. See the [raw frame counts](wired-ab.csv). Since 1.6 the app keeps the existing stream when toggling the mirror or adjusting the virtual display. A brief flash is still possible when macOS changes the display layout.

## Wi-Fi and Mac mini without a monitor

- The first menu action connects the remembered iPad over Wi-Fi and enables high refresh. It initially uses the USB pairing. Hover for the name. **Other iPads** appears when alternatives are available. Choose a device explicitly if the preferred one is unavailable. Rename duplicate devices before selecting. Successful wireless choices are remembered separately. Automatic connection requires USB.
- If Sidecar is busy, stop [iPhone Mirroring](https://support.apple.com/en-us/120421) or AirPlay and retry. Plugging in during Wi-Fi Sidecar lets macOS choose the route. The app discards mixed samples and keeps the mirror. Wait for USB in the panel before measuring the iPad receiver.
- **iPad only** requires an unlocked Mac with SideFlash running. First connect once over USB with a monitor attached. Enable USB auto-connect. When no monitor is attached, plug in that same paired iPad. This cannot provide FileVault unlock or the startup login screen.
- Turn on **iPad only** to mirror a 120 Hz virtual primary. The switch defaults to off. Existing virtual-primary users keep their preference. Users of the retired native-only option can opt in by enabling the switch.
- Keep a monitor available. Reconnect it if the desktop disappears or before quitting SideFlash. Disconnecting USB, reconnecting the monitor or quitting releases the virtual primary.

<a id="first-ipad-only-test"></a>

### Setting up iPad only

Click the question mark beside **iPad only** to review the steps. Leave the Mac awake and unlocked with its own mouse and keyboard. Keep a physical monitor within reach.

1. With a monitor attached, enable **USB auto-connect** and **Settings → iPad only**. Check the iPad is paired and unlocked.
2. If high refresh is active over USB, leave the iPad connected and unplug only the monitor video cable. SideFlash tries to keep the same mirror. If both displays disappear, it can attempt one recovery for the paired iPad.
3. Alternatively, start without a monitor. Remove any dummy plugs, wait about five seconds, then plug in the paired iPad by USB. If nothing appears after about 40 seconds, reconnect the monitor.
4. When prompted, make sure the desktop responds and choose **Keep virtual display** within 15 seconds. The countdown begins when the Mac opens the prompt. Leave the iPad connected over USB.
5. After confirmation, choose **Test FPS** to measure frames reported as displayed by iPad over USB. Scaling, reconnecting, disconnecting and turning off high refresh separately are unavailable while iPad is the only screen.

**Why confirm?** A connection can succeed without a visible desktop. Cancelling or timing out closes the virtual primary and may leave the Mac without a visible desktop until you reconnect the monitor. A separate 20-second watchdog covers an unresponsive app.

**Confirm once per paired iPad.** Earlier versions did not save confirmations. Starting with 1.16.3, SideFlash stores the confirmed Sidecar identifier locally on this Mac. When the same wired pairing is verified again, SideFlash keeps the desktop automatically. This applies both when unplugging the monitor and when starting without one. A missing or mismatched identity cannot authorize automatic retention. Turn off **Settings → iPad only** to forget the confirmation without removing USB pairing.

When a monitor returns after confirmation, SideFlash tries once to restore the secondary mirror if the same paired USB session is still active and auto-connect is enabled and unpaused. This does not reconnect Sidecar.

On one Mac mini, starting the virtual primary at 120 Hz delivered 113.37 FPS. Disconnecting just the monitor during a separate USB session delivered 113.72 FPS. See the [test notes](Measurements.md).

## When the main display flashes or looks washed out

macOS can remember different HDR settings for different display combinations. In [System Settings → Displays](https://support.apple.com/guide/mac-help/mh40768/mac), select the physical monitor. Check **High Dynamic Range** with the monitor alone, then with native Sidecar and with high refresh. If you want consistent output, match the latter two to your preferred monitor-only setting. This option requires a supported display.

**Keep main display settings** is on by default. The app takes an in-memory snapshot before it connects or disconnects Sidecar or changes the high refresh layout. After two stable readings on the same independent main display, it tries to restore the exact supported resolution, scaling and refresh rate, followed by HDR and the chosen color profile. It checks the result after each attempt. It never adjusts Night Shift or brightness.

If the check times out or a setting fails to restore, SideFlash stops making changes. An orange message appears only if two consecutive readings confirm the same difference on the same display. It lists the affected settings. The list shrinks as they recover and disappears when all match. Reopening Settings also refreshes the result.

When starting a new connection, SideFlash also checks the brief native Sidecar stage before creating its virtual display. If only HDR changed on the same monitor, it can correct that preset before mirroring. The first correction may cause a brief flash.

Checks stop on lock, sleep, a different monitor, mirroring of the main display or changes to unrelated displays. The app skips writes while System Settings is in front or iPad is the only screen. It does not enforce settings between transitions. HDR relies on private CoreDisplay interfaces. macOS may remember restored settings. Check Displays if a setting could not be restored. Monitors may still briefly flash during signal changes.

## Privacy and scope

There are no accounts, analytics or uploads. Preferences and the Sidecar identifiers for USB and Wi-Fi stay on the Mac. User-initiated tests briefly filter local Mac video statistics and, on USB, the iPad log stream in memory. No raw logs are saved by the app. Missing or ambiguous results show a dash.

Tested on an Apple silicon Mac running macOS 27.3 with one iPad Pro over Wi-Fi and USB. The minimum build target is macOS 14. Other devices and OS versions need testing. SidecarCore, virtual display classes and device log services are private interfaces that Apple may change. Regular high refresh uses a separate primary screen.
