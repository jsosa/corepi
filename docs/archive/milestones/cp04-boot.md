# CP-04 physical boot test

Use an original Raspberry Pi Zero v1.3, a spare microSD, a mini-HDMI display and power. This test has no shell, wallet or network setup. Keep any wallet media separate.

1. Verify the image digest with `shasum -a 256 corepi-cp04.img` against the build record. Select **Use custom** in Raspberry Pi Imager. Select the raw image and double-check the spare card by capacity. Writing erases that card. Skip OS customization, let Imager verify the write and eject the card. Do not accept any prompt to format it afterward.
2. With power disconnected, insert the spare card. Connect the display first. Leave the USB data port empty. Power on from the power port. The report is also sent to the Pi UART at 115200 8N1.
3. Photograph the report from the Linux version through `CP04 PASS` or `CP04 FAIL`. If the screen stays blank, record the display connection and activity LED pattern. Give startup several minutes. No keyboard is needed. Once the final line appears the probe stays idle and you can disconnect power.
4. Provide only the CP04 lines, board revision, date, image digest and display used. Omit identifying details and unrelated console output. Copy the [hardware template](hardware-test.md) under tests/hardware for the reviewed physical result. Mark every unrelated row as not run.

## Interpretation

The kernel runs a small PID 1 from the initramfs. It mounts proc, devtmpfs and a fresh 128 MiB tmpfs for the datadir. It never mounts a card filesystem. It checks SwapTotal and the interface list before starting Core and again after RPC readiness. Only loopback is brought up. Core 32.1 uses regtest, disabled wallets, disabled P2P, local cookie authentication and an explicit IPv4 loopback RPC bind. No raw RPC output is printed.

A zero exit from bitcoin-cli getblockchaininfo marks readiness. Boot time starts at the kernel clock and excludes firmware. Startup time starts immediately before the daemon fork and includes CLI polling. VmRSS and VmHWM measure the daemon at readiness and its peak up to that sample in KiB. They exclude the CLI and later shutdown. MemAvailable is sampled before launch and at readiness. PASS also requires clean daemon exit. This screen does not validate wallet restore, signing, SD removal, or memory under signing load.

## Building a fresh test image

Start with a successful [Pi Zero boot probe workflow](../../../.github/workflows/pi-boot.yml) on the same reviewed checkout. Use the workflow's **Cross-build and assemble** log to obtain the uncompressed newc SHA-256. The three executable files expire after seven days. Run the workflow again if necessary. Only the local packaging step adds the SDK libraries and hardware boot files to the disk image.

On macOS or Linux use Bash, Python 3, tar with xz, gzip, curl, shasum, mtools, a FAT checker and an authenticated GitHub CLI. From the checkout, set RUN_ID and ARCHIVE_SHA256 to the values from the selected run:

```sh
packager="$PWD/scripts/cp04/prepare.sh"
work=$(mktemp -d)
(cd "$work" && bash "$packager" "$RUN_ID" "$ARCHIVE_SHA256")
echo "$work/corepi-cp04.img"
```

The packager downloads only to the working directory. It verifies the SDK and boot files, compares the uncompressed archive to CI, creates a new 128 MiB image with a single FAT32 LBA partition starting at sector 2048 and verifies all boot files by reading them back. An existing output file causes an error. Volume IDs and timestamps can change across builds. Record the exact image hash printed by the packager.

The time floor sets the volatile system clock to 2026-01-01 UTC if the board starts earlier. It exists only to let a fresh regtest instance start without network time. Use the actual test date in hardware records.

## Waveshare 1.3 inch LCD HAT option

For the [240×240 ST7789 HAT, SKU 14972](https://www.waveshare.com/wiki/1.3inch_LCD_HAT) on a Pi Zero v1.3 with a fitted 40-pin header, append `--waveshare13` to the prepare.sh command. Use only this pinout and no other GPIO accessories. Power off before fitting or removing the HAT. This enables a small status display for the CP-04 test only. No buttons or wallet controls are active.

The optional image contains the same three files written to the local `waveshare13/` directory. To update a previous CP-04 card, power off, put the card into your computer and replace **config.txt**, **cmdline.txt** and **probe.gz** in the root of COREPI. Copy the files individually. Do not decompress probe.gz. Eject the card, insert it into the Pi and power on. No HDMI connection is needed. Firmware requests backlight on GPIO24. The Linux probe initializes the HAT after mounting its RAM filesystems. The HAT does not show firmware or kernel messages.

Expect COREPI CP04, STARTING, then PASS CORE STOPPED or FAILED. The panel is write-only. A successful GPIO request does not prove that the panel received pixels. Photograph the full screen. BEFORE and READY are MemAvailable before launch and at RPC readiness. RSS and PEAK refer to the daemon alone. BOOT includes display initialization. CORE measures fork to the first successful RPC. If the display stays blank, record whether the backlight glows and check the separate HDMI or serial output.

The opt-in parameter `corepi.lcd=waveshare13` selects software SPI through the Linux GPIO v2 interface using BCM 11 (clock), 10 (MOSI), 8 (CS), 25 (D/C), 27 (reset), and 24 (backlight). Hardware SPI stays off to avoid claiming these lines twice. The default package does not request HAT pins.
