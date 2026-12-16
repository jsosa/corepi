#!/usr/bin/env bash
# In an empty Linux directory, compile only the physical CP-10 frontend.
set -euo pipefail
here=$(dirname "$(realpath "$0")")
export LC_ALL=C
archive=armv6-eabihf--glibc--stable-2026.08-1.tar.xz
mkdir programs sdk
curl -fsSLO --retry 3 --proto '=https' \
    "https://toolchains.bootlin.com/downloads/releases/toolchains/armv6-eabihf/tarballs/$archive"
echo "b766622e0338afac3cc1ce000f717231b2ea9902544e27ee973be79b79caa814  $archive" | sha256sum -c -
tar xf "$archive" -C sdk --strip-components=1
sdk/relocate-sdk.sh
bash "$here/../../tests/hardware/cp08/build.sh" cp10 --physical-only
grep '  programs/init$' "$here/runtime.sha256" | sha256sum -c -
