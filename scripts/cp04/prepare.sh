#!/usr/bin/env bash
# Run from an empty directory after reviewing the corresponding CI run.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
probe="$here/../../tests/hardware/cp04"
run=${1:?Specify the successful Pi Zero boot probe run ID}
expected=${2:?Specify CI newc SHA-256 or CP08 common SHA-256}
[[ "$run" =~ ^[0-9]+$ && "$expected" =~ ^[0-9a-f]{64}$ ]] || exit 1
task=cp04
for option in "${@:3}"; do
    case "$option" in
        --cp05|--cp06|--cp07|--cp08|--cp09|--cp10)
            [[ "$task" == cp04 ]] || exit 1
            task=${option#--} ;;
        --waveshare13) ;;
        *) exit 1 ;;
    esac
done
mkdir boot sdk
gh run download "$run" --repo jsosa/corepi -n "$task-test-executables" -D programs
firmware=12eeaa12865869b07db760f4bbb7507ec6f1976c
while read -r digest name; do
    curl -fsSL --retry 3 --proto '=https' \
        "https://raw.githubusercontent.com/raspberrypi/firmware/$firmware/boot/$name" -o "boot/$name"
    echo "$digest  boot/$name" | shasum -a 256 -c -
done < "$probe/firmware.sha256"
archive=armv6-eabihf--glibc--stable-2026.08-1.tar.xz
curl -fsSLO --retry 3 --proto '=https' \
    "https://toolchains.bootlin.com/downloads/releases/toolchains/armv6-eabihf/tarballs/$archive"
echo "b766622e0338afac3cc1ce000f717231b2ea9902544e27ee973be79b79caa814  $archive" | shasum -a 256 -c -
# Skip unrelated SDK files whose names collide on case-insensitive macOS.
sysroot="${archive%.tar.xz}/arm-buildroot-linux-gnueabihf/sysroot"
tar xf "$archive" -C sdk --strip-components 1 \
    "$sysroot"/lib/{ld-linux-armhf.so.3,libatomic.so.1,libatomic.so.1.2.0,libc.so.6,libgcc_s.so.1,libm.so.6} \
    "$sysroot"/usr/lib/{libstdc++.so.6,libstdc++.so.6.0.34}
if [[ "$task" == cp06 || "$task" == cp07 || "$task" == cp08 || "$task" == cp09 || "$task" == cp10 ]]; then
    if [[ "$task" == cp07 ]]; then
        python3 "$probe/../cp07/fixture.py"
    fi
    bash "$probe/../cp06/modules.sh"
    python3 "$probe/pack.py" "--$task" | tee archive.txt
else
    python3 "$probe/pack.py"
fi
if [[ "$task" == cp08 || "$task" == cp09 || "$task" == cp10 ]]; then
    actual=$(awk '/^CP(0[89]|10) common SHA256 /{print $4}' archive.txt)
    [[ $(gzip -dc boot/probe.gz | shasum -a 256 | awk '{print $1}') == "$(awk '/^Uncompressed newc SHA256 /{print $4}' archive.txt)" ]] || exit 1
else
    actual=$(gzip -dc boot/probe.gz | shasum -a 256 | awk '{print $1}')
fi
[[ "$actual" == "$expected" ]] || { echo 'CI archive mismatch' >&2; exit 1; }
python3 "$here/image.py" "${@:3}"
