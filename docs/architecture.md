# Card A from source to screen

The physical alpha runs the same pinned CP-10 transaction as the hardware probe. Start with [main](../src/main.c) for the operator session or [package.sh](../build/package.sh) for the contents of Card A.

```text
Core source + Bootlin SDK  ->  bitcoind, bitcoin-cli      build/bitcoin-core.sh
src/main.c + signing.cpp  ->  init                       build/corepi.sh
three programs + runtime + local policy -> initramfs     os/initramfs.py
initramfs + boot config + pinned firmware -> FAT32 image build/image.py
two matching images + Git revision -> local files        build/candidate.py
```

## Boot

The 128 MiB image contains one FAT32 partition, starting at 1 MiB. Its nine files are the [six upstream files](../os/firmware.sha256), config.txt, cmdline.txt and corepi.gz. The [boot templates](../os/boot/) receive the Waveshare settings during assembly. Linux follows rdinit=/init and starts the C frontend as PID 1. The frontend and Bitcoin Core share the trusted kernel. No Python or shell is installed in the image.

The working archive in boot/probe.gz keeps the old internal name so its gzip header stays compatible. The physical alpha puts that same byte stream on FAT as corepi.gz. The [legacy image entry point](../scripts/cp04/image.py) without --alpha still uses probe.gz. Keep a matching config.txt with each name.

## Application

| Step | Read this source |
|---|---|
| Boot and start isolated Core | [boot.h](../src/security/boot.h), [isolation.h](../src/security/isolation.h) |
| Import, revalidate and export | [main.c](../src/main.c), [microsd.h](../src/hardware/microsd.h) |
| Restrict transaction and identify change | [policy.hpp](../src/security/policy.hpp) |
| Control display, buttons and hold | [hat.h](../src/hardware/hat.h), [controls.h](../src/hardware/controls.h), [gpio.h](../src/hardware/gpio.h) |
| Draw outputs, enter disposable code | [menu.h](../src/ui/menu.h), [review_pages.h](../src/ui/review_pages.h) |
| Authorize, sign, relock and unload | [wallet.hpp](../src/bitcoin/wallet.hpp), [signing.cpp](../src/bitcoin/signing.cpp), [rpc.hpp](../src/bitcoin/rpc.hpp) |

[compile.sh](../build/compile.sh) builds the physical CP09 + CP10 code paths. The extra CP09_TEST input driver is confined to the separate emulator build. Historical test includes and commands forward to the active sources. Keep the C and C++ boundary intact when comparing against the original binaries.

## Provisioning boundary

The [fixture generator](../tests/fixtures/regtest.py) creates a new disposable wallet, PSBT and comparison sheet. Card A includes the wallet digest, exact unsigned PSBT and expected public transaction details in policy.json. The wallet backup stays on Card B. Blocks and the comparison sheet stay on the host. Different fixtures produce different images. The [security policy](../SECURITY.md) describes the remaining risks.
