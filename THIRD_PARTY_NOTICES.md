# Third-party source audit and notices

etaHEN-NG is a fork of [etaHEN/etaHEN](https://github.com/etaHEN/etaHEN), owned by the `etaHEN` GitHub organization and historically developed by LightningMods and contributors. GitHub records that repository as the parent of [kadorna1/etaHEN-NG](https://github.com/kadorna1/etaHEN-NG). The original file headers and bundled license files remain authoritative.

This inventory maps the tracked source groups, vendored headers, SDK inputs, and release-time payload inputs to their upstream projects. Files with their own copyright or SPDX headers keep those notices; a directory-level credit does not replace them.

## Main source projects

| Included source or use | Repository and owner | Notes |
|---|---|---|
| etaHEN base, Toolbox, daemons, plugins, and inherited features | [etaHEN/etaHEN](https://github.com/etaHEN/etaHEN), owner `etaHEN` | Parent project; repository license is GPL-3.0. Original etaHEN and LightningMods notices are retained. |
| kstuff-ng v1.04 embedded by CI | [EchoStretch/kstuff-ng](https://github.com/EchoStretch/kstuff-ng), owner EchoStretch | Pinned commit `81264f45cf0fe1cb920710e143f39dd968db46ea`; GPL-3.0. `tools/patch_kstuff_ng.py` contains etaHEN-NG build-time readiness and firmware security-flag patches by kadorna1. |
| ShellUI injection and OnionHEN FPS style/sampling adaptations | [kadorna1/onionHEN-NG](https://github.com/kadorna1/onionHEN-NG), owner kadorna1 | GitHub identifies [aydencharles/onionHEN](https://github.com/aydencharles/onionHEN) as its parent. The etaHEN-NG adaptations are by kadorna1; imported source headers remain in place. |
| FPS sampling implementation | [kadorna1/onionHEN-NG](https://github.com/kadorna1/onionHEN-NG), owner kadorna1 | `Source Code/daemon/onion_fps/**` documents its adaptation from that fork; source headers retain the original notices. |
| FPS sampling design reference | [ArkSama GitHub profile](https://github.com/ArkSama), owner ArkSama | Source comments say the DCE and AGC sampling approach follows PHU Games Tools. No specific public repository for that tool was identified; etaHEN-NG credits the reference without claiming its code is vendored. |
| HDE64 instruction decoder | [TsudaKageyu/minhook](https://github.com/TsudaKageyu/minhook), owner TsudaKageyu; original author Vyacheslav Patkov | Copies in `Source Code/shellui/include/`, `Source Code/fps_elf/include/`, and `Source Code/daemon/include/onion/` retain HDE64's 2008–2009 copyright and all-rights-reserved terms. |
| Fake-key routine referenced by Byepervisor | [sleirsgoevy/ps4jb-payloads](https://github.com/sleirsgoevy/ps4jb-payloads), owner sleirsgoevy | `Source Code/bootstrapper/Byepervisor/hen/src/fkeys.cpp` retains the upstream source URL and attribution. |

The kstuff-ng build also checks out its pinned BearSSL and Intel ISA-L Crypto submodules. SQLite 3.46.1 is downloaded from sqlite.org and used to build kstuff's SQLite dependency. These build inputs are not copied into this repository; consult their upstream license files when redistributing corresponding source or binaries.

## PS5 research and firmware sources

| Tracked path or build input | Repository and owner | Attribution and license notes |
|---|---|---|
| `Source Code/bootstrapper/Byepervisor/**` | [PS5Dev/Byepervisor](https://github.com/PS5Dev/Byepervisor), owner PS5Dev | Upstream repository identifies the project as Unlicense; preserve its notices. |
| `Source Code/libelfldr/**`, checked-in `Source Code/lib/elfldr.elf.h` | [ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr), maintained by ps5-payload-dev | Source headers credit John Tornblom; GPL-3.0. The build materializes the checked-in ELF byte array. |
| `Source Code/libNineS/**` | [buzzer-re/NineS](https://github.com/buzzer-re/NineS), owner buzzer-re | PS5 ELF injector source credited in the Toolbox. No SPDX license was identified in this vendored copy; preserve its attribution and consult upstream terms. |
| `Source Code/libNidResolver/**` | [astrelsky/libNidResolver](https://github.com/astrelsky/libNidResolver), owner astrelsky | Tracked submodule source and GPL-2.0 license at `Source Code/libNidResolver/LICENSE`. |
| `Source Code/libhijacker/**` | [astrelsky/libhijacker](https://github.com/astrelsky/libhijacker), owner astrelsky | File headers retained; upstream repository is GPL-2.0. |
| `Source Code/libSelfDecryptor/**` | [Cryptogenic/PS5-SELF-Decrypter](https://github.com/Cryptogenic/PS5-SELF-Decrypter), owner Cryptogenic | The pager header cites the upstream structure; repository identifies the project as Unlicense. |
| `Source Code/daemon/include/pad.hpp` | [OpenOrbis/OpenOrbis-PS4-Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain), owner OpenOrbis | File comment links the originating pad header. |
| Firmware profile data described in `BUILDING-NG.md` | [GronedWaffel/etahen-11.00-13.60](https://github.com/GronedWaffel/etahen-11.00-13.60), owner GronedWaffel | Source-backed profile reference; the upstream repository is GPL-3.0. Some profiles are not hardware-confirmed. |
| SELF pager RVA reference described in `BUILDING-NG.md` | [ps5-payload-dev/ftpsrv](https://github.com/ps5-payload-dev/ftpsrv), owner ps5-payload-dev | `self-prospero.c` is the cited source for the pager table. |
| Downloaded and embedded PS5Debug-NG ELF | [Pharaoh2k/ps5debug-NG](https://github.com/Pharaoh2k/ps5debug-NG), owner Pharaoh2k | CI pins release 1.3.3 and verifies SHA-256 before embedding. The source project credits CTN and SiSTRo; the inherited Toolbox links to `GoldHEN/ps5debug`, which is currently unavailable at that URL. |
| Downloaded and embedded Game Dumper ELF | [EchoStretch/ps5-app-dumper](https://github.com/EchoStretch/ps5-app-dumper), owner EchoStretch | CI pins release v2.10 and verifies SHA-256 before embedding. GitHub reports no license identifier and no standalone license file is present in the repository root. |
| PS5 toolchain and import-library inputs | [ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk), owner ps5-payload-dev | CI uses SDK v0.43; the SDK repository is GPL-3.0 and also describes artifacts that originate from PS5SDK. |

## Vendored libraries and headers

| Tracked path | Upstream project and owner | License or attribution |
|---|---|---|
| `Source Code/extern/7zip-sdk/**` | [ip7z/7zip](https://github.com/ip7z/7zip), owner ip7z; authored by Igor Pavlov | 7-Zip SDK source headers specify public-domain or file-specific terms. Retain each file's header. |
| `Source Code/extern/libarchive-ps5/**` | [libarchive/libarchive](https://github.com/libarchive/libarchive), Tim Kientzle and contributors; PS5 subset and configuration from [Swordpdf/PS5SX2](https://github.com/Swordpdf/PS5SX2) | libarchive 3.8.9 BSD 2-Clause reading subset copied from PS5SX2 commit `6ca7271e90ae0b7907d602fdd2543ba1796edfb6`. Retained `COPYING`, file-level notices, and [provenance](Source%20Code/extern/libarchive-ps5/PROVENANCE.md). BLAKE2 files use their included CC0/OpenSSL/Apache terms under CC0. |
| `Source Code/extern/cJSON/**` | [DaveGamble/cJSON](https://github.com/DaveGamble/cJSON), Dave Gamble and contributors | MIT; copyright and terms are in the source headers. |
| `Source Code/extern/pfd_sfo_tools/**` | [bucanero/pfd_sfo_tools](https://github.com/bucanero/pfd_sfo_tools), owner bucanero; original tools by flatz | The included README credits flatz. No GitHub SPDX license or standalone license file was found in this copy. |
| `Source Code/extern/pugixml-1.15/**` | [zeux/pugixml](https://github.com/zeux/pugixml), Arseny Kapoulkine | MIT; `Source Code/extern/pugixml-1.15/LICENSE.md`. |
| `Source Code/extern/tiny-json/**` | [rafagafe/tiny-json](https://github.com/rafagafe/tiny-json), Rafa Garcia | MIT; `Source Code/extern/tiny-json/LICENSE`. |
| `Source Code/util/source/mc4decrypter/aes.c` | [kokke/tiny-AES-C](https://github.com/kokke/tiny-AES-C), owner kokke | Derived from tiny-AES-C; upstream identifies the project as public domain under The Unlicense. |
| `Source Code/util/source/mc4decrypter/base64.c` | [hostap / wpa_supplicant](https://w1.fi/cgit/hostap/), maintained by Jouni Malinen and contributors | The file credits Jouni Malinen and permits BSD distribution; canonical upstream is hosted at w1.fi. |
| `Source Code/include/microhttpd.h`, `libmicrohttpd.a` | [GNU libmicrohttpd](https://github.com/Karlson2k/libmicrohttpd), GNU Project; GitHub mirror by Karlson2k | LGPL-2.1-or-later and eCos dual license; see the upstream COPYING terms. |
| `Source Code/include/minizip/**`, `libminizip.a` | [madler/zlib contrib/minizip](https://github.com/madler/zlib/tree/develop/contrib/minizip), owner madler; original MiniZip by Gilles Vollant with Zip64 work by Even Rouault and Mathias Svensson | File headers state the same use and distribution conditions as zlib; retain those notices. |
| `Source Code/include/SDL2/**`, SDL archives under `Source Code/lib/` | [ps5-payload-dev/SDL](https://github.com/ps5-payload-dev/SDL), owner ps5-payload-dev; based on [libsdl-org/SDL](https://github.com/libsdl-org/SDL), Sam Lantinga and contributors | zlib license and file-level notices. Khronos EGL/OpenGL registry headers retain their [EGL](https://github.com/KhronosGroup/EGL-Registry) and [OpenGL](https://github.com/KhronosGroup/OpenGL-Registry) registry notices. |
| `Source Code/include/curl/**`, `libcurl.a`, `libwolfssl.a`, `libmbedtls*`, `libpsl.a` | [curl/curl](https://github.com/curl/curl), [wolfSSL/wolfssl](https://github.com/wolfSSL/wolfssl), [Mbed-TLS/mbedtls](https://github.com/Mbed-TLS/mbedtls), and [rockdaboot/libpsl](https://github.com/rockdaboot/libpsl) | The curl archive is built with the WolfSSL TLS backend per `Source Code/util/CMakeLists.txt`; preserve each upstream license. |
| `Source Code/include/git2/**`, `libgit2.a` | [libgit2/libgit2](https://github.com/libgit2/libgit2), libgit2 contributors | Keep the notices distributed with the libgit2 headers and source archive. |
| `Source Code/include/ini.h` | [benhoyt/inih](https://github.com/benhoyt/inih), Ben Hoyt | The header contains the upstream attribution and license notice. |
| `Source Code/include/json.hpp`, `Source Code/fps_elf/include/json.hpp` | [nlohmann/json](https://github.com/nlohmann/json), Niels Lohmann | MIT. The vendored header also identifies a small utility fragment from [abseil/abseil-cpp](https://github.com/abseil/abseil-cpp), Apache-2.0. JData is referenced for format documentation at [NeuroJSON/jdata](https://github.com/NeuroJSON/jdata). |
| `Source Code/include/zlib.h`, `libz.a` | [madler/zlib](https://github.com/madler/zlib), Jean-loup Gailly and Mark Adler | zlib license; retain notices. |
| `Source Code/include/zstd.h`, `libzstd.a` | [facebook/zstd](https://github.com/facebook/zstd), Meta and Zstandard contributors | BSD-style license; retain notices. |
| `libsqlite.a` and kstuff build-time SQLite | [SQLite](https://sqlite.org/), SQLite developers | SQLite is public domain. |
| `libfreetype.so`, `libharfbuzz.so`, `libfontconfig.so`, `libcairo.so`, `libicu.so`, `libpng16.so`, and Mono runtime `.so` files | [freetype/freetype](https://github.com/freetype/freetype), [harfbuzz/harfbuzz](https://github.com/harfbuzz/harfbuzz), [fontconfig/fontconfig](https://github.com/fontconfig/fontconfig), [unicode-org/icu](https://github.com/unicode-org/icu), [pnggroup/libpng](https://github.com/pnggroup/libpng), and [mono/mono](https://github.com/mono/mono) | Prebuilt runtime artifacts; exact build revisions are not recorded in the source tree. Their individual upstream licenses and notices remain applicable. Cairo is included as a prebuilt runtime artifact; this repository does not include its source or version metadata. |
| `libelfloader.a`, `libsyscalls.a`, and PS5 SDK import libraries | [ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk), owner ps5-payload-dev | Toolchain and platform import artifacts; the SDK describes its origins and terms. Sony `libSce*` libraries remain subject to the PS5 SDK and Sony terms. |

`Source Code/lib/` also contains prebuilt PS5 platform import libraries and runtime `.so` files, including `libSce*` and `libkernel*`. These platform artifacts are not etaHEN-NG-authored code and are not relicensed by the repository GPL; retain the applicable PS5 SDK and Sony notices and terms. The runtime `.so` files listed above are prebuilt artifacts without version manifests in this repository, so exact binary revisions cannot be identified from the tracked files. Project-generated archives and ELF byte arrays retain their source component's attribution.

## Other references in bundled documentation

The Toolbox can download the external [etaHEN PS5 Cheats](https://github.com/etaHEN/PS5_Cheats), [GoldHEN PS4 Cheat Repository](https://github.com/GoldHEN/GoldHEN_Cheat_Repository), [HEN Cheats Collection](https://github.com/TeeKay87/HEN-Cheats-Collection) by TeeKay87, [spfi970's PS5 MC4 trainers](https://github.com/spfi970/PS5_etaHEN_Cheat_Repository), [Shambhala222's PS5 MC4 trainers](https://github.com/Shambhala222/PS5_Cheats), and [Kylin Core cheats](https://github.com/kylin-core/kylin-core-cheats). These cheat repositories and their files are maintained separately and are not vendored or included in the release artifact; their individual creators retain credit. Links to the [LightningMods PS5 IPv6 exploit](https://github.com/LightningMods/PS5-IPV6-Kernel-Exploit), [etaHEN SDK](https://github.com/LightningMods/etaHEN-SDK), [etaHEN plugins](https://github.com/etaHEN/etaHEN-Plugins), and [ps5-rpc-client](https://github.com/jeroendev-one/ps5-rpc-client) are documentation references, not vendored source. SDL headers also contain an incidental reference to the [ViGEm DsHidMini driver](https://github.com/ViGEm/DsHidMini); that Windows alternative driver is not used by etaHEN-NG.

## etaHEN-NG original work

Firmware checks, kstuff-ng build integration and status handshake, payload startup ordering, ShellUI firmware routing, Toolbox branding, overlay settings and formatting, sensor toggles, release workflow, and the other fork-specific changes are by **kadorna1**. This credit does not replace upstream author or license notices.
