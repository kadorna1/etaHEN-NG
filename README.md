# etaHEN-NG 2.6a

[If you like my work PLEASE donate!](https://paypal.me/imsobrokeitsnotevenf)

![etaHEN-NG](https://github.com/kadorna1/etaHEN-NG/blob/main/etaHEN-Icon.jpg)

etaHEN-NG is a community fork of the [etaHEN/etaHEN](https://github.com/etaHEN/etaHEN) all-in-one homebrew enabler for jailbroken PlayStation 5 consoles. This repository is owned by `kadorna1`; GitHub records `etaHEN/etaHEN` as its parent project. It keeps etaHEN features and credits while maintaining a firmware-aware ShellUI port and integrating upstream kstuff-ng.

**2.6a requires console testing.** [2.5D](https://github.com/kadorna1/etaHEN-NG/releases/tag/v2.5D) remains the last release validated by the project owner on firmware 13.60.

## 2.6a changes

- CI builds both [EchoStretch kstuff-ng v1.06](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.06) variants from one pinned source revision. The bootstrapper detects the console firmware and loads the matching embedded ELF automatically; no user setting or external kstuff file is needed.
- Added exact etaHEN kernel profiles for 14.00, 14.10, 14.20, 14.22, 14.23, 14.40 and 14.42 using the [PS5 Payload SDK offset table](https://github.com/ps5-payload-dev/sdk/blob/ca939c8d983adfce23df9d58d803695452424e3b/crt/kernel.c). The build uses SDK v0.50 with that revision's CRT and embeds PS5Debug-NG 1.3.5.
- The 14.xx etaHEN paths need console testing. Firmware 14.01 and 14.02 have no exact profile in this build. SELF pager decryption still returns unsupported on 14.xx because upstream reports that reading native game SELF code can crash the console.

## 2.5E changes since 2.5D

- Added a Toolbox Settings entry for Sony's native Retail Debug Settings. The explicit request bypasses the firmware 11.00+ Toolbox redirect; the normal Settings row continues to open the Toolbox. Confirmed on firmware 13.60.
- XML patches now appear in the Cheats menu when their title ID and installed game version match. The parser accepts etaHEN Trainer XML plus PS-Game-Patch, Itemzflow, and CheatRunner `Patch/Metadata/PatchList/Line` XML. Supported values include byte strings, 16/32/64-bit integers, 32/64-bit floats, UTF-8 and UTF-16LE, and pattern based `mask` and `mask_jump32` lines. An unknown or malformed line rejects its whole patch entry. Files in the conventional etaHEN, `/data/user/patches`, CheatRunner, and GoldHEN folders are discovered without moving them.
- The Cheats menu has a separate XML Patch Source selector with five collections: [Itemzflow's PS-Game-Patch source](https://github.com/illusionyy/PS-Game-Patch), [CheatRunner Patches](https://github.com/Vivian1987/CheatRunner_Patches), [GoldHEN Patch Repository](https://github.com/Encapsulate/GoldHEN_Patch_Repository), [SharpEmu PS5 patches](https://github.com/sharpemu/ps5patches), and [SharpEmu PS4 patches](https://github.com/sharpemu/ps4patches). Each source is pinned to the upstream commit when downloaded, stored separately under `/data/etaHEN/patches/sources`, and replaced only after its archive has been extracted.
- XML discovery indexes each file's internal title IDs at utility startup and after a download, including files named after a game rather than its title ID. Newly downloaded patches appear when the Cheats menu is reopened; an active patch keeps its captured restore bytes until it is disabled.
- Fixed a freeze when enabling cheats in certain PS5 games. On firmware 13.60, the owner confirmed that the game remained responsive when toggling the tested cheats. Activation checks the original data and rolls back failed changes.
- The 2.5E build embedded EchoStretch's kstuff-ng v1.05 from [kadorna1/kstuff-ng](https://github.com/kadorna1/kstuff-ng). On firmware 13.60 the Toolbox started after core readiness and payload autoload waited for FPKG validation. See the [v1.05 port and test notes](KSTUFF-NG-1.05-PORT.md) for the Rest Mode issue.
- Added [TeeKay87's HEN Cheats Collection](https://github.com/TeeKay87/HEN-Cheats-Collection) as a third Cheats Repo Source option. Its PS4 and PS5 JSON, MC4, and SHN files install into etaHEN's existing cheats folders. Each source has separate update tracking, and a failed download can be retried.
- Fixed the cheats cache rebuild after downloading a large collection: cache lookup now reads each index once, JSON parsing keeps its token pool off the utility thread stack, and downloads refresh the index before reporting success. The Cheats menu bounds its wait if the utility stops responding and shows a clear status when no cheat matches the installed patch. Cheat files still require an exact title and patch version match.
- Added [spfi970's PS5 MC4 trainers](https://github.com/spfi970/PS5_etaHEN_Cheat_Repository), [Shambhala222's PS5 MC4 trainers](https://github.com/Shambhala222/PS5_Cheats), and [Kylin Core's PS4/PS5 catalog](https://github.com/kylin-core/kylin-core-cheats) to the Cheats Repo Source selector. spfi970's RAR archives are unpacked with a vendored PS5 libarchive reader; password-protected archives are reported and skipped. Kylin's preferred JSON files are flattened from its `titles/` tree. Source suffixes keep these files alongside cheats from other repositories, and each source has separate update tracking.
- The Cheats source and download controls remain visible when a matching cheat is loaded. The game-version and cheat-list requests each wait at most 1.5 seconds for the utility daemon; long downloads and cache rebuilds run in the existing worker thread.
- Cheat cache rebuilds keep one active resource per game ID, patch version, and format. When sources overlap, the file with the newest upstream commit wins; equal timestamps use a fixed source order. Source files remain on disk, while the active cache selects one. Each download verifies its per-file history manifest against the exact upstream revision before import. A daily workflow refreshes those manifests from the six original repositories.
- The 2.5E GitHub Actions build verified and reused cached host tools, PS5 Payload SDK v0.43 and SQLite. See the [2.5E changelog](RELEASE_NOTES.md) for that release's summary and test coverage.

## 2.5D changes

- Startup autoload waits until the Toolbox has finished starting and kstuff-ng is still ready. Marked `.elf` and `.plugin` payloads load through the first-hop loader on supported kstuff-ng firmware.
- Both game overlay styles have a five-level background transparency selector. The OnionHEN bar is taller, and etaHEN style has its own background panel.
- The Settings row reads `★ etaHEN-NG Toolbox` and uses the NG icon instead of the stock wrench.
- Removed obsolete release binaries, duplicate artwork, an unused legacy FPS payload, and generated encrypted Toolbox XML from source control. The build regenerates the XML assets.

The project owner confirmed the startup, Toolbox, overlays, and Settings changes on a PS5 running firmware 13.60. See [RELEASE_NOTES.md](RELEASE_NOTES.md) for the full 2.5D changes and the 2.5C history.

## 2.5C changes

- Added independent Game Overlay Menu toggles for CPU temperature, GPU temperature, and fan speed.
- The fan reading is current fan PWM duty converted to a percentage. It is not an RPM reading.
- CPU and GPU temperature toggles operate independently from CPU usage and GPU VRAM usage.
- Preserved the etaHEN stacked overlay and OnionHEN translucent horizontal bar, with sensor groups displayed side by side in OnionHEN style.
- Removed unused legacy kstuff-lite payloads, the obsolete kstuff archive, and generated build-temporary files from the source tree. Removed the old Toolbox downloader that fetched non-NG kstuff and claimed to replace the bundled startup payload.

See [RELEASE_NOTES.md](RELEASE_NOTES.md) for the complete change list against the etaHEN parent and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the source audit and credits.

## Features

- `★ etaHEN-NG Toolbox` in Settings, with a Home screen shortcut on supported firmware.
- Embedded kstuff-ng v1.06 startup through the first-hop ELF loader, with readiness and firmware checks in development builds. The stable 2.5D release embeds v1.04.
- Exact firmware-profiled kernel offsets through 14.42; the current 14.xx development paths still need console testing and some optional ShellUI and SELF decryption features are unavailable there.
- Game Overlay Menu with Off, etaHEN, and OnionHEN FPS styles; five placement choices including Top Center.
- CPU and GPU usage, independently selectable CPU and GPU temperatures, optional fan duty, RAM, IP, and FPS readings.
- etaHEN plugins and payloads, Game Dumper integration, FTP and Klog services, cheats, game options, Rest Mode controls, and the other inherited etaHEN Toolbox features.

## Compatibility

The bootstrapper requires an exact firmware profile before kernel-facing startup. The checked-in profile set includes 14.00, 14.10, 14.20, 14.22, 14.23, 14.40 and 14.42 in addition to the earlier profiles through 13.60. Firmware 14.01 and 14.02 are not included. The 14.xx etaHEN paths need console validation. See [BUILDING-NG.md](BUILDING-NG.md) for the exact profile scope and startup checks.

The owner tested startup autoload, the Toolbox, both FPS styles, background transparency and the Settings row on earlier builds using firmware 13.60. Other firmware profiles have not received the same hardware checks.

## Quick start

1. Jailbreak the console and start a compatible first-hop `elfldr` listening on port `9021`.
2. Send `etaHEN-NG.elf` from the 2.6a release once after boot.
3. Let etaHEN-NG load its bundled kstuff-ng and services, then open `Settings > ★ etaHEN-NG Toolbox`.

Do not preload another kstuff payload. etaHEN-NG checks for an already-active kstuff instance and stops startup if it detects a conflict.

## Build from source

Read [BUILDING-NG.md](BUILDING-NG.md) for the pinned toolchain, source revisions, firmware checks, and startup flow. The GitHub Actions workflow builds the ELF and bootstrapper, verifies checksums, and publishes a stable release when a `v*` tag is pushed.

The current development build uses PS5 Payload SDK v0.50 with a pinned 14.xx CRT and [kstuff-ng v1.06 at commit `d99b4af`](https://github.com/EchoStretch/kstuff-ng/commit/d99b4af5520fcbd3d23ce7d0784dcdc5ded5f7a5). The build downloads and checksum-verifies PS5Debug-NG and ps5-app-dumper payloads before embedding them.

## Rest Mode on firmware 13.60

If the game resumes but the Toolbox and FPS overlay disappear, open **★ Rest Mode Options** while the Toolbox is available. Try turning off **Stop etaHEN Utility when entering Rest Mode**. Older builds call this **Automatically kill the etaHEN services daemon when entering rest mode**. Both labels refer to `Util_rest_kill`.

With this option off, the Utility received the standby notification. In a short Rest Mode test with certain PS4 games on USB storage, gameplay resumed before the Toolbox and FPS overlay returned. Allow time for the UI to finish starting after sign-in. Overnight recovery remains unverified with this setting.

## Game overlay settings

| Menu option | Stored setting | Description |
|---|---|---|
| FPS Counter Style | `overlay_fps_style` | `0` Off, `1` etaHEN, `2` OnionHEN |
| Overlay Background Transparency | `overlay_transparency` | `0` opaque, `1` 75% opacity, `2` 50%, `3` 25%, `4` fully transparent |
| CPU Section | `overlay_cpu` | Average CPU usage; the All CPU Core option is separate |
| CPU Temperature | `overlay_cpu_temp` | CPU temperature in Celsius |
| GPU Section | `overlay_gpu` | VRAM usage shown in the GPU group |
| GPU Temperature | `overlay_gpu_temp` | SoC sensor 0 temperature shown as GPU temperature |
| Fan Speed | `overlay_fan_speed` | Current PWM duty from 0 to 100 percent, not RPM |
| RAM Section | `overlay_ram` | Used RAM |
| IP Address Section | `overlay_ip` | Console IP address |
| Overlay Position | `Overlay_pos` | Top Left, Top Right, Bottom Left, Bottom Right, or Top Center |

Settings are stored in `/data/etaHEN/config.ini`. Existing configs without the new temperature keys inherit the prior CPU/GPU section toggles, preserving the former overlay behavior. Fan duty is off by default.

## Thanks

Thanks to the [etaHEN project](https://github.com/etaHEN/etaHEN), owned by the `etaHEN` GitHub organization and built on the work of LightningMods and its contributors; to [EchoStretch](https://github.com/EchoStretch) for [kstuff-ng](https://github.com/EchoStretch/kstuff-ng); and to [kadorna1](https://github.com/kadorna1) for the [OnionHEN-NG fork](https://github.com/kadorna1/onionHEN-NG), whose parent is [aydencharles/onionHEN](https://github.com/aydencharles/onionHEN).

Thanks as well to the maintainers of the [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk), [elfldr](https://github.com/ps5-payload-dev/elfldr), [Byepervisor](https://github.com/PS5Dev/Byepervisor), [libhijacker](https://github.com/astrelsky/libhijacker), [libNidResolver](https://github.com/astrelsky/libNidResolver), [NineS](https://github.com/buzzer-re/NineS), [PS5-SELF-Decrypter](https://github.com/Cryptogenic/PS5-SELF-Decrypter), and the other projects listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

The etaHEN upstream README credits John Tornblom / PS5-Payload-dev, Buzzer, sleirsgoevy, ChendoChap, astrelsky, illusion, CTN and SiSTR0, and Nomadic, along with its testers and users. etaHEN-NG-specific patches in this fork are by **kadorna1**.

## License

The etaHEN-NG project source is distributed under the repository [GPL-3.0 license](LICENSE). Bundled components and platform import libraries retain their own notices and terms; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
