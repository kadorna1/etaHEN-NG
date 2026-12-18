# etaHEN-NG release build and firmware support

## Current build baseline

This working port builds the primary PS5 payload, `etaHEN-NG.elf`, through the
unpacker target and bundles upstream kstuff-ng v1.05 from:

- Repository: https://github.com/EchoStretch/kstuff-ng
- Pinned commit: `544e13614e605324f4614257b9e5a9959c9f79f1`
- PS5 Payload SDK: v0.43 (SHA-256 verified)

The 2.5D release remains the stable v1.04 baseline. This v1.05 development
build requires new console testing. The project owner confirmed startup, the Toolbox, both FPS styles,
overlay transparency, sensor toggles, game launch, Rest Mode, and the Settings
row on firmware 13.60. The workflow applies
`tools/patch_kstuff_ng.py` to the clean upstream checkout to add etaHEN's
core and FPKG readiness protocol and firmware-specific security-flag copy path,
then runs firmware consistency checks before compiling.

The workflow uses the base runner's compiler, linker, and common utilities. It
checks Ubuntu candidate versions for CMake, Ninja, NASM, YASM, and CMake's
shared libraries, then restores those tools as a portable cache keyed by the
runner image and package versions. A cold run downloads and extracts the signed
Ubuntu packages into a private build prefix; later runs verify the files and
reuse that prefix without installing packages into the fresh VM.
The SDK and SQLite build share a separate cache keyed by their pinned SHA-256
digests; a cache hit is used only after both source archives and the extracted
SDK/compiler, SQLite header, and library pass integrity checks.

## Firmware detection and offset selection

The bootstrapper calls `sceKernelGetProsperoSystemSwVersion()` before its
kernel-facing etaHEN startup work, shifts the reported version by 16 bits, and
requires an exact match in its firmware allowlist. CI verifies that this
allowlist equals the union used by each of etaHEN's five libhijacker offset
lookups:

- `allproc`
- `security_flags`
- `qa_flags`
- `utoken_flags`
- `root_vnode`

All five lookup functions currently contain the same **66 exact firmware
profiles**, through 13.60. The allowlist is also checked to be a subset of
kstuff-ng's own runtime offset dispatcher. Firmware 13.60 is represented as
`V1360 = 0x13600000` in etaHEN and dispatcher code `0x1360` after the
firmware code is shifted by 16 bits.

The requested newer etaHEN userland profiles include 11.00, 11.20, 11.60,
12.00, 12.02, 12.20, 12.40, 12.60, 12.70, 13.00, 13.20, 13.40, 13.42 and
13.60. **11.40 is not a complete etaHEN userland profile** in this source set.

The profiles were ported from the published
[GronedWaffel/etahen-11.00-13.60 profile data](https://github.com/GronedWaffel/etahen-11.00-13.60/blob/89123ffbc9d14a4515c74800b00124595de60348/Source%20Code/include/port_firmware.h).
That source explicitly marks some profiles as not hardware-confirmed. A
successful compilation does not turn those profiles into hardware-validated
support.

## Bundled kstuff-ng startup sequence

On firmware 3.00 and newer, the bootstrapper sends its embedded kstuff-ng ELF
to the already-running first-hop elfldr at `127.0.0.1:9021`, following
OnionHEN's loading path. It does not load `/data/etaHEN/kstuff.elf`, and legacy
`no_kstuff` marker files are ignored. Do not load an independent kstuff
payload before etaHEN-NG; an active kstuff capability is treated as a hard
conflict and etaHEN services are not started.

kstuff-ng performs its own R0GDB firmware detection and dispatches the
corresponding kernel offset table. After `core_main()` has completed
successfully and the core hook result is validated, it writes a status record
to `/data/etaHEN/kstuff.status`:

`READY <firmware-code> <process-id>`

Before loading, the bootstrapper removes the old status file. It accepts a new
`READY` record only when its PID is still live, the firmware code matches
etaHEN's detection, and OnionHEN's `mprotect` capability probe succeeds. Old
status records cannot satisfy the handshake. The bootstrapper waits up to 30
seconds for core readiness; an explicit core error, firmware mismatch, failed capability probe,
status-file failure or timeout stops startup before the utility and main
etaHEN services are launched.

After kstuff readiness is confirmed, the bootstrapper also sends the embedded
etaHEN Utility and etaHEN Daemon ELFs through the same first-hop elfldr
listener. Each service sets a discoverable process name at entry, and the
bootstrapper waits for each process before continuing. This avoids the local
`sceKernelSpawn`/ptrace preparation path that failed for Utility on the 13.60
test console. The Utility ELF is still written to `/data/etaHEN/daemons/util.elf`
for the daemon's restart path.

For startup autoload, the main daemon signals
`/system_tmp/etahen_autoload_ready` after its Toolbox startup attempt has
finished. The bootstrapper clears any stale marker before launching the
daemon, then waits up to 60 seconds for this signal. On firmware with FPKG
support, kstuff-ng's power monitor publishes `FPKG_READY` only after its
initial FPKG patch and worker validation complete, or
`ERROR_FPKG_INITIALIZATION` on failure. The bootstrapper waits up to 90
seconds for `FPKG_READY` and rechecks the live PID and capability before
scanning marked `.auto_start` payloads. On firmware without FPKG support,
kstuff-ng publishes `FPKG_READY` after its other startup work. On kstuff-ng firmware,
autoloaded ELFs and wrapped `.plugin` payloads are sent through the same
first-hop loader as the bundled services. A missing signal, stopped daemon, or
failed kstuff recheck skips autoload.
The privileged scanner checks `/data/etaHEN/plugins` and
`/data/etaHEN/payloads` (where the bootstrapper creates its default folders)
before the older `/user/data` fallback. ShellUI creates `.auto_start` markers
through its `/user/data` sandbox view of those folders.

The kstuff-ng build patch uses `kernel_copyin` for security-flag writes below
firmware 7.00 and `kernel_iommu_copyin` from 7.00 onward. Firmware 13.60 uses
the latter path.

Optional FPKG/resume setup failures disable the optional FPKG feature for that
session without preventing the independent kstuff core from initializing. A
detected already-active kstuff instance remains a hard conflict. Firmware
below 3.00 continues through the existing Byepervisor path.

## kstuff-ng firmware coverage

The pinned upstream kstuff-ng revision contains **72 firmware offset dispatch cases**
spanning 1.00 through 14.23. This describes kstuff's kernel offset dispatcher;
it does not imply that etaHEN's userland, all optional features, or the
complete etaHEN release supports every firmware in that range.

The standard kstuff-ng build leaves its optional 14.x FPKG profiles disabled.
The release does not enable that optional path, and etaHEN userland support
above 13.60 is not claimed.

## SELF decryption pager-table coverage

The SELF decryption path also requires a firmware-specific pager-table RVA in
`libSelfDecryptor/source/selfpager.c`. The current table covers:

- 10.20, 10.40 and 10.60: `0xDE04F0`
- 11.00 and 11.20: `0xDF1940`
- 11.40 and 11.60: `0xDF1960`
- 12.00, 12.02, 12.20, 12.40, 12.60 and 12.70: `0xDF2860`
- 13.00 and 13.20: `0xE038D0`
- 13.40, 13.42 and 13.60: `0xE03910`

These pager-table RVAs are based on
[ps5-payload-dev/ftpsrv self-prospero.c](https://github.com/ps5-payload-dev/ftpsrv/blob/master/self-prospero.c).
The existence of the 11.40 pager mapping does not make 11.40 a complete
etaHEN profile.

## CI invariants and build

The workflow runs `tools/check_firmware_profiles.py` before compiling. It
checks that:

1. The five etaHEN userland offset functions have identical firmware case sets.
2. The bootstrapper allowlist matches those five functions exactly.
3. kstuff-ng has a dispatcher entry and table file for every etaHEN profile,
   including 13.60.
4. etaHEN and kstuff use the same readiness-status path, and autoload waits for
   the FPKG validation result.
5. The status writer emits a newline-terminated firmware/PID record and the
   bootstrapper validates the child PID before accepting READY.
6. kstuff, Utility, and the main daemon all launch through the first-hop
   elfldr; the bootstrapper waits for each etaHEN service process by name.

The release pipeline also checksum-verifies the PS5 Payload SDK, the pinned
PS5Debug and app-dumper payloads, then validates the final x86-64 ELF and its
SHA-256 manifest. Pushing a `v*` tag after merging to `main` runs the same
build and publishes a stable GitHub release with the binary, checksums, build
information, README, build notes, release notes, and third-party notices.

CI success confirms compilation and packaging only. It does not validate
console behavior for changes in the tagged build. Do not preload another
kstuff build.
