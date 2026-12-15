# corepi

Experimental offline Bitcoin Core signing appliance targeting Raspberry Pi Zero v1.3 (ARMv6, 512 MB RAM, no wireless hardware). **Development only. Regtest/test wallets only. Do not use real funds.** No firmware or hardware-validated signer exists. See TASKS.md for evidence and blockers.

## Goal
Run unmodified upstream Bitcoin Core (`bitcoind`) in a minimal RAM-resident Linux environment. Use its native wallet encryption, key derivation, transaction handling and libsecp256k1 signing. A thin local RPC frontend handles user interaction, not cryptography. No BIP39 implementation, embit, libwally, libngu or Bouncy Castle in the signing stack.

## Proposed workflow
1. Create and encrypt a descriptor wallet on an independent offline Bitcoin Core installation; back it up with native wallet tools.
2. Boot the Pi using a verified OS card. Once all dependencies are in RAM and the card is unmounted, remove it.
3. Insert a dedicated wallet card; import an encrypted wallet backup into RAM, then unmount and remove the card.
4. Insert a separate transaction card with a PSBT from an online watch-only coordinator. Review all inputs, outputs, ownership/change, fees and sighash policy before unlocking/signing. Export only intended signed transaction data. Lock and unload the wallet, then shut down.

## Development

Project management is entirely in this repository. No GitHub Projects or Issues are required.
- [Roadmap](ROADMAP.md) and [task tracker](TASKS.md)
- [Agent instructions](AGENTS.md)
- [Hardware test record](docs/hardware-test.md)
- [Security policy](SECURITY.md)

References: [Bitcoin Core offline signing](https://github.com/bitcoin/bitcoin/blob/master/doc/offline-signing-tutorial.md), [memory options](https://github.com/bitcoin/bitcoin/blob/master/doc/reduce-memory.md), [Raspberry Pi RAM-resident boot reference](https://github.com/SeedSigner/seedsigner-os), [Alpine diskless mode](https://wiki.alpinelinux.org/wiki/Diskless_Mode). Pin verified versions and confirm compatibility before building.
