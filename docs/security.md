# Alpha security boundaries

Read the [repository security policy](../SECURITY.md) before building or testing. The [independent review handoff](https://github.com/jsosa/corepi/pull/11) covers the prototype. A qualified reviewer and report are still pending. Include the alpha packaging changes in the review scope. The alpha explicitly retains the public test code, one exact regtest pair, shared FAT transport and the existing trust model.

The [source map](architecture.md) traces the inputs on Card A. Trust in the provisioning host, boot firmware, compiler distribution, physical device and operator is still required. The independent reader inspects an image before flashing. It cannot establish what subsequently boots on a particular device.

[Release staging](releases.md) is local and unsigned. CI records hashes and build metadata. Keep private signing keys offline. A version number, a matching hash or a passing test alone cannot authorize a release.
