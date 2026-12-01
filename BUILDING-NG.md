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
Likewise, kstuff's 14.xx kernel tables do not by themselves establish full
etaHEN userland or feature support on 14.xx. The standard kstuff-ng build also
leaves its optional 14.x FPKG profiles disabled; that optional path is not
enabled in this release.

The added userland profiles are sourced from the published
[GronedWaffel/etahen-11.00-13.60 profile data](https://github.com/GronedWaffel/etahen-11.00-13.60/blob/89123ffbc9d14a4515c74800b00124595de60348/Source%20Code/include/port_firmware.h).
Some profiles in that source are marked supported-profile-not-hardware-confirmed;
a passing build is not console validation.

## SELF decryption pager-table coverage

The SELF decryption path also needs a per-firmware pager-table RVA in
`libSelfDecryptor/source/selfpager.c`. That table now covers:

- 10.20, 10.40 and 10.60: `0xDE04F0`.
- 11.00 and 11.20: `0xDF1940`.
- 11.40 and 11.60: `0xDF1960`.
- 12.00, 12.02, 12.20, 12.40, 12.60 and 12.70: `0xDF2860`.
- 13.00 and 13.20: `0xE038D0`.
- 13.40, 13.42 and 13.60: `0xE03910`.

These pager-table RVAs are taken from
[ps5-payload-dev/ftpsrv `self-prospero.c`](https://github.com/ps5-payload-dev/ftpsrv/blob/master/self-prospero.c).
11.40's pager-table location is known, but 11.40 remains outside this etaHEN
profile's supported set because the profile source has no matching Relapse
entry; a pager-table mapping alone is not enough to claim end-to-end support.

## Successful CI build

The source revision `38456b8b6fa09a9ea5a8862485f8728f5352e279` completed
the full PS5 Payload SDK v0.43 CI pipeline on 2026-12-01, including the
bundled kstuff-ng build, embedded services, final `etaHEN.elf`, ELF
validation, and artifact upload. This confirms reproducible compilation,
not firmware runtime validation.

## Reproducing the build

The GitHub Actions workflow pins:
- PS5 Payload SDK v0.43 (SHA-256 checked).
- kstuff-ng at commit 3efbaecef980069c2be3a475899c99a690e5c9a7.
- ps5debug-NG v1.3.3 and ps5-app-dumper v2.10, each SHA-256 checked.

On a push to main with [release] in the commit message, the workflow builds
the final etaHEN-NG.elf entrypoint through the unpacker target. It also uploads
the compressed bootstrapper as etaHEN-NG-bootstrapper.elf.lzma for diagnostics,
validates the ELF header and checksums, and publishes the experimental
v2.5B-NG1 GitHub release. Pull requests and manual workflow dispatches build
artifacts without publishing.

The ELF is a kernel payload. Do not treat CI success as proof of runtime
compatibility; test on the intended firmware with a recovery path, and never
load a second kstuff instance into a session where one is already active.
