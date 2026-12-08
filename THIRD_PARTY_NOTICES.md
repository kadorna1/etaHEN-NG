# Third-Party Notices

etaHEN-NG is based on the LightningMods etaHEN project. Original copyright notices and bundled license texts remain in the source tree.

## Core components

- **etaHEN** — LightningMods, [LightningMods/etaHEN](https://github.com/LightningMods/etaHEN). The original code remains under its upstream GPL-3.0-or-later terms and retains its file-level notices.
- **kstuff-ng v1.04** — EchoStretch, [EchoStretch/kstuff-ng](https://github.com/EchoStretch/kstuff-ng). The upstream ELF is embedded by etaHEN-NG; the upstream GPL-3.0 license is available in the kstuff-ng source repository. etaHEN-NG's loader and integration patches are by kadorna1.
- **PS5 ELF loader and ptrace injector base** — John Törnblom, [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk), and the file-level notices in `Source Code/libelfldr`, `Source Code/libNineS`, `Source Code/bootstrapper`, and `Source Code/unpacker`. Preserve the notices and GPL terms in those files.
- **ShellUI ptrace synchronization** — the private-stack and wait-for-SIGTRAP approach is adapted from [kadorna1/OnionHEN-NG](https://github.com/kadorna1/onionHEN-NG); its source comment retains the `kylin-core` attribution for the safety rationale. The etaHEN integration and error-propagation changes are by kadorna1.
- **Settings menu label and icon routing** — the firmware-fingerprinted NPXS40008 Hermes label patch and runtime Settings-icon URI redirection are adapted from [kadorna1/OnionHEN-NG](https://github.com/kadorna1/onionHEN-NG). The etaHEN-NG label, image asset path, and integration are by kadorna1.
- **HomeUI top-navigation shortcut and icon focus handling** — the firmware-profiled Hermes/RNPS shortcut patch and ReactButton focus-icon behavior are adapted from [kadorna1/OnionHEN-NG](https://github.com/kadorna1/onionHEN-NG). The etaHEN-NG Toolbox route, embedded icon integration, and managed-decrypt-hook wiring are by kadorna1; OnionHEN/LightningMods notices remain in the imported source files.
- **SHA-1 implementation** — Steve Reid's public-domain implementation is used to refresh the Hermes bytecode footer hash after the HomeUI shortcut patch; its attribution and public-domain notice are retained in `Source Code/shellui/include/sha1.hpp`.
- **OnionHEN FPS sampling interface and visual style** — OnionHEN/LightningMods, adapted from the [kadorna1 OnionHEN-NG fork](https://github.com/kadorna1/onionHEN-NG). The etaHEN-NG FPS-style integration is by kadorna1; the original OnionHEN copyright notice is retained in the sampler files.
- **HDE64 disassembler** — Vyacheslav Patkov; file-level copyright notice is retained in the relevant FPS code.

## Bundled libraries

Bundled libraries keep their upstream license and copyright notices in their source directories. This includes pugixml, tiny-json, libNidResolver, cJSON, SDL, libgit2, zlib, and the 7-Zip SDK. Consult each component's accompanying `LICENSE`, `COPYING`, or source-file header for its specific terms.

## etaHEN-NG changes

Original etaHEN-NG firmware, loader, ShellUI, branding, and integration patches in this fork are authored by **kadorna1**. This attribution does not replace or supersede any original contributor or third-party notice.
