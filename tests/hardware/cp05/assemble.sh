#!/usr/bin/env bash
set -euo pipefail
here=$(dirname "$(realpath "$0")")
mkdir programs
cp bitcoind bitcoin-cli programs/
compiler=sdk/bin/arm-buildroot-linux-gnueabihf
flags=(-march=armv6 -marm -mfpu=vfp -mfloat-abi=hard -Os -Wall -Wextra -Werror -fstack-protector-strong -fPIE)
"$compiler-gcc" "${flags[@]}" -c "$here/platform.c" -o platform.o
"$compiler-g++" "${flags[@]}" -std=c++20 -isystem bitcoin-32.1/src/univalue/include \
    -c "$here/benchmark.cpp" -o benchmark.o
"$compiler-g++" "${flags[@]}" -pie -Wl,-z,relro,-z,now -s platform.o benchmark.o \
    bitcoin-32.1/build/src/univalue/libunivalue.a -o programs/init
"$compiler-readelf" -Ad programs/init | grep -E 'NEEDED|Tag_CPU_arch:|Tag_ABI_VFP_args:'
sha256sum programs/*
python3 "$here/../cp04/pack.py"
