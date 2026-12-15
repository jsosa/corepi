# Hardware test record (copy for each build)

Use spare microSD cards, not your existing Raspberry Pi boot card. Do not use your real seed or wallet. Confirm all fixtures are regtest.

- Tester / date:
- Commit / build artifact SHA256:
- Board model / revision / hardware RAM / LCD:
- OS/kernel / Core version / toolchain:
- Boot time / binary sizes:
- MemTotal / MemAvailable at boot and at each step / bitcoind RSS and peak RSS / swap status:
- Network interfaces / listening sockets (RPC must be loopback only):

| Test | Pass / fail / not run | Evidence or error |
|---|---|---|
| Boot; RPC getblockchaininfo reports regtest | | |
| Restore disposable encrypted wallet into RAM | | |
| Locked wallet rejects signing; wrong passphrase rejected | | |
| Unlock and sign 1, 10 and 50 input PSBTs; verify on separate regtest node | | |
| Record peak memory and elapsed time for each | | |
| Unmount boot card; remove only once runtime confirms safe | | |
| RPC continues after removal | | |
| Insert shared B, import wallet.dat and input.psbt read-only, unmount and remove | | |
| Revalidate B, create a new output without overwriting inputs, sync, unmount and verify on reinsertion | | |
| Repeat card swaps; confirm no unexpected writes or crashes | | |
| Lock/unload; reboot confirms no working wallet persisted | | |
| Cancel, malformed PSBT and insufficient memory handling | | |

Record sanitized output only; never upload actual wallet files or passphrases. Save a sanitized report under tests/hardware/ and link the relevant task in TASKS.md. Distinguish observed results from assumptions.
