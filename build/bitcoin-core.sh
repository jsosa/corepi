#!/usr/bin/env bash
# CP-03. Run on x86_64 Linux in a fresh, empty build directory.
set -euo pipefail
export LC_ALL=C
root=$PWD
mkdir sdk evidence
exec > >(tee evidence/build.log) 2>&1
jobs=${JOBS:-4}
source "$(dirname "$0")/toolchain.sh"
fetch "$core_url/bitcoin-$version.tar.gz" "$source_hash"
tar xf "bitcoin-$version.tar.gz"
install_sdk
export PATH="$root/sdk/bin:$PATH"
compilers=(sdk/bin/arm*-buildroot-linux-gnueabihf-gcc)
host=$("${compilers[0]}" -dumpmachine)
sysroot=$("$host-gcc" -print-sysroot)
flags='-march=armv6 -marm -mfpu=vfp -mfloat-abi=hard'
"$host-g++" --version
"$host-ld" --version
cmake --version
qemu-arm --version
echo "Target $host, sysroot $sysroot, flags $flags"
cd "bitcoin-$version"
make -C depends -j"$jobs" HOST="$host" NO_QT=1 NO_IPC=1 NO_ZMQ=1 NO_USDT=1 \
    CFLAGS="-Os $flags" CXXFLAGS="-Os $flags"
cmake -S . -B build -G Ninja --toolchain "$PWD/depends/$host/toolchain.cmake" \
    -DCMAKE_BUILD_TYPE=MinSizeRel -DBUILD_TESTS=OFF -DBUILD_GUI=OFF \
    -DBUILD_BITCOIN_BIN=OFF -DBUILD_DAEMON=ON -DBUILD_CLI=ON -DENABLE_WALLET=ON \
    -DENABLE_IPC=OFF -DENABLE_EXTERNAL_SIGNER=OFF -DWITH_ZMQ=OFF -DWITH_CCACHE=OFF
cmake --build build --parallel "$jobs" --target bitcoind bitcoin-cli
cd "$root"
for name in bitcoind bitcoin-cli; do
    "$host-strip" --strip-all -o "$name" "bitcoin-$version/build/bin/$name"
    sha256sum "$name"
    stat -c '%n %s bytes' "$name"
    file "$name"
    "$host-readelf" -hlAd "$name" > "evidence/$name.elf"
    grep -E 'Class:|Machine:|Flags:|Tag_CPU_arch:|Tag_ABI_VFP_args:|NEEDED|interpreter:' "evidence/$name.elf"
    grep -q 'Class:.*ELF32' "evidence/$name.elf"
    grep -q 'Machine:.*ARM' "evidence/$name.elf"
    grep -q 'Version5 EABI, hard-float ABI' "evidence/$name.elf"
    grep -Eq 'Tag_CPU_arch: v6(KZ|K)?$' "evidence/$name.elf"
    grep -q 'Tag_ABI_VFP_args: VFP registers' "evidence/$name.elf"
done
mkdir -m700 regtest
for name in bitcoind bitcoin-cli; do
    qemu-arm -cpu arm1176 -L "$sysroot" "./$name" -regtest -datadir="$root/regtest" --version
done
echo 'PASS ARM1176 version smoke tests'
