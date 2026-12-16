#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/toolchain.sh"
here="$builder/../tests/hardware/cp08"
src="$builder/../src"
fetch "$core_url/bitcoin-$version.tar.gz" "$source_hash"
mkdir source
tar xf "bitcoin-$version.tar.gz" -C source --strip-components=1
if [[ ${2:-} != --physical-only ]]; then
    host_hash=$(setting bitcoin.linux_host_sha256)
    fetch "$core_url/bitcoin-$version-x86_64-linux-gnu.tar.gz" "$host_hash"
    mkdir host
    tar xf "bitcoin-$version-x86_64-linux-gnu.tar.gz" -C host --strip-components=1 "bitcoin-$version/bin/bitcoind"
fi
tool=sdk/bin/arm-buildroot-linux-gnueabihf
flags=(-Wall -Wextra -Werror -Os -march=armv6 -marm -mfpu=vfp -mfloat-abi=hard -fstack-protector-strong -fPIE)
fixture="$here/fixture.py"
if [[ ${1:-cp08} == cp09 || ${1:-cp08} == cp10 ]]; then
    flags+=(-DCP09)
    fixture="$here/../$1/prepare.py"
    if [[ $1 == cp10 ]]; then flags+=(-DCP10); fi
fi
cpp=(-std=c++20 -isystem source/src -isystem source/src/univalue/include)
"$tool-gcc" "${flags[@]}" -c "$src/main.c" -o init.o
if [[ ${2:-} != --physical-only ]]; then
    "$tool-gcc" "${flags[@]}" -fsyntax-only "$here/../cp07/init.c"
    "$tool-g++" "${flags[@]}" "${cpp[@]}" -fsyntax-only "$here/../cp05/benchmark.cpp"
fi
"$tool-g++" "${flags[@]}" "${cpp[@]}" -c "$src/bitcoin/signing.cpp" -o sign.o
"$tool-g++" "${flags[@]}" "${cpp[@]}" -DDISABLE_OPTIMIZED_SHA256 -Wno-unused-parameter \
    -pie -Wl,-z,relro,-z,now -s init.o sign.o source/src/crypto/sha256.cpp \
    source/src/univalue/lib/*.cpp -o programs/init
"$tool-readelf" -Ad programs/init | grep -E 'NEEDED|Tag_CPU_arch:|Tag_ABI_VFP_args:'
if [[ ${2:-} == --physical-only ]]; then exit 0; fi
python3 "$fixture" --bitcoind host/bin/bitcoind
if [[ ${1:-cp08} == cp09 || ${1:-cp08} == cp10 ]]; then
    # Never put scripted input inside the uploaded programs directory.
    "$tool-gcc" "${flags[@]}" -DCP09_TEST -c "$src/main.c" -o scripted.o
    "$tool-g++" "${flags[@]}" "${cpp[@]}" -DDISABLE_OPTIMIZED_SHA256 -Wno-unused-parameter \
        -pie -Wl,-z,relro,-z,now -s scripted.o sign.o source/src/crypto/sha256.cpp \
        source/src/univalue/lib/*.cpp -o scripted-init
fi
