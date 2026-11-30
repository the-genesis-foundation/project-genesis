# Contributing to Project Genesis

Thank you for helping build Project Genesis.
This repository follows the licensing, sign-off, and verification boundaries defined in the README, which is the canonical specification.

## Developer Certificate of Origin (DCO 1.1)

Every commit must include a `Signed-off-by:` line certifying that you have the legal right to submit the contribution under our open-source licenses.

```bash
git commit -s -m "feat(sim-core): add cube-sphere face transform test"
```

## Licensing & Unreal Engine EULA Guardrails

- **Rust (`platform/`), schemas (`schemas/`), and deployment configs (`deploy/`)**: Dual-licensed under `MIT OR Apache-2.0`.
- **Simulation core (`sim-core/`) and Unreal Engine 5.8 C++ adapters (`engine-game/`)**: Licensed under `MIT`.
- **Starter templates (`planet-template/`)**: Licensed under `CC0-1.0`.
- **Forbidden code & assets**: Never commit `GPLv3` code (incompatible with the Unreal Engine End User License Agreement), proprietary Fab/Marketplace assets, or large binary `.uasset` files into this code monorepo.
- **Dedicated server containers**: Official cooked Linux dedicated-server images stay private until written Epic EULA clearance; self-hosters package local containers via `scripts/pack-local-server-oci.sh`.

## Pull Request Checklist

1. Keep `schemas/` as the single source of truth and regenerate C++, Rust, and `genesis.d.luau` bindings via `cargo xtask codegen` when schemas change.
2. Never introduce Unreal Engine headers (`Engine.h`, `UObject`) inside `sim-core/`.
3. Include deterministic unit tests or golden SHA-256 fixture checks for all MCP spatial solver changes.
4. Keep commits focused, formatted with conventional commits (`<type>(<scope>): <subject>`), and signed with `git commit -s`.
