# etaHEN-NG release build

This fork's release workflow builds the bundled kstuff.elf from the pinned
[kadorna1/kstuff-ng](https://github.com/kadorna1/kstuff-ng) revision
3efbaecef980069c2be3a475899c99a690e5c9a7 (version 1.01), rather than using
the old bundled-kstuff binary associated with etaHEN 2.5B.

## Firmware offset coverage

The bundled kstuff-ng revision explicitly registers 72 firmware tables from
1.00 through 14.23, including 12.00, 12.02, 12.20, 12.40, 12.60, 12.70,
13.00, 13.20, 13.40, 13.42 and 13.60.

etaHEN also has userland kernel-data lookups in libhijacker; they are not
provided by kstuff. Those lookups now include 11.00, 11.20, 11.60 and all the
12.00–13.60 profiles listed above. 11.40 is intentionally not enabled because
the public source-backed profile set used for these offsets excludes it.
Likewise, kstuff's 14.xx tables do not by themselves establish full etaHEN
support on 14.xx, so the release does not claim that.

The added userland profiles are sourced from the published
[GronedWaffel/etahen-11.00-13.60 profile data](https://github.com/GronedWaffel/etahen-11.00-13.60/blob/89123ffbc9d14a4515c74800b00124595de60348/Source%20Code/include/port_firmware.h).
Some profiles in that source are marked supported-profile-not-hardware-confirmed;
a passing build is not console validation.

## Reproducing the build

The GitHub Actions workflow pins:
- PS5 Payload SDK v0.43 (SHA-256 checked).
- kstuff-ng at commit 3efbaecef980069c2be3a475899c99a690e5c9a7.
- ps5debug-NG v1.3.3 and ps5-app-dumper v2.10, each SHA-256 checked.

On a push to main with [release] in the commit message, the workflow builds
etaHEN-NG.elf and etaHEN-NG.elf.lzma, validates their presence and ELF header,
and publishes the experimental v2.5B-NG1 GitHub release. Pull requests and
manual workflow dispatches build artifacts without publishing.

The ELF is a kernel payload. Do not treat CI success as proof of runtime
compatibility; test on the intended firmware with a recovery path, and never
load a second kstuff instance into a session where one is already active.
