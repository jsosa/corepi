#!/usr/bin/env bash
# Run in a new private directory. Use only a disposable CP-10 fixture.
set -euo pipefail
umask 077
export LC_ALL=C.UTF-8
source "$(dirname "$0")/toolchain.sh"
root="$builder/.."
here="$root/config"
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
archive="$tc.tar.xz"
fetch_input "$sdk_url" "$archive" "$sdk_hash"
sysroot="${archive%.tar.xz}/arm-buildroot-linux-gnueabihf/sysroot"
tar xf "$archive" -C sdk --strip-components 1 \
    "$sysroot"/lib/{ld-linux-armhf.so.3,libatomic.so.1,libatomic.so.1.2.0,libc.so.6,libgcc_s.so.1,libm.so.6} \
    "$sysroot"/usr/lib/{libstdc++.so.6,libstdc++.so.6.0.34}
revision=$(setting linux.firmware)
kernel=$(setting linux.version)
base="https://raw.githubusercontent.com/raspberrypi/firmware/$revision"
while read -r digest name; do
    fetch_input "$base/boot/$name" "boot/$name" "$digest"
done < "$root/os/firmware.sha256"
nls="$base/modules/$kernel/kernel/fs/nls"
while read -r digest path; do
    fetch_input "$nls/${path##*/}" "$path" "$digest"
done < "$root/os/modules.sha256"
python3 - <<'PY'
import lzma
from pathlib import Path
for path in Path("modules").glob("*.xz"):
    path.with_suffix("").write_bytes(lzma.decompress(path.read_bytes()))
PY
grep -v '  waveshare13/' "$here/runtime.sha256" | shasum -a 256 -c -
# Only read the local policy and disposable inputs. Never copy the wallet.
python3 "$root/os/initramfs.py" --cp10 --fixture-dir "$3" | tee archive.txt
common=$(setting archive.common_sha256)
grep -Fx "CP10 common SHA256 $common" archive.txt
if [[ ${LEGACY_CP11:-0} == 1 ]]; then
    python3 "$builder/image.py" --cp10 --waveshare13
    shasum -a 256 -c "$here/runtime.sha256"
else
    python3 "$builder/image.py" --cp10 --waveshare13 --alpha
    grep -v '  waveshare13/config.txt$' "$here/runtime.sha256" | shasum -a 256 -c -
    shasum -a 256 -c "$here/boot.sha256"
fi
shasum -a 256 boot/probe.gz corepi-cp10.img > local.sha256
