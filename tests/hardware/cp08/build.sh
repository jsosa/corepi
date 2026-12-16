#!/usr/bin/env bash
set -euo pipefail
here=$(dirname "$(realpath "$0")")
archives=(bitcoin-32.1.tar.gz)
if [[ ${2:-} != --physical-only ]]; then
    archives+=(bitcoin-32.1-x86_64-linux-gnu.tar.gz)
fi
for name in "${archives[@]}"; do
    curl -fsSLO --retry 3 --proto '=https' "https://bitcoincore.org/bin/bitcoin-core-32.1/$name"
done
sha256sum -c <<'SUMS'
a5f2f61e32cf7f790641c9ec306a3c88ca7b5a556946956b1f35ffd7e27813f9  bitcoin-32.1.tar.gz
SUMS
mkdir source
tar xf bitcoin-32.1.tar.gz -C source --strip-components=1
if [[ ${2:-} != --physical-only ]]; then
    sha256sum -c <<'SUMS'
61545c17c3120fb7412f896d248b11993af04ec8817aad3649c55b2afb044963  bitcoin-32.1-x86_64-linux-gnu.tar.gz
SUMS
    mkdir host
    tar xf bitcoin-32.1-x86_64-linux-gnu.tar.gz -C host --strip-components=1 bitcoin-32.1/bin/bitcoind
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
"$tool-gcc" "${flags[@]}" -c "$here/init.c" -o init.o
"$tool-gcc" "${flags[@]}" -fsyntax-only "$here/../cp07/init.c"
"$tool-g++" "${flags[@]}" "${cpp[@]}" -fsyntax-only "$here/../cp05/benchmark.cpp"
"$tool-g++" "${flags[@]}" "${cpp[@]}" -c "$here/sign.cpp" -o sign.o
"$tool-g++" "${flags[@]}" "${cpp[@]}" -DDISABLE_OPTIMIZED_SHA256 -Wno-unused-parameter \
    -pie -Wl,-z,relro,-z,now -s init.o sign.o source/src/crypto/sha256.cpp \
    source/src/univalue/lib/*.cpp -o programs/init
"$tool-readelf" -Ad programs/init | grep -E 'NEEDED|Tag_CPU_arch:|Tag_ABI_VFP_args:'
if [[ ${2:-} == --physical-only ]]; then exit 0; fi
python3 "$fixture" --bitcoind host/bin/bitcoind
if [[ ${1:-cp08} == cp09 || ${1:-cp08} == cp10 ]]; then
    # Never put scripted input inside the uploaded programs directory.
    "$tool-gcc" "${flags[@]}" -DCP09_TEST -c "$here/init.c" -o scripted.o
    "$tool-g++" "${flags[@]}" "${cpp[@]}" -DDISABLE_OPTIMIZED_SHA256 -Wno-unused-parameter \
        -pie -Wl,-z,relro,-z,now -s scripted.o sign.o source/src/crypto/sha256.cpp \
        source/src/univalue/lib/*.cpp -o scripted-init
fi
