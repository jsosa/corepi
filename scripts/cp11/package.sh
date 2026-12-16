#!/usr/bin/env bash
# Run in a new private directory. Use only a disposable CP-10 fixture.
set -euo pipefail
umask 077
export LC_ALL=C.UTF-8
here=$(cd "$(dirname "$0")" && pwd)
probe="$here/../../tests/hardware/cp04"
[[ $# == 3 || $# == 4 ]] || { echo 'Usage: package.sh CORE_DIR INIT_DIR FIXTURE_DIR [DOWNLOAD_CACHE]' >&2; exit 2; }
[[ -z $(ls -A) ]] || { echo 'Expected an empty directory' >&2; exit 1; }
mkdir programs boot sdk modules
cp "$1"/{bitcoind,bitcoin-cli} "$2"/init programs/
grep '  programs/' "$here/runtime.sha256" | shasum -a 256 -c -
cache=${4:-}
fetch_input() {
    if [[ -n "$cache" ]]; then
        cp "$cache/${1##*/}" "$2"
    else
        curl -fsSL --retry 3 --proto '=https' --proto-redir '=https' "$1" -o "$2"
    fi
    echo "$3  $2" | shasum -a 256 -c -
}
archive=armv6-eabihf--glibc--stable-2026.08-1.tar.xz
fetch_input "https://toolchains.bootlin.com/downloads/releases/toolchains/armv6-eabihf/tarballs/$archive" "$archive" \
    b766622e0338afac3cc1ce000f717231b2ea9902544e27ee973be79b79caa814
sysroot="${archive%.tar.xz}/arm-buildroot-linux-gnueabihf/sysroot"
tar xf "$archive" -C sdk --strip-components 1 \
    "$sysroot"/lib/{ld-linux-armhf.so.3,libatomic.so.1,libatomic.so.1.2.0,libc.so.6,libgcc_s.so.1,libm.so.6} \
    "$sysroot"/usr/lib/{libstdc++.so.6,libstdc++.so.6.0.34}
base=https://raw.githubusercontent.com/raspberrypi/firmware/12eeaa12865869b07db760f4bbb7507ec6f1976c
while read -r digest name; do
    fetch_input "$base/boot/$name" "boot/$name" "$digest"
done < "$probe/firmware.sha256"
nls="$base/modules/6.18.33+/kernel/fs/nls"
fetch_input "$nls/nls_iso8859-1.ko.xz" modules/nls_iso8859-1.ko.xz ace66b791cd0d99e31151b8bc80c1b8edf6fae16cfac60b11231d3b26f6732cb
fetch_input "$nls/nls_utf8.ko.xz" modules/nls_utf8.ko.xz bcb02818f98c3c8e0705d0065655e3894ff35ef8e4a359bec9970f7964141022
python3 - <<'PY'
import lzma
from pathlib import Path
for path in Path("modules").glob("*.xz"):
    path.with_suffix("").write_bytes(lzma.decompress(path.read_bytes()))
PY
grep -v '  waveshare13/' "$here/runtime.sha256" | shasum -a 256 -c -
# Only read the local policy and disposable inputs. Never copy the wallet.
python3 "$probe/pack.py" --cp10 --fixture-dir "$3" | tee archive.txt
grep -Fx 'CP10 common SHA256 b71941d582f92eb2a26ad141fdad0efd26a84d46b569a1a8366845e9e2fb0461' archive.txt
python3 "$here/../cp04/image.py" --cp10 --waveshare13
shasum -a 256 -c "$here/runtime.sha256"
shasum -a 256 boot/probe.gz corepi-cp10.img > local.sha256
