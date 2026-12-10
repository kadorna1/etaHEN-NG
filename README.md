# etaHEN-NG 2.5C

![etaHEN-NG](https://github.com/kadorna1/etaHEN-NG/blob/main/etaHEN-Icon.jpg)

etaHEN-NG is a community fork of the [etaHEN/etaHEN](https://github.com/etaHEN/etaHEN) all-in-one homebrew enabler for jailbroken PlayStation 5 consoles. This repository is owned by `kadorna1`; GitHub records `etaHEN/etaHEN` as its parent project. It keeps etaHEN features and credits while maintaining a firmware-aware ShellUI port and integrating upstream kstuff-ng.

**Current release: etaHEN-NG 2.5C (stable)**

## 2.5C changes

- Added independent Game Overlay Menu toggles for CPU temperature, GPU temperature, and fan speed.
- The fan reading is current fan PWM duty converted to a percentage. It is not an RPM reading.
- CPU and GPU temperature toggles operate independently from CPU usage and GPU VRAM usage.
- Preserved the etaHEN stacked overlay and OnionHEN translucent horizontal bar, with sensor groups displayed side by side in OnionHEN style.
- Removed unused legacy kstuff-lite payloads, the obsolete kstuff archive, and generated build-temporary files from the source tree. Removed the old Toolbox downloader that fetched non-NG kstuff and claimed to replace the bundled startup payload.

See [RELEASE_NOTES.md](RELEASE_NOTES.md) for the complete change list against the etaHEN parent and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for the source audit and credits.

The development branch also contains a hardware-verified startup autoload fix and a five-level background transparency setting for both overlay styles. It adds the `★ etaHEN-NG Toolbox` Settings row with NG artwork and removes unused assets. The published 2.5C stable artifact predates those changes.

## Features

- etaHEN-NG Toolbox in Settings, with a Home screen shortcut on supported firmware.
- Embedded kstuff-ng v1.04 startup through the first-hop ELF loader, with readiness and firmware checks.
- Firmware-profiled ShellUI paths and compatibility checks; the current source-backed etaHEN userland profile set ends at firmware 13.60.
- Game Overlay Menu with Off, etaHEN, and OnionHEN FPS styles; five placement choices including Top Center.
- CPU and GPU usage, independently selectable CPU and GPU temperatures, optional fan duty, RAM, IP, and FPS readings.
- etaHEN plugins and payloads, Game Dumper integration, FTP and Klog services, cheats, game options, Rest Mode controls, and the other inherited etaHEN Toolbox features.

## Compatibility

The bootstrapper requires an exact firmware profile before kernel-facing startup. The checked-in profile set includes firmware through 13.60. The kstuff-ng source contains newer offset tables, but those tables do not extend etaHEN-NG userland support. See [BUILDING-NG.md](BUILDING-NG.md) for the exact profile scope and startup checks.

The base launcher, Toolbox, FPS styles, game launch, and Rest Mode were exercised on hardware with the previous build. The new 2.5C sensor toggles have not yet been independently verified on console hardware. GitHub Actions builds and packages the release.

## Quick start

1. Jailbreak the console and start a compatible first-hop `elfldr` listening on port `9021`.
2. Send `etaHEN-NG.elf` from the 2.5C release once after boot.
3. Let etaHEN-NG load its bundled kstuff-ng and services, then open `Settings > etaHEN-NG Toolbox`.

Do not preload another kstuff payload. etaHEN-NG checks for an already-active kstuff instance and stops startup if it detects a conflict.

## Build from source

Read [BUILDING-NG.md](BUILDING-NG.md) for the pinned toolchain, source revisions, firmware checks, and startup flow. The GitHub Actions workflow builds the ELF and bootstrapper, verifies checksums, and publishes a stable release when a `v*` tag is pushed.

The current build uses PS5 Payload SDK v0.43 and kstuff-ng v1.04 at commit `81264f45cf0fe1cb920710e143f39dd968db46ea`. The build downloads and checksum-verifies PS5Debug-NG and ps5-app-dumper payloads before embedding them.

## Game overlay settings

| Menu option | Stored setting | Description |
|---|---|---|
| FPS Counter Style | `overlay_fps_style` | `0` Off, `1` etaHEN, `2` OnionHEN |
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
