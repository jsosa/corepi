# Install a disposable regtest build

Only use a Pi Zero v1.3 with the supported Waveshare display. Keep real wallets away. This alpha accepts one exact test pair.

1. Build [your local image and fixture](building.md). Keep the fixture directory on the host. Verify the image and [release checksums](releases.md) as applicable.
2. Power off. Identify the disposable **Card A** by size and device. Flash the entire image/corepi-cp10.img or decompress the locally staged .img.gz and flash its .img with an image writer. Writing an image erases the selected card. Never select Card B.
3. For an existing CP-10 boot card with the same verified firmware, the matching files in image/waveshare13 are config.txt, cmdline.txt and corepi.gz. If updating by hand, copy the three together. An old config.txt still loads probe.gz. A complete fresh image avoids stale files.
4. Keep **Card B** as one FAT32 volume. Copy only wallet.dat and input.psbt from the matching fixture/Card-B folder to the root. Store any previous signed.psbt separately first. No Card B flashing is needed.
5. Eject both cards and follow [the run procedure](usage.md). Keep the two boot and data cards physically distinguishable.
