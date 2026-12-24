# SideFlash user guide

[Home](../README.md) · [简体中文](Guide.zh-Hans.md) · [Testing](../CONTRIBUTING.md)

## Getting started

1. Verify that [Apple Sidecar](https://support.apple.com/en-us/102597) works as an extended desktop. Keep a primary display connected. Unlock the iPad and sign in with the same Apple Account. For USB, attach a data cable and trust the Mac.
2. Open SideFlash.app. New users see **Quick start**. Click the iPad icon with either mouse button. Choose **Settings…** to open the window on the display under the pointer. Reopening the running app also opens settings.
3. With a cable, choose **Connect iPad · USB** even when auto-connect is off. For wireless use, choose **Connect iPad · Wi-Fi**, or choose a device by name on first use. With an existing Sidecar session, choose **Turn on high refresh** to mirror a 120 Hz virtual display.
4. With a monitor attached, choose **Turn off high refresh** to keep native Sidecar, or **Disconnect & pause** to stop Sidecar. Turn on high refresh or reattach the cable to resume.

<img src="Guide.en.png" width="355" alt="Quick start"> <img src="Settings.en.png" width="355" alt="Settings">

The **double arrows** indicate that Sidecar is mirroring a 120 Hz virtual display. The empty outline means high refresh is off. Native Sidecar can stay connected. Three dots light up in sequence while connecting or switching. They stay still when Reduce Motion is on. A pause applies to USB auto-connect and appears next to that option in the menu.

![High refresh on, off, switching and error](iPadStatus.png) · [Preview the transition](iPadStatus.gif)

Actual display FPS can vary even with [ProMotion](https://www.apple.com/newsroom/2017/06/ipad-pro-10-5-and-12-9-inch-models-introduces-worlds-most-advanced-display-breakthrough-performance/). SideFlash checks the connected model locally. The menu and settings flag known 60 Hz panels or unknown models. Both can use the virtual display and iPad-only mode. Test over USB to read receiver statistics.

## Options

- USB auto-connect runs on app launch, cable attachment and wake after unlock. It remembers one matched iPad. Launch at login is optional.
- **Switch between USB and Wi-Fi** is on by default. During high refresh with a separate monitor and the paired iPad, unplug to try Wi-Fi and reattach the cable to prefer USB. This works independently of USB auto-connect. If macOS removes the iPad display, the app briefly retains the virtual display and attempts one recovery for that same iPad. Lock, sleep, cancellation, timeout or an identity change stops recovery. macOS may also switch routes on its own. A working session is never deliberately disconnected for a route change.
- With a monitor attached, quitting the app or turning off high refresh releases the virtual display while keeping native Sidecar connected. To end the session, choose **Disconnect Sidecar** or **Disconnect & pause**. A display may still flash when macOS changes the layout.
- System Settings uses the macOS language for the virtual display name. The app can use a different language.
- Scaling follows Sidecar or a supported HiDPI size. Changing the size briefly rebuilds the virtual screen. With one main display and an iPad, the last stable placement is reused for a matching setup.
- Low latency is experimental and off by default. This preference applies when the app creates a new USB connection with a separate main display. Switching the mirror on and off leaves the current session alone.
- The optional Control + Option + Command + I shortcut opens settings.
- Test FPS shows a moving pattern for about 17–20 seconds. Over Wi-Fi it measures complete frames encoded by the Mac. USB provides enqueued and displayed counts on iPad. Both try to read median video round-trip time. This covers only the link. Input-to-display latency also includes other stages. Close the window to stop.

## Why one high refresh switch?

On one wired iPad Pro, the default stream delivered 110.49 displayed FPS. Explicitly requesting 120 FPS delivered 110.97. Both runs lasted about 36 seconds. This gap was smaller than the variation within each run. See the [raw frame counts](wired-ab.csv). Since 1.6 the app keeps the existing stream when toggling the mirror or adjusting the virtual display. A brief flash is still possible when macOS changes the display layout.

## Wi-Fi and Mac mini without a monitor

- The first menu action connects the remembered iPad over Wi-Fi and enables high refresh. It initially uses the USB pairing. Hover for the name. **Other iPads** appears when alternatives are available. Choose a device explicitly if the preferred one is unavailable. Rename duplicate devices before selecting. Successful wireless choices are remembered separately. Automatic connection and Low latency requests require USB.
- If Sidecar is busy, stop [iPhone Mirroring](https://support.apple.com/en-us/120421) or AirPlay and retry. Plugging in during Wi-Fi Sidecar lets macOS choose the route. The app discards mixed samples and keeps the mirror. Wait for USB in the panel before measuring the iPad receiver.
- **iPad only** is an opt-in experiment. First connect once over USB with a monitor attached. Enable USB auto-connect, keep the app running and sign in to an unlocked Mac. When no monitor is attached, plug in that same paired iPad. This cannot provide FileVault unlock or the startup login screen.
- Turn on **iPad only** to mirror a 120 Hz virtual primary. The switch defaults to off. Existing virtual-primary users keep their preference. Users of the retired native-only option can opt in by enabling the switch.
- Keep a spare monitor available. Confirm within 15 seconds or the virtual primary will close. The helper has an independent 20-second deadline. Unplugging, attaching a monitor or quitting also triggers release. Reconnect a monitor before quitting.

### First iPad-only test

Click the question mark beside **iPad only** to review the steps. Leave the Mac awake and unlocked with its own mouse and keyboard. Keep a physical monitor within reach.

1. Enable **iPad only** in Settings. If Sidecar is active, choose **Disconnect & pause** and wait for it to close.
2. Unplug iPad USB first. Then disconnect the monitor signal cable and any other displays, including dummy plugs.
3. Wait about five seconds. Unlock the paired iPad and reconnect its USB cable. If the display is blank after about 40 seconds, reconnect the monitor and check the app menu.
4. When the desktop appears and responds to input, choose **Keep virtual display** within 15 seconds. Leave the iPad connected over USB.
5. After confirmation, choose **Test FPS** to measure frames reported as displayed by iPad over USB. Scaling, reconnecting, disconnecting and turning off high refresh separately are unavailable while iPad is the only screen.

When a monitor returns after confirmation, SideFlash tries once to restore the secondary mirror if the same paired USB session is still active and auto-connect is enabled and unpaused. This does not reconnect Sidecar.

One Mac mini produced 65.1, 94.5 and 65.4 displayed FPS across three runs. The virtual display ran at 120 Hz. See the [test notes](Measurements.md).

## When the main display flashes or looks washed out

macOS can remember different HDR settings for different display combinations. In [System Settings → Displays](https://support.apple.com/guide/mac-help/mh40768/mac), select the physical monitor. Check **High Dynamic Range** with the monitor alone, then with native Sidecar and with high refresh. If you want consistent output, match the latter two to your preferred monitor-only setting. This option requires a supported display.

**Keep main display settings** is on by default. The app takes an in-memory snapshot before it connects or disconnects Sidecar or changes the high refresh layout. After two stable readings on the same independent main display, it tries to restore the exact supported resolution, scaling and refresh rate, followed by HDR and the chosen color profile. It checks the result after each attempt. It never adjusts Night Shift or brightness.

Checks stop on lock, sleep, a different monitor, mirroring of the main display or changes to unrelated displays. The app skips writes while System Settings is in front or iPad is the only screen. It does not enforce settings between transitions. HDR relies on private CoreDisplay interfaces. macOS may remember restored settings. Check Displays if a setting could not be restored. Monitors may still briefly flash during signal changes.

## Privacy and scope

There are no accounts, analytics or uploads. Preferences and the Sidecar identifiers for USB and Wi-Fi stay on the Mac. User-initiated tests briefly filter local Mac video statistics and, on USB, the iPad log stream in memory. No raw logs are saved by the app. Missing or ambiguous results show a dash.

Tested on an Apple silicon Mac running macOS 27.3 with one iPad Pro over Wi-Fi and USB. The minimum build target is macOS 14. Other devices and OS versions need testing. SidecarCore, virtual display classes and device log services are private interfaces that Apple may change. Regular high refresh uses a separate primary screen.
