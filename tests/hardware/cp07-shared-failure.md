# CP-07 fixed-layout export — FAIL

The maintainer reported a failure and supplied a Pi Zero LCD photograph
on 2026-12-15. The original stays private. The screen showed

```text
COREPI CP07
FAILED
LINUX 6.18.33+
SHARED B TEST
DUMMY DATA ONLY
BOOT OUT RPC OK
ROUND 2 OF 3
1 IMPORT RO OK
FAIL WRITE COUNT
```

The [fixed-layout build](../../docs/test-results/m2-cp07-shared.md)
reached its round-two counter check after sync, raw image comparison and
file readback. The old check required a successful statistics read, exactly
one completed write, one sector written and zero in-flight requests at
both samples. The display did not identify the failing condition or its
values. Treat the disposable card as modified. Reinsertion verification
was never reached. The earlier read-only success remains separate.

The maintainer requested ordinary file copying. The [replacement](../../docs/cp07-shared.md)
uses a single FAT volume, exclusive creation and file-level readback.
There is no raw-sector write or exact write-count assumption.
