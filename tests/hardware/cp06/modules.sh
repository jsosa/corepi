#!/usr/bin/env bash
set -euo pipefail
revision=12eeaa12865869b07db760f4bbb7507ec6f1976c
base="https://raw.githubusercontent.com/raspberrypi/firmware/$revision/modules/6.18.33+/kernel/fs/nls"
mkdir modules
cd modules
for name in nls_iso8859-1 nls_utf8; do
    curl -fsSLO --retry 3 --proto '=https' "$base/$name.ko.xz"
done
shasum -a 256 -c <<'SUMS'
ace66b791cd0d99e31151b8bc80c1b8edf6fae16cfac60b11231d3b26f6732cb  nls_iso8859-1.ko.xz
bcb02818f98c3c8e0705d0065655e3894ff35ef8e4a359bec9970f7964141022  nls_utf8.ko.xz
SUMS
python3 - <<'PY'
import lzma
from pathlib import Path

for name in ("nls_iso8859-1", "nls_utf8"):
    Path(name + ".ko").write_bytes(lzma.decompress(Path(name + ".ko.xz").read_bytes()))
PY
