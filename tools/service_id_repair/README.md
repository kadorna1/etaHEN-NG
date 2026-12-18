# Service-ID repair test utility for certain PS4 games

This one-time test utility addressed one malformed installed-title record on the firmware 13.60 test console. It only matches the exact record captured on that system. It leaves USB extended storage and game files untouched.

The utility backs up the internal `app.db` and `appinfo.db` databases under `/data/etaHEN/db-backups`. It converts six whitespace-only `SERVICE_ID_ADDCONT_ADD_2` through `_7` values to empty strings and preserves the valid `_1` link.

The title ID, content ID, storage metadata ID, original JSON fragments and all six database values must match. The utility aborts on a mismatch. Both updates share one transaction, with integrity checks before and after the changes. The release package excludes this test utility.

## Findings

Multiple captures showed a ShellCore `invalid string position` exception during the storage scan for certain PS4 games. One capture reproduced the failure without etaHEN or kstuff running. SQLite integrity checks passed despite malformed metadata. [skimasklover](https://github.com/skimasklover) independently documented a similar metadata pattern. [EchoStretch/kstuff-ng issue #57](https://github.com/EchoStretch/kstuff-ng/issues/57) reports a similar scan failure on another console.

Tests against private database copies changed exactly one JSON field and six matching values. A deliberate mismatch left both files byte-for-byte unchanged. On the test console, both database backups were verified, the storage scan completed past the affected entry and games on the attached USB drive remained responsive.
