# kstuff-ng v1.05 port and console test notes

## Source integration

- The embedded build pins [EchoStretch/kstuff-ng v1.05](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.05) at `544e13614e605324f4614257b9e5a9959c9f79f1`.
- Compared the official v1.04 and v1.05 tags. The changed runtime files are internal to kstuff's FPKG/A53 transport, NPDRM and FSELF hooks, ShellUI patch watcher, UELF/FPU handling, and Rest Mode manager. etaHEN-NG calls no versioned kstuff API in those files: it sends the embedded ELF through the first-hop loader and verifies a status file, process PID, firmware code, and capability. The daemon skips its legacy sysentvec pause path on 13.60.
- The etaHEN-NG patches to kstuff's `main.c`, `fpkg_manager.c`, and Makefile apply to the clean v1.05 tag. The firmware check confirms 66 etaHEN profiles, 72 kstuff dispatch cases, and 13.60 in both sets. GitHub Actions built and checksummed the initial v1.05 test ELF.

## First 13.60 cold boot

- PLDMGR loaded klogsrv, waited five seconds, and sent the v1.05 etaHEN-NG ELF. kstuff core initialization, Toolbox injection, daemon startup, and etaHEN payload autoload completed.
- kstuff's FPKG worker retry succeeded (`74/74` records; installation result `1/0`). The first build emitted core `READY` before asynchronous FPKG validation, so etaHEN autoloaded nanoDNS and ShadowMountPlus while FPKG installation was still running. The follow-up port adds `FPKG_READY` after initial FPKG and worker validation and waits for it before etaHEN payload autoload. This follow-up requires console testing.
- While Vampire Survivors was running, `SceShellCore` terminated with `std::__sce_v2::out_of_range` (`invalid string position`) in `SceAppInstallerJobQueue`, immediately after a background `PlayGoCore::GetStorageInfo` scan ended at `EP9000-CUSA07410_00-00000000GODOFWAR`. The game then faulted in its save-data thread and the console powered off. The external USB drive was connected. The preceding storage entry is a marker for the scan location, not proof that God of War itself is malformed.
- Two partial captures from December 7 show the same ShellCore exception and call stack, with no kstuff or etaHEN service lines in those captures. [EchoStretch/kstuff-ng issue #57](https://github.com/EchoStretch/kstuff-ng/issues/57) documents the same installer-thread exception after the same storage entry on another console, across kstuff versions. A malformed installed-title/database entry is therefore a stronger lead than a v1.05-only hook regression. The source audit cannot rule out all runtime interactions.

## Independent reproduction after storage repair

- With the PS4 extended-storage drive connected, PLDMGR autoload was disabled and only klogsrv and ftpsrv were launched. No etaHEN or kstuff process was running. ShellCore again threw the same `invalid string position` exception immediately after the God of War scan and shut the console down. This rules out the new kstuff-ng source as the cause of this particular shutdown.
- Read-only copies of `/system_data/priv/mms/app.db` and `appinfo.db` both pass SQLite integrity checks. God of War's `AppInfoJson` and six `appinfo.db` records contain whitespace-only `SERVICE_ID_ADDCONT_ADD_2` through `_7` values (`\r\n  `); `_1` is a valid link to `CUSA11480`. No other title has whitespace-only service IDs in the captured `app.db` JSON. [skimasklover/Relapse-RDR2-Fix](https://github.com/skimasklover/Relapse-RDR2-Fix) independently identified the same malformed-value pattern with the same ShellCore exception.
- A guarded one-shot repair utility is staged in `tools/service_id_repair`. Its offline test changed exactly those six values in both database copies, and a deliberate mismatch rolled back both files unchanged. The console databases have not been modified by this utility yet.

## Next isolation step

Keep the external USB drive connected throughout diagnosis and validation: installed games on every storage device must work. Build and apply the guarded service-ID repair after checking its backup and exact-match conditions, then capture a clean boot and storage scan with the drive attached. Only after the standalone scan is stable should the updated v1.05 etaHEN-NG build be tested with games and Rest Mode.
