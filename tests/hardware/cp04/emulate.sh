#!/usr/bin/env bash
set -euo pipefail
here=$(dirname "$(realpath "$0")")
test_id=${1:-CP04}
[[ $test_id == CP04 || $test_id == CP05 || $test_id == CP06 || $test_id == CP07 || $test_id == CP08 || $test_id == CP09 || $test_id == CP09_SCRIPT || $test_id == CP10 || $test_id == CP10_SCRIPT ]] || exit 1
cd boot
for f in kernel.img bcm2708-rpi-zero.dtb; do
    curl -fsSLO --retry 3 --proto '=https' "https://raw.githubusercontent.com/raspberrypi/firmware/12eeaa12865869b07db760f4bbb7507ec6f1976c/boot/$f"
    grep "  $f$" "$here/firmware.sha256" | sha256sum -c -
done
# QEMU raspi0 lacks the physical power-management block.
cp bcm2708-rpi-zero.dtb emulated.dtb
fdtput -t s emulated.dtb /soc/watchdog@7e100000 status disabled
if [[ $test_id == CP09 || $test_id == CP09_SCRIPT || $test_id == CP10 || $test_id == CP10_SCRIPT ]]; then
    exec python3 "$here/../cp08/emulate.py" "$test_id"
fi
if [[ $test_id == CP08 ]]; then
    exec python3 "$here/../cp08/emulate.py"
fi
if [[ $test_id == CP07 || $test_id == CP08 ]]; then
    exec python3 "$here/../cp07/emulate.py"
fi
if [[ $test_id == CP06 ]]; then
    exec python3 "$here/../cp06/emulate.py"
fi
qemu-system-arm -M raspi0 -display none -serial stdio -monitor none \
  -kernel kernel.img -dtb emulated.dtb -initrd probe.gz \
  -append 'console=ttyAMA0,115200 rdinit=/init panic=0 corepi.lcd=waveshare13' >console.txt 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
for i in {1..600}; do
    if grep -q "$test_id PASS" console.txt; then
        grep -E 'Pi LCD|CP04|CP05|MemTotal=|SwapTotal=|RPC ready|VmRSS=|Test clock' console.txt | uniq
        if [[ $test_id == CP05 ]]; then
            for n in 1 10 50; do
                grep -q "^CP05 inputs=$n .* verified" console.txt
            done
        fi
        exit 0
    fi
    if ! kill -0 "$pid" || grep -Eq "$test_id FAIL|Kernel panic|Internal error:" console.txt; then break; fi
    sleep 1
done
grep -E '^(Pi LCD|CP04|CP05)' console.txt || true
exit 1
