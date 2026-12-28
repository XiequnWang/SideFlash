# Contributing to SideFlash

[简体中文](docs/Contributing.md) · [User guide](docs/Guide.md) · [License](LICENSE)

Tests on different iPads, macOS versions and display configurations are particularly valuable. Small changes with reproducible steps are welcome.

## Build and check

Use a Mac with Apple's Command Line Tools. From a clean checkout run

```sh
sh Source/make.sh
sh Tests/run.sh
```

The build creates `SideFlash.app` in the current working directory and stops if that path exists. To keep an existing build, run the script from another empty directory using its absolute path. The app and its helpers are ad hoc signed for local use. No developer certificates, dependency manager or iPad app are needed.

Run the tests from a logged-in graphical desktop. They use a test menu bar item, simulated connection actions and sample counters. They do not start a Sidecar session or collect device logs.

| Command | Extra coverage |
| --- | --- |
| `sh Tests/run.sh --usb` | Connect one trusted iPad over USB. Checks cable observers and simulated wake events. |
| `sh Tests/run.sh --windows` | Briefly shows the settings panel and help sheet. Checks focus, reopening, screen selection and restoring a minimized window. |
| `sh Scripts/package.sh` | Builds a drag-to-install disk image, verifies it and writes a matching `.dmg.sha256` file. The app is ad hoc signed and has no Apple notarization. |
| `python3 -B Tests/update-cycle.py` | Runs the Sparkle installer on throwaway app bundles with an ephemeral key and a loopback-only server. Verifies delayed installation, relaunch, rejection of modified files and same-version handling. |

## Maintaining updates

The first build or test downloads [Sparkle 2.11.1](https://github.com/sparkle-project/Sparkle/releases/tag/2.11.1). `Source/sparkle.sh` verifies its SHA-256 before extraction. Set `SIDEFLASH_CACHE` to change the archive cache directory. The app includes the framework license. Routine builds and tests never need a release signing key.

Forks should replace the bundle ID, feed URL, public key, signing account and release URLs before distributing builds. Otherwise Sparkle can offer the upstream release. Do not commit signing material. Keep a secure independent backup of your Sparkle signing key. Losing it can require a manual upgrade for every user.

For a release, bump both bundle versions and add short bilingual notes in `docs/releases/<version>.html`. With the project key in the login Keychain, run the following from the repository root.

```sh
sh Tests/run.sh
python3 -B Tests/update-cycle.py
mkdir -p dist
(cd dist && sh ../Scripts/package.sh)
version="$(plutil -extract CFBundleShortVersionString raw Source/Info.plist)"
python3 -B Scripts/appcast.py dist "docs/releases/$version.html"
```

Verify the mounted DMG against the tagged source, test the build locally and publish the exact DMG and checksum as GitHub Release assets. Copy the signed `dist/appcast.xml` unchanged to the root of the separate `gh-pages` branch. Check the served bytes and the Sparkle result. The feed is deliberately limited to the latest Apple silicon build. No publishing credentials are needed by the app.

## Reporting a problem

First check whether native Sidecar works with SideFlash closed. Include the Mac chip and macOS version, iPad generation and iPadOS version, USB or Wi-Fi, hub if any, and any other displays. Describe how to reproduce the issue, what you expected, what happened, and whether turning off high refresh helped.

For an iPad-only issue, connect a working monitor before quitting SideFlash. Never disable FileVault or configure automatic login for a test.

**Keep reports private where it matters.** Do not post raw device logs, serial numbers, Sidecar identifiers, Apple Account details, screenshots with personal information, signing material or provisioning profiles.

## Comparing frame rates

1. Use a fixed display layout and scaling. Keep the same iPad, connection and content. Record whether the session started with a monitor or in iPad-only mode.
2. With a separate monitor connected, choose **Turn off high refresh** and leave native Sidecar connected. Run **Settings → FPS → Test FPS** with the test pattern visible.
3. Turn high refresh on, let the USB connection settle and repeat. Run several trials and report the range. Use USB to compare the iPad receiver. On Wi-Fi only the Mac's encoding rate is available.
4. Record the measurement stage, displayed count and sample duration if available. Divide total displayed frames by total seconds for a time-weighted rate. Video RTT cannot establish input latency.

The early [comparison](docs/samples.csv) and [streaming experiment](docs/wired-ab.csv) contain aggregate counters only. To reproduce the early averages run

```sh
awk -F, 'NR>1 {seconds[$1]+=$5; frames[$1]+=$7} END {for (mode in seconds) printf "%s %.2f FPS\n",mode,frames[mode]/seconds[mode]}' docs/samples.csv
```

## Code and pull requests

- `Source/Switch.m` hosts the menu bar app. `Source/Driver.m` manages the display lifecycle. `Source/FrameProbe.m` filters USB receiver statistics.
- Keep changes to connection policy testable without hardware. Check manual pauses, cable changes, cancellation, timeouts and recovery when a display disappears.
- For a new model in `Source/PanelSupport.h`, verify both the identifier and the display specification. Leave uncertain models unknown. A virtual screen's mode cannot identify a physical panel.
- Include English and Simplified Chinese UI strings. Test both appearance modes for icon changes.
- Describe what you actually tested. Distinguish simulated events from physical cable tests.
