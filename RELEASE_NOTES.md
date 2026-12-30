# etaHEN-NG 2.6a

## Changes since 2.5E

- Updated the embedded kstuff-ng to [EchoStretch v1.06](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.06) at pinned commit `d99b4af5520fcbd3d23ce7d0784dcdc5ded5f7a5`.
- The build retains both upstream firmware variants. etaHEN detects firmware automatically and loads the 13.60-and-below or 14.xx ELF through the first-hop loader. No user input or external kstuff file is used. CI also keeps both ELFs as checksummed test artifacts.
- Added exact etaHEN kernel offset profiles for 14.00, 14.10, 14.20, 14.22, 14.23, 14.40 and 14.42, based on the pinned PS5 Payload SDK source. Unsupported firmware still stops before kernel-facing startup.
- Updated the PS5 Payload SDK to v0.50 with a pinned rebuilt CRT for 14.23–14.42, and the embedded PS5Debug-NG to 1.3.5. CI builds and checksums both kstuff variants and the final etaHEN ELF.
- Updated the source version, Toolbox About labels, welcome toast and build metadata to 2.6a.

The 14.xx etaHEN paths have not been tested on a console. SELF pager decryption remains unavailable on 14.xx because upstream reports that reading native game SELF code can crash the console. Optional ShellUI and Rest Mode behavior also needs hardware validation.

# 2.5E (E stands for Etahen-NG!)

## Changes since [etaHEN-NG 2.5D](https://github.com/kadorna1/etaHEN-NG/releases/tag/v2.5D)

### Startup and Rest Mode

- Updated the bundled kstuff-ng from v1.04 to [EchoStretch’s v1.05](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.05), using the same revision in [kadorna1’s fork](https://github.com/kadorna1/kstuff-ng/commit/544e13614e605324f4614257b9e5a9959c9f79f1).
- Startup now waits for package validation before loading additional payloads. If validation fails or times out, etaHEN-NG skips autoload.
- Clarified **Stop etaHEN Utility when entering Rest Mode**. With this option off, the Toolbox shortcut and numeric FPS overlay returned after sign-in during one short wake test with certain PS4 games on USB storage. An earlier overnight test with certain PS5 games and the option on lost both UI features. The overnight result with the option off remains unverified.

### Toolbox, cheats and XML patches

- Added a single **Retail Debug Settings** shortcut inside the Toolbox. The regular Settings entry still opens etaHEN-NG.
- Expanded the cheat catalog to six sources. The four additions are TeeKay87, spfi970, Shambhala222 and Kylin Core. Download controls stay visible when cheats are available.
- Cache rebuilds select the newest upstream file commit for each game ID, patch version and format. The download order no longer decides which duplicate appears. Large imports use less stack space, and individual menu lookups time out after 1.5 seconds.
- Fixed a freeze when switching cheats on or off in certain PS5 games. Invalid entries are rejected, and failed changes are rolled back.
- Added five XML patch collections covering Itemzflow, CheatRunner, GoldHEN and SharpEmu’s PS4 and PS5 catalogs. The menu matches patches by title ID and installed version, including files named after a game. Downloads preserve manually installed files and author credits.

### Build and validation

- GitHub Actions checks cached host tools, PS5 Payload SDK v0.43 and SQLite before reuse. Build metadata records the kstuff-ng repository and revision.
- The separate service-ID repair utility used during storage testing is excluded from the release package.
- Testing on firmware 13.60 covered earlier development builds. The 2.5E console test is pending.

The etaHEN-NG changes are by **kadorna1**. Thanks to LightningMods and the etaHEN, kstuff-ng, OnionHEN, cheat and patch collection contributors. See the [third-party credits](https://github.com/kadorna1/etaHEN-NG/blob/main/THIRD_PARTY_NOTICES.md) for individual projects and owners.

# etaHEN-NG 2.5D - Stable

Version 2.5D follows the [2.5C release](https://github.com/kadorna1/etaHEN-NG/releases/tag/v2.5C). It includes the startup autoload, game overlay, and Settings row changes below. The project owner confirmed these features on a PS5 running firmware 13.60; the tagged ELF is also built and checksum-verified by GitHub Actions.

## Changes since 2.5C

- kadorna1: Wait for the main daemon's Toolbox startup attempt to finish before the bootstrapper scans `.auto_start` payloads. The wait is bounded to 60 seconds, and startup skips autoload if the daemon exits or fails to signal completion.
- kadorna1: Recheck the bundled kstuff-ng READY record, live process, matching firmware and `mprotect` capability immediately before autoload. A failed recheck skips autoload.
- kadorna1: Send autoloaded ELF and wrapped `.plugin` payloads through the first-hop `elfldr` on kstuff-ng firmware. The old local spawn/ptrace route had already failed for the bundled services on 13.60.
- kadorna1: Scan privileged `/data/etaHEN/plugins` and `/data/etaHEN/payloads` for startup payloads and `.auto_start` markers, matching the directories the bootstrapper creates. Keep `/user/data` as a compatibility fallback for existing layouts; ShellUI continues to use `/user/data` in its sandbox view.
- kadorna1: Fall back to `stat()` when a filesystem reports `DT_UNKNOWN` for a payload directory entry, so a valid `.elf` or `.plugin` does not disappear from the autoload scan on that filesystem.
- kadorna1: Increased the OnionHEN bar height from 24 to 32 pixels so it covers the sensor text. Added a black background panel behind the etaHEN stacked layout and a shared five-level background transparency selector (opaque, 75%, 50%, 25%, fully transparent). Sensor text remains visible at every level.
- kadorna1: Replaced the shortened Settings row title with `★ etaHEN-NG Toolbox`. The firmware-fingerprinted Hermes patch retargets its string table entry to an equal-size rewritten help message, and changes the row's icon key from Sony's wrench to the NG artwork. The bootstrapper installs that artwork in the Settings texture directory.
- kadorna1: Removed obsolete release binaries, duplicate artwork, an unused legacy FPS payload, and generated encrypted Toolbox XML from source control. The build regenerates the encrypted XML from the editable sources.
- Updated the Toolbox About labels, post-load toast version, source version, build metadata, README, and release package to 2.5D. The toast retains its other wording and `LM & kadorna1` credit.
- Third-party code and artwork retain their original credits; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The 2.5D-specific patches above are by kadorna1.

# etaHEN-NG 2.5C - Stable

etaHEN-NG 2.5C builds on the [etaHEN/etaHEN 2.5B source](https://github.com/etaHEN/etaHEN), the parent of this fork. It keeps the inherited etaHEN Toolbox and services while maintaining the kstuff-ng integration, firmware-aware ShellUI port, and overlay work in this fork.

## Changes compared with the etaHEN parent

| Area | etaHEN parent | etaHEN-NG 2.5C |
|---|---|---|
| Fake package support | Legacy embedded kstuff-lite path | Pins upstream kstuff-ng v1.04 and loads the bundled build through the first-hop ELF loader. |
| Startup | Legacy spawn assumptions | Verifies child initialization, kstuff readiness and firmware, then starts the Utility and main daemon through the first-hop loader. |
| Firmware handling | Existing offsets and ShellUI routes | Exact firmware profile gate through 13.60, updated userland and ShellUI routes, and guarded legacy patches. |
| Debug Settings | Stock menu route and label | Firmware-fingerprinted Toolbox label, route and icon handling on supported firmware. |
| Home screen | No etaHEN-NG shortcut | Firmware-profiled top-navigation shortcut and selected-state icon handling. |
| Game overlay | etaHEN sensor rows | Off/etaHEN/OnionHEN FPS style, Top Center position, independent CPU/GPU temperature toggles, fan duty toggle, and matching stacked or horizontal layout. |
| Project identity | etaHEN branding | etaHEN-NG icon and launcher artwork, 2.5C post-load toast, and kadorna1 contributor credit. |

## etaHEN-NG patches by kadorna1

- Replaced the active embedded kstuff-lite path with upstream kstuff-ng v1.04 at commit `81264f45cf0fe1cb920710e143f39dd968db46ea`. Removed unused legacy kstuff-lite payloads and the unreferenced kstuff archive from the source tree.
- Removed the obsolete Toolbox action that downloaded non-NG kstuff and claimed to replace the startup payload. Its IPC command number remains reserved, but new etaHEN-NG builds reject the operation.
- Added build-time kstuff-ng readiness reporting and firmware security-flag handling. The bootstrapper requires a live child PID, matching firmware code, a successful capability probe, and a READY status before it starts etaHEN services.
- Changed service startup to load kstuff-ng, Utility, and the main daemon through the first-hop `elfldr` at port 9021, and wait for each service to appear. Startup stops on an explicit kstuff error, firmware mismatch, failed capability probe, timeout, or already-active kstuff conflict.
- Added the exact firmware profile gate and consistency checks for etaHEN's userland offsets, kstuff-ng offset dispatch, and status handshake. The kstuff-ng offset tables extend beyond etaHEN-NG's supported userland profile set; the project claims support only through 13.60.
- Ported the private-stack remote-call and wait-for-SIGTRAP ShellUI injection sequence from kadorna1's OnionHEN-NG fork. Added checks around ELF loading, argument setup, memory protection and copy operations, and thread creation.
- Added firmware-fingerprinted Debug Settings routing, Toolbox row labeling, and Settings icon redirection. The HomeUI top-navigation shortcut uses firmware-specific profiles and keeps the custom icon visible in its selected state.
- Added the OnionHEN horizontal overlay and FPS sample integration alongside etaHEN's stacked style. The selector switches Off/etaHEN/OnionHEN; layout and position updates rebuild the overlay immediately. etaHEN style falls back to the native FPS sampler when its PS4 BC feed is unavailable.
- Fixed FPS sample publication and reading: the sample writer keeps its sequence marked in progress until the record is complete, reader status identifies missing or invalid samples, and native titles use the native sampler without a second BC hook.
- Added Game Overlay Menu toggles for CPU temperature, GPU temperature, and current fan duty. CPU/GPU temperature visibility is independent from CPU/GPU usage. The fan value converts the Q10 duty reading to percent and does not claim RPM.
- Kept ShellUI persistent-data access in its `/user/data` sandbox view and privileged bootstrapper paths in `/data`. The bootstrapper refreshes launcher artwork for the Settings and HomeUI paths.
- Updated the project version to 2.5C, the About page, the post-load welcome toast, source README, root README, build notes, and third-party source inventory. The welcome toast retains its text and credits `LM & kadorna1`.
- Changed tag publishing to build from the merged main commit and create a stable GitHub release with the ELF, checksums, build information, README, build notes, and third-party notices.

## Compatibility and validation

- etaHEN-NG requires an exact supported firmware profile. The source-backed etaHEN userland profile set ends at 13.60.
- kstuff-ng v1.04 contains kernel offset tables for more firmware versions; their presence does not establish etaHEN-NG support above 13.60.
- The default kstuff-ng build keeps optional 14.x FPKG profiles disabled.
- Existing hardware validation covers the prior build's startup, Toolbox, FPS style selection, game launch, and Rest Mode. The new 2.5C sensor toggles have not yet been independently confirmed on console hardware.
- GitHub Actions verifies the pinned inputs and builds/checksums the release artifacts. CI does not simulate a PS5 console.

## Attribution

etaHEN-NG is a fork of [etaHEN/etaHEN](https://github.com/etaHEN/etaHEN). OnionHEN-derived adaptations use [kadorna1/onionHEN-NG](https://github.com/kadorna1/onionHEN-NG), whose parent is [aydencharles/onionHEN](https://github.com/aydencharles/onionHEN). See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for component owners and retained license notices.
