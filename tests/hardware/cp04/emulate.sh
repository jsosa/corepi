#!/usr/bin/env bash
set -euo pipefail
here=$(dirname "$(realpath "$0")")
cd boot
for f in kernel.img bcm2708-rpi-zero.dtb; do
    curl -fsSLO --retry 3 --proto '=https' "https://raw.githubusercontent.com/raspberrypi/firmware/12eeaa12865869b07db760f4bbb7507ec6f1976c/boot/$f"
    grep "  $f$" "$here/firmware.sha256" | sha256sum -c -
done
# QEMU raspi0 lacks the physical power-management block.
cp bcm2708-rpi-zero.dtb emulated.dtb
fdtput -t s emulated.dtb /soc/watchdog@7e100000 status disabled
qemu-system-arm -M raspi0 -display none -serial stdio -monitor none \
  -kernel kernel.img -dtb emulated.dtb -initrd probe.gz \
  -append 'console=ttyAMA0,115200 rdinit=/init panic=0 corepi.lcd=waveshare13' >console.txt 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
for i in {1..240}; do
    if grep -q 'CP04 PASS' console.txt; then
        grep -E 'CP04|MemTotal=|SwapTotal=|RPC ready|VmRSS=|Test clock' console.txt | uniq
        exit 0
    fi
    if ! kill -0 "$pid" || grep -Eq 'CP04 FAIL|Kernel panic|Internal error:' console.txt; then break; fi
    sleep 1
done
tail -110 console.txt
exit 1
