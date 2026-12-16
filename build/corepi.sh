#!/usr/bin/env bash
# Build only the physical regtest frontend. No scripted GPIO or wallet generation.
set -euo pipefail
export LC_ALL=C
source "$(dirname "$0")/toolchain.sh"
mkdir programs sdk
install_sdk
bash "$builder/compile.sh" cp10 --physical-only
grep '  programs/init$' "$builder/../config/runtime.sha256" | sha256sum -c -
