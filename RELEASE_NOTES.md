# Unreleased changes since 2.5D

- kadorna1: Split kstuff-ng's core `READY` from `FPKG_READY`. A 13.60 cold-boot capture showed the Toolbox and etaHEN payload autoload proceeding while kstuff-ng's asynchronous FPKG installation was still running. The patched kstuff-ng manager now reports completion after initial FPKG and worker validation; the bootstrapper waits for that result before autoload and skips autoload on failure or timeout. This ordering change awaits console validation.
- kadorna1: Updated the bundled build input from [EchoStretch/kstuff-ng v1.04](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.04) to [v1.05](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.05), pinned at `544e13614e605324f4614257b9e5a9959c9f79f1`. Upstream v1.05 reduces background CPU overhead and hardens FPKG loading, Rest Mode, ShellUI patching, and internal cleanup. The etaHEN-NG PID-bound READY handshake, SDK link settings, and firmware 7.00+ security-flag copy path still apply to the new source. Firmware profile checks pass; this build awaits console validation.
- kadorna1: Removed unconditional process attachment from JSON, MC4, SHN, Trainer XML, and downloaded XML patch activation. The 13.60 log showed Terminator 2D stopped rendering even when a cheat was rejected before any write. Ordinary patches now use OnionHEN's credited DMAP process backend without ptrace; attachment is reserved for mapping an unreadable, explicitly zero-filled code cave. On 13.60, clean autoload and activation of Terminator 2D Infinite-Time and Inf Hp were confirmed; logs show verified DMAP writes without attachment, and the game remained responsive. The owner confirmed the other tested cheats and patches worked correctly.
- kadorna1: Added a Toolbox shortcut to Sony's native Retail Debug Settings. An explicit native request bypasses the 11.00+ Toolbox route and model redirect; other Debug Settings navigation still opens etaHEN-NG Toolbox. Confirmed on firmware 13.60.
- kadorna1: Audited JSON, MC4, SHN and Trainer XML parsing. Invalid or mismatched byte lines are skipped; an uninitialized JSON absolute-address flag and the Trainer `<Absolute>0</Absolute>` interpretation are fixed. Cheat writes now preflight module bases, addresses, original bytes, overlaps, and pattern matches. Writes are verified and rolled back on failure. An unreadable direct address cannot create a code cave. The 13.60 memory transport uses OnionHEN's credited DMAP process backend.
- kadorna1: Added PS-Game-Patch, Itemzflow, and CheatRunner XML loading to the Cheats menu, with exact title/version filtering and typed values for bytes, integers, floating point, UTF-8/UTF-16LE, masks, and 32-bit relative-jump detours. Unsupported or malformed patch entries are rejected as a whole. Imported patches preserve their author in the menu metadata and can be toggled off using the original bytes captured on activation.
- kadorna1: Added a five-source XML downloader for the Itemzflow/PS-Game-Patch collection, CheatRunner Patches, GoldHEN Patch Repository, SharpEmu PS5, and SharpEmu PS4. Each source is checked against its upstream commit, extracted to a private staging tree, and swapped into its own folder after successful extraction; hand-installed XML files are left untouched.
- kadorna1: Indexed XML by its internal TitleID list so game-named patch files and multi-title files load without a slow full-directory scan during each Cheats menu request. A source update refreshes the index while preserving already active patch restore state. GitHub Actions host package refresh now uses Ubuntu's package source when a runner's unrelated third-party feed is unavailable.
- kadorna1: Added [TeeKay87's HEN Cheats Collection](https://github.com/TeeKay87/HEN-Cheats-Collection) to the Toolbox cheats source selector. The downloader extracts its `cheats/{json,mc4,shn}` folders into etaHEN's existing layout, tracks revisions per source, and records a new revision only after a successful download and extraction.
- kadorna1: Fixed large cheats cache updates by moving the JSON token pool from the utility thread stack to the heap, replacing repeated full-index scans with one in-memory filename lookup, refreshing indexes immediately after download, and preventing repeated fault logging. The Cheats menu now stops quickly if the utility is unresponsive, skips dependent requests after version lookup failure, and explains when no cheat matches the installed patch.
- kadorna1: Added spfi970, Shambhala222, and Kylin Core as separately tracked Cheats Repo Sources. The importer reads spfi970's nested RAR5 MC4 trainers with the BSD-licensed libarchive port from PS5SX2, skips locked archives with a count, installs Shambhala222's MC4 files, and flattens Kylin's preferred JSON files. Source suffixes preserve files from other repositories. The source selector remains visible alongside loaded cheats; each menu lookup now has a 1.5-second utility timeout while downloads retain a separate worker-thread timeout.
- kadorna1: Cheat cache rebuilds now choose the newest upstream file commit for duplicate game ID, patch version, and format across all six sources, with a deterministic source order for ties. Downloads pin the archive revision and verify its matching file-history manifest. A daily workflow refreshes those manifests; older source files remain available on disk but are no longer combined in the active cache.
- kadorna1: Added verified caches for portable host build tools, PS5 Payload SDK v0.43, and SQLite. Cache keys track the runner image, package candidates, and pinned source checksums. A cold and a cache-hit GitHub Actions build both passed.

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
