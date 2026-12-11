# libarchive RAR reader provenance

This directory copies the minimal libarchive 3.8.9 reading subset and PS5
configuration from [Swordpdf/PS5SX2](https://github.com/Swordpdf/PS5SX2),
commit `6ca7271e90ae0b7907d602fdd2543ba1796edfb6`, path
`ps5/third_party/libarchive/`. PS5SX2 credits the original
[libarchive/libarchive](https://github.com/libarchive/libarchive) project and
documents the PS5 configuration as its port. The library is BSD 2-Clause;
the license and file-level notices are retained in `COPYING` and the sources.

etaHEN-NG uses this reader to unpack the MC4 files inside spfi970's RAR5
archives. The importer and its path checks are by kadorna1. No spfi970 cheat
files are vendored here.
