# Security Policy

## Reporting a Vulnerability

Do not open a public GitHub issue for security vulnerabilities in the Luau sandbox, network replication, cryptographic federation, or host container isolation.
Report suspected vulnerabilities privately via GitHub Security Advisories on this repository or by contacting the maintainer directly.

Include as much of the following as possible in your report:

- Affected component (`sim-core`, `GenesisLuau`, `genesis-mcp`, `control-plane`, or Stage A deployment)
- Minimal reproduction steps, fuzzing corpus input, or proof-of-concept script
- Expected security invariant versus observed behavior

## Hardened Security Boundaries

Project Genesis treats player-authored Luau scripts, `.vxdelta` blobs, YAML recipes, and federated Jump Gate hosts as untrusted inputs:

- **Luau VM Cage**: Memory arena caps (`64 MB` planet / `1 MB` avatar), `Cycles64()` tick deadlines, 64-bit generational `FGenesisEntityHandle` indirection, deferred command queues, and bounded CBOR hot-reload (`depth <= 16`, `keys <= 4,096`, `<= 256 KB`).
- **Continuous Fuzzing**: Automated `libFuzzer` targets in `sim-core/fuzz/` cover CBOR deserialization, YAML ENU recipes, `.vxdelta` decoding, and C++ Luau closures.
- **Zero-Trust Federation (Phase 7)**: Cross-cluster Jump Gate transfers use mutual TLS 1.3 and Ed25519 challenge-response (`nonce + 30s TTL`), verify identity, appearance, inventory, and power grants against signed Galactic Vault records, and never accept possession claims from another server without a Vault signature. Each destination applies its own capability flags to decide what works locally.
