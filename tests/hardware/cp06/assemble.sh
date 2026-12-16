#!/usr/bin/env bash
set -euo pipefail
here=$(dirname "$(realpath "$0")")
task=${1:-cp06}
[[ $task == cp06 || $task == cp07 || $task == cp08 || $task == cp09 || $task == cp10 ]] || exit 1
mkdir programs
if [[ -f previous/bitcoind && -f previous/bitcoin-cli ]]; then
    archive=armv6-eabihf--glibc--stable-2026.08-1.tar.xz
    curl -fsSLO --retry 3 --proto '=https' \
        "https://toolchains.bootlin.com/downloads/releases/toolchains/armv6-eabihf/tarballs/$archive"
    echo "b766622e0338afac3cc1ce000f717231b2ea9902544e27ee973be79b79caa814  $archive" | sha256sum -c -
    mkdir sdk
    tar xf "$archive" -C sdk --strip-components=1
    sdk/relocate-sdk.sh
    cp previous/{bitcoind,bitcoin-cli} programs/
else
    bash "$here/../../../scripts/build-armv6.sh"
    cp bitcoind bitcoin-cli programs/
fi
sha256sum -c <<'SUMS'
267f111f8c8f80a5ea35070980dcd4d38675cdafb245716b35d98700a161858e  programs/bitcoind
64558749568b172bf37a0c6a66ee2254d34c58689e1cf6a26e83a5c19e5b0eed  programs/bitcoin-cli
SUMS
chmod +x programs/bitcoin*
bash "$here/modules.sh"
cc=sdk/bin/arm-buildroot-linux-gnueabihf-gcc
flags=(-Wall -Wextra -Werror -Os -s -march=armv6 -marm -mfpu=vfp -mfloat-abi=hard -fstack-protector-strong -fPIE -pie -Wl,-z,relro,-z,now)
"$cc" "${flags[@]}" "$here/../cp04/init.c" -o cp04-init
if [[ $task == cp08 || $task == cp09 || $task == cp10 ]]; then
    bash "$here/../cp08/build.sh" "$task"
else
    "$cc" "${flags[@]}" "$here/../$task/init.c" -o programs/init
fi
sha256sum programs/*
if [[ $task == cp07 ]]; then
    python3 "$here/../cp07/fixture.py"
fi
python3 "$here/../cp04/pack.py" "--$task"
