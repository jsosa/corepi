#!/usr/bin/env bash
set -euo pipefail
here=$(dirname "$(realpath "$0")")
mkdir programs
cp bitcoind bitcoin-cli programs/
sdk/bin/arm-buildroot-linux-gnueabihf-gcc -Wall -Wextra -Werror -Os -s \
  -march=armv6 -marm -mfpu=vfp -mfloat-abi=hard "$here/init.c" -o programs/init
python3 "$here/pack.py"
