# etaHEN-NG Release Notes

etaHEN-NG continues the [LightningMods/etaHEN](https://github.com/LightningMods/etaHEN) 2.5B codebase. This fork retains the existing etaHEN toolbox, daemon, plugin, and homebrew features while updating the kstuff integration and firmware-facing ShellUI and loader paths.

## Changes compared with the original etaHEN fork

| Area | Original etaHEN baseline | etaHEN-NG port |
|---|---|---|
| Fake package support | Embedded kstuff-lite path | Bundled upstream kstuff-ng v1.04, loaded through the first-hop ELF loader |
| Payload and daemon startup | Legacy spawn assumptions and an unsynchronized ShellUI stager | Uses the active libkernel handle, waits for child initialization and the pre-main breakpoint, launches kstuff and etaHEN services through the first-hop loader, runs remote function and syscall stubs on a private stack, and waits for the ShellUI stager's SIGTRAP before restoring its thread state |
| Firmware support | Existing firmware-specific offsets and ShellUI routes | Uses the kstuff-ng and kernel profiles for supported firmware through 13.60; avoids the unverified legacy ShellCore `/data` patch above 8.20 |
| Debug Settings | Standard `debug_settings` screen and stock menu label/icon | On 11.00+, fingerprints supported NPXS40008 Hermes bundles before changing the fixed-length menu label to `etaHEN-NG Tools`; routes the entry to `debug_settings_old` and redirects its icon request to the embedded etaHEN-NG image |
| Home screen shortcut | No etaHEN top-navigation shortcut | Adds a firmware-fingerprinted HomeUI top-navigation Toolbox shortcut, routed through the managed bundle decrypt hook and the existing Toolbox route |
| FPS counter and layout | etaHEN vertical sensor overlay | Game Overlay Menu selector for Off, etaHEN, or OnionHEN style; etaHEN keeps the stacked sensor layout, while OnionHEN uses a translucent horizontal bar with side-by-side sensors. etaHEN styling falls back to the native sampler on PS5-native games when its feed is unavailable |
| Paths and assets | Existing system and data paths | Keeps ShellUI file access in its `/user/data` sandbox view, keeps privileged bootstrapper paths in `/data`, and refreshes the launcher image for both Settings and HomeUI icon resolution |
| Branding and credits | etaHEN branding and contributor view | etaHEN-NG project and launcher artwork, post-load welcome toast, Toolbox About page, and contributor credit for kadorna1 |

## etaHEN-NG patches by kadorna1

- Replaced the embedded kstuff-lite payload with upstream kstuff-ng v1.04 and adapted it for the pinned PS5 SDK build.
- Reworked payload startup around the first-hop ELF loader, including libkernel/syscall-stub resolution, process initialization waits, ptrace diagnostics, and ordered service startup.
- Ported private-stack remote calls and the wait-for-SIGTRAP ShellUI injection sequence from kadorna1's OnionHEN-NG implementation. The injector validates ELF loading, argument setup, memory protection/copy operations, and thread creation; ELF injection requires the resolved `pthread_create` symbol, while an unavailable `malloc` symbol no longer blocks this syscall-based path. The separate legacy remote-library helpers check their `malloc` dependency before use.
- Ported the firmware-fingerprinted NPXS40008 Hermes Settings label patch and runtime Settings-icon URI redirection from kadorna1's OnionHEN-NG implementation. The Settings row uses `etaHEN-NG Tools` to fit the stock fixed-length field; opening it displays the full `★ etaHEN-NG Toolbox` XML title. The launcher artwork is read from `/user/data/etaHEN/etahen.png` while etaHEN-NG is active, preserving the stock icon outside the active hook.
- Ported the firmware-fingerprinted OnionHEN HomeUI top-navigation slot patch, including the 13.60 HomeUI profile, and connected it to the managed RNPS decrypt hook as well as the ioctl fallback. Its `OnionHEN?NavUI=1` action opens etaHEN-NG Toolbox. Added the ReactButton focus-state icon mirror so the custom image remains visible while selected.
- Refreshes the embedded etaHEN-NG launcher artwork into `/system_ex/vsh_asset/onionhen.png` during bootstrap and redirects the Settings icon resolver to that image.
- Added firmware-aware routing from React Native Debug Settings to etaHEN's legacy Toolbox on firmware 11.00 and newer. URI rewriting matches the exact `function` query parameter.
- Added a guard before ShellCore access for the legacy `/data` sandbox signatures, which are only verified through firmware 8.20.
- Kept legacy sysentvec pause/resume behind verified firmware profiles. On firmware 11.00+, the UI reports that kstuff-ng has no compatible pause API and avoids changing stale kernel offsets or the saved UI state.
- Added the three-choice FPS style selector, Top Center overlay position, and OnionHEN FPS sampler integration. etaHEN style keeps the stacked sensor rows; OnionHEN style now uses its original translucent horizontal monitor bar with side-by-side sensor groups. Style, sensor, and position changes rebuild the matching layout immediately. The selector updates etaHEN and OnionHEN marker files directly, avoiding the slow daemon reload that left the previous style active. The native sampler now stays active for PS5-native titles in either visual style; etaHEN styling prefers its own PS4 BC feed and falls back to native samples without installing a second BC hook. Added native sampler status and counter diagnostics to klogsrv for troubleshooting PS5-native games.
- Replaced the ShellUI `read()` interception used by the etaHEN FPS field with a sample feed published by the injected FPS payload. The payload now checks the etaHEN style marker while running, so switching to OnionHEN or Off stops new etaHEN FPS notifications even when that payload is already present in the game.
- Fixed the shared FPS sample seqlock writer so its sequence remains marked as in-progress until the record is fully written. Added reader status codes and logs to identify missing, malformed, or stale sample files.
- Updated the root project icon and console launcher image, made the bootstrapper refresh both launcher image paths on each start, restored the original startup progress toast, changed the post-load welcome toast to `etaHEN-NG 2.5B AIO HEN By LM & kadorna1` / `Welcome to etaHEN-NG` (with the preview fallback `etaHEN-NG Running`), and added kadorna1 to the Toolbox About page.
- Updated README and release documentation to distinguish inherited etaHEN features, etaHEN-NG changes, and third-party components.

## Compatibility notes

- The bundled kstuff-ng release provides firmware profiles through 13.60. etaHEN-NG's own offsets and compatibility checks remain firmware-profile based.
- The old ShellCore `/data` patch is deliberately skipped above 8.20 because etaHEN-NG does not have verified signatures for newer ShellCore builds.
- The old sysentvec pause toggle is deliberately unavailable on firmware 11.00 and newer. kstuff-ng does not expose a supported pause API for that control.
- The syscall audit found no evidence that the working PS5 ELF-loader syscall IDs should be renumbered for 13.60. This port keeps the SDK syscall constants and PS5-specific loader calls rather than guessing at firmware-specific replacements.
- ShellUI accesses persistent user data through `/user/data`; privileged bootstrapper and daemon code use `/data`. These are different process views of the same storage and are not interchangeable.

## Attribution

Original etaHEN code and its upstream contributors remain credited in the Toolbox and README. Third-party component credits and license locations are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
