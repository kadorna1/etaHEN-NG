# etaHEN-NG Release Notes

etaHEN-NG continues the [LightningMods/etaHEN](https://github.com/LightningMods/etaHEN) 2.5B codebase. This fork retains the existing etaHEN toolbox, daemon, plugin, and homebrew features while updating the kstuff integration and firmware-facing ShellUI and loader paths.

## Changes compared with the original etaHEN fork

| Area | Original etaHEN baseline | etaHEN-NG port |
|---|---|---|
| Fake package support | Embedded kstuff-lite path | Bundled upstream kstuff-ng v1.04, loaded through the first-hop ELF loader |
| Payload and daemon startup | Legacy spawn assumptions and an unsynchronized ShellUI stager | Uses the active libkernel handle, waits for child initialization and the pre-main breakpoint, launches kstuff and etaHEN services through the first-hop loader, runs remote function and syscall stubs on a private stack, and waits for the ShellUI stager's SIGTRAP before restoring its thread state |
| Firmware support | Existing firmware-specific offsets and ShellUI routes | Uses the kstuff-ng and kernel profiles for supported firmware through 13.60; avoids the unverified legacy ShellCore `/data` patch above 8.20 |
| Debug Settings | Standard `debug_settings` screen | On 11.00+, hooks the React Native Settings methods and routes the native screen to `debug_settings_old`, where etaHEN can supply its legacy Toolbox resources |
| FPS counter | etaHEN-style counter | Game Overlay Menu selector for Off, etaHEN, or OnionHEN style, using the OnionHEN sampler interface for the latter |
| Paths and assets | Existing system and data paths | Keeps ShellUI file access in its `/user/data` sandbox view, keeps privileged bootstrapper paths in `/data`, handles both RNPS icon locations, and refreshes the installed launcher image on existing installs |
| Branding and credits | etaHEN branding and contributor view | etaHEN-NG icon, startup toast text, and About page credit for kadorna1 |

## etaHEN-NG patches by kadorna1

- Replaced the embedded kstuff-lite payload with upstream kstuff-ng v1.04 and adapted it for the pinned PS5 SDK build.
- Reworked payload startup around the first-hop ELF loader, including libkernel/syscall-stub resolution, process initialization waits, ptrace diagnostics, and ordered service startup.
- Ported private-stack remote calls and the wait-for-SIGTRAP ShellUI injection sequence from kadorna1's OnionHEN-NG implementation. The injector validates ELF loading, argument setup, memory protection/copy operations, and thread creation; ELF injection requires the resolved `pthread_create` symbol, while an unavailable `malloc` symbol no longer blocks this syscall-based path. The separate legacy remote-library helpers check their `malloc` dependency before use.
- Added firmware-aware routing from React Native Debug Settings to etaHEN's legacy Toolbox on firmware 11.00 and newer. URI rewriting matches the exact `function` query parameter.
- Added a guard before ShellCore access for the legacy `/data` sandbox signatures, which are only verified through firmware 8.20.
- Kept legacy sysentvec pause/resume behind verified firmware profiles. On firmware 11.00+, the UI reports that kstuff-ng has no compatible pause API and avoids changing stale kernel offsets or the saved UI state.
- Added the three-choice FPS style selector and OnionHEN FPS sample reader.
- Updated the root project icon and the console launcher image, made the bootstrapper refresh installed icon files, restored the original startup progress toast, changed the post-load welcome toast to `etaHEN-NG 2.5B AIO HEN By LM & kadorna1` / `Welcome to etaHEN-NG` (with the preview fallback `etaHEN-NG Running`), and added kadorna1 to the Toolbox About page.
- Updated README and release documentation to distinguish inherited etaHEN features, etaHEN-NG changes, and third-party components.

## Compatibility notes

- The bundled kstuff-ng release provides firmware profiles through 13.60. etaHEN-NG's own offsets and compatibility checks remain firmware-profile based.
- The old ShellCore `/data` patch is deliberately skipped above 8.20 because etaHEN-NG does not have verified signatures for newer ShellCore builds.
- The old sysentvec pause toggle is deliberately unavailable on firmware 11.00 and newer. kstuff-ng does not expose a supported pause API for that control.
- The syscall audit found no evidence that the working PS5 ELF-loader syscall IDs should be renumbered for 13.60. This port keeps the SDK syscall constants and PS5-specific loader calls rather than guessing at firmware-specific replacements.
- ShellUI accesses persistent user data through `/user/data`; privileged bootstrapper and daemon code use `/data`. These are different process views of the same storage and are not interchangeable.

## Attribution

Original etaHEN code and its upstream contributors remain credited in the Toolbox and README. Third-party component credits and license locations are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
