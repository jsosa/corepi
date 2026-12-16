# Alpha release runbook

**No public release is enabled.** This version accepts only one generated regtest wallet and transaction. Distributing its image alone leaves users without a matching Card B. Keep the local image and fixture private. Share the reviewed source and build instructions for independent experiments. Never upload a wallet, PSBT, comparison sheet, policy file or signing key.

## Prepare a version

1. Create a branch for the change. Update [VERSION](../VERSION) with the next alpha version, without the leading v. This pipeline accepts only X.Y.Z-alpha.N with N starting at 1. Update [the changelog](../CHANGELOG.md) and check the release scope against the [roadmap](../ROADMAP.md).
2. For dependency changes update [versions.toml](../config/versions.toml) only after authenticating upstream inputs. Review [hardware.toml](../config/hardware.toml), [firmware](../os/firmware.sha256), [NLS modules](../os/modules.sha256), [runtime](../config/runtime.sha256) and [alpha boot](../config/boot.sha256) pins. The runtime file retains the original probe boot configuration for legacy builds. The alpha substitutes boot.sha256 for its config.txt. Check changes to Core's version guards and supported platform in source.
3. Build on clean runners. When code changes a binary, first compare independent outputs, investigate differences and have a human review any new pin. Do the same for the common initramfs digest. Do not simply copy a failed job's hashes.
4. Run [make candidate](building.md) on a clean commit. Review code, provenance, checksums, emulator coverage, applicable hardware tests and unresolved security items. Obtain maintainer approval before merging or tagging.

## Manual tag validation

The [build workflow](../.github/workflows/build.yml) compiles two sets of physical programs. The [comparison workflow](../.github/workflows/reproducibility.yml) runs the Pi policy tests in parallel, then packages both sets using one temporary fixture. It checks the two images and uploads the unsigned manifest and checksum evidence. The build jobs retain only the physical binaries for seven days. CI never uploads the complete fixture-bound image or Card B.

After approval, the maintainer can create and push a matching reviewed tag such as v0.1.0-alpha.1. Run **Validate tagged alpha for offline signing** manually on that tag after the workflow is on the default branch. [release.yml](../.github/workflows/release.yml) requires the VERSION tag and ancestry on main. Workflows have read-only repository permissions. This is a rehearsal of the build steps. It does not sign, publish, or approve release.

## Stage and verify locally

On an authenticated checkout of the approved tag, run the following from the root. Confirm tag authenticity and the reviewed commit independently. The local target checks the tag points at HEAD and tracked files are clean. It does not authenticate the tag signer.

```sh
set -eu
make release OUT="$PWD/build-output/tagged"
cd build-output/tagged/release
shasum -a 256 -c SHA256SUMS
```

The output contains corepi-v0.1.0-alpha.1-pizero-regtest.img.gz, source.tar.gz, build-manifest.json and SHA256SUMS. Verify the manifest commit, version, target and dependencies against the approved checkout. A newly generated fixture changes the image hash. CI checksums apply only to that CI run. Compare full images only with identical provisioning inputs and tools.

After independent verification, the maintainer may sign the exact local checksum file on a separate offline signing machine. Never put the key in Actions or the source tree.

```sh
gpg --armor --detach-sign --local-user "$SIGNING_FINGERPRINT" --output SHA256SUMS.asc SHA256SUMS
```

On the verification host, use a dedicated keyring containing only the independently authenticated release public key. Verify the signature before reading the signed checksums.

```sh
set -eu
gpgv --keyring "$TRUSTED_RELEASE_KEYRING" SHA256SUMS.asc SHA256SUMS
shasum -a 256 -c SHA256SUMS
```

Stop on any mismatch. Keep publication separate and manual. The [security policy](../SECURITY.md) and independent human review gate still apply. This alpha provides no general-wallet support or production assurance.
