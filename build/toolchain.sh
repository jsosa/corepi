# Source from the Linux builders or packager. Inputs are pinned in config/.
builder=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
setting() { python3 "$builder/setting.py" "$1"; }
version=$(setting bitcoin.version)
tc="armv6-eabihf--glibc--stable-$(setting toolchain.version)"
sdk_hash=$(setting toolchain.sha256)
sdk_url="https://toolchains.bootlin.com/downloads/releases/toolchains/armv6-eabihf/tarballs/$tc.tar.xz"
core_url="https://bitcoincore.org/bin/bitcoin-core-$version"
source_hash=$(setting bitcoin.source_sha256)
fetch() {
    curl -fsSL --retry 3 --proto '=https' --proto-redir '=https' "$1" -o "${1##*/}"
    echo "$2  ${1##*/}" | sha256sum -c -
}
install_sdk() {
    fetch "$sdk_url" "$sdk_hash"
    tar xf "$tc.tar.xz" -C sdk --strip-components=1
    sdk/relocate-sdk.sh
}
