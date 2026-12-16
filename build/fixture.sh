#!/usr/bin/env bash
# Fresh local regtest data only. Never receives an existing wallet.
set -euo pipefail
umask 077
source "$(dirname "$0")/toolchain.sh"
[[ $(uname -sm) == "Linux x86_64" ]] || { echo "Use the Linux x86_64 host builder" >&2; exit 1; }
archive="bitcoin-$version-x86_64-linux-gnu.tar.gz"
digest=$(setting bitcoin.linux_host_sha256)
fetch "$core_url/$archive" "$digest"
tar xf "$archive" "bitcoin-$version/bin/bitcoind"
python3 "$builder/../tests/hardware/cp10/prepare.py" --bitcoind "$PWD/bitcoin-$version/bin/bitcoind"
