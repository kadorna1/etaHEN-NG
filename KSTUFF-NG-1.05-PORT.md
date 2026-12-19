# kstuff-ng v1.05 port and console test notes

## Source integration

- CI checks out [kadorna1/kstuff-ng](https://github.com/kadorna1/kstuff-ng) at `544e13614e605324f4614257b9e5a9959c9f79f1`. This is the same commit as [EchoStretch/kstuff-ng v1.05](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.05).
- Compared the official v1.04 and v1.05 tags. The changed runtime files are internal to kstuff's FPKG/A53 transport, NPDRM and FSELF hooks, ShellUI patch watcher, UELF/FPU handling, and Rest Mode manager. etaHEN-NG calls no versioned kstuff API in those files: it sends the embedded ELF through the first-hop loader and verifies a status file, process PID, firmware code, and capability. The daemon skips its legacy sysentvec pause path on 13.60.
- The etaHEN-NG patches to kstuff's `main.c`, `fpkg_manager.c`, and Makefile apply to the clean v1.05 tag. The firmware check confirms 66 etaHEN profiles, 72 kstuff dispatch cases, and 13.60 in both sets. GitHub Actions built and checksummed the initial v1.05 test ELF.

## First 13.60 cold boot

- PLDMGR loaded klogsrv, waited five seconds, and sent the v1.05 etaHEN-NG ELF. kstuff core initialization, Toolbox injection, daemon startup, and etaHEN payload autoload completed.
- The first build emitted core `READY` before asynchronous FPKG validation, so etaHEN autoloaded nanoDNS and ShadowMountPlus while FPKG installation was still running. The follow-up port waits for `FPKG_READY` before etaHEN payload autoload.
- During a test with certain PS5 games, ShellCore reported `invalid string position` in `SceAppInstallerJobQueue`. A background scan had just read metadata for certain PS4 games on USB extended storage. The console powered off.
- Two earlier partial captures from December 7 showed the same exception. [EchoStretch/kstuff-ng issue #57](https://github.com/EchoStretch/kstuff-ng/issues/57) documents a similar scan failure on another console.

## Independent reproduction after storage repair

The exception recurred with the drive attached and both etaHEN and kstuff absent. Both title databases passed SQLite integrity checks. One installed record for certain PS4 games contained six whitespace-only service IDs. [skimasklover](https://github.com/skimasklover) independently documented a similar pattern.

The separate test utility backed up both databases and cleared only those six values. Both databases passed the follow-up checks. The scan continued past the affected record with the USB drive attached.

## Results on 13.60 with USB extended storage attached

The cold boot of etaHEN-NG `6c00a7c` passed the worker check (74/74) and logged `FPKG_READY` before starting payload autoload. After a long Rest Mode cycle with certain PS5 games, the game resumed. A subsequent five-minute test with certain PS4 games on the external drive stayed responsive.

The Toolbox shortcut and FPS overlay were missing after wake. A subsequent fresh boot restored both. The PS4 test recorded readings from 53.7 to 59.6 FPS.

### Rest Mode workaround on 13.60

The affected session had `Util_rest_kill=1`. ShellUI stopped the Utility during suspend. The daemon restarted the Utility before ShellUI restarted. On wake the Utility logged a network change. No Toolbox startup appeared in the wake log.

On the same test build, the owner turned off **Stop etaHEN Utility when entering Rest Mode** and kept the ten-second delay. The Utility received the standby notification and stayed running. In a short test with certain PS4 games on USB storage, the game resumed successfully. After sign-in the Toolbox reported ready once, the launcher icon returned, and the overlay recorded 59.6, 59.0 and 59.7 FPS.

The two tests differed in sleep duration and game edition. Overnight recovery with the Utility left running remains unverified. The capture reconnected during sign-in, so it cannot establish total wake time. The one-second Toolbox readiness message measures only its final startup check.
