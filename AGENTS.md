# Project Genesis

## What this repo is

Public home of Project Genesis: an open-source multiplayer 3D universe where every planet is a real spherical world and its own game, built by talking to AI coding agents.
Right now this repo holds the specification plus the first code skeleton: `schemas/` with the `cargo xtask codegen` spine, `sim-core/` with native tests, and the fast-lane CI workflow. No engine, no playable build yet.

## Where truth lives

- `README.md` is the canonical plain-English specification, including all amendments. Keep it in sync with every decision. The old frozen blueprint PDF was removed from the working tree at the Technical Director's direction; it stays recoverable in git history.
- This `AGENTS.md` is the shared progress memory for every agent and human collaborator. Update it whenever state changes.

## The vision in one paragraph

Ready Player One style: one galactic character per player, with identity, appearance, weapons, powers, and possessions in a signed Galactic Vault that every planet checks.
At the same time, every planet is its own game (battle royale, racing sim, kart racer, anything), built by chatting with AI agents and bounded only by the script sandbox and per-planet resource budgets.
Security root: planet servers never mint possessions, only the Vault signs grants, and each planet's capability flags in `genesis.toml` decide what actually works locally.

## Build-out status (phases per README section 10)

| Phase | Milestone | Status |
| :--- | :--- | :--- |
| 0 | Technical Proof | Not started |
| 1 | Reproducible Foundation | In progress: `schemas/`, `cargo xtask codegen` spine, fast-lane CI skeleton (exit gate not passed) |
| 2 | Editable Voxel Planet | Not started |
| 3 | v0.1 AI Toolchain Release | Not started |
| 4 | Orbit, Ships & Interiors | Not started |
| 5 | Multi-Style Visual Polish | Not started |
| 6 | v0.5 Self-Hosting | Not started |
| 7 | v1.0 Federation + Galactic Vault | Design amended 2026-11-30, see README section 9 |

Current work stage: documentation and spec alignment. No code phases have started.
Gate rule: never advance a phase just because code compiles (README section 10).

## Local dev environment (Windows host)

- **UE 5.8 local setup complete (2026-12-01):** the WSL2 clone at `~/UnrealEngine5.8` is on 5.8.4 with `Setup.sh` finished (125 GB total: source + Linux third-party deps). Git auth note: the Windows Git Credential Manager serves a stale token inside WSL; the working path is the `gh` token via the `~/.ue-askpass.sh` askpass script (token passed by stdin, never stored on disk). **Standing blocker: C: has ~17 GB free (99% full) - no engine builds are possible until the user frees disk or a remote build host is rented.** The WSL `~/pd-validation-20260930` (5.2 GB) is held pending the Technical Director's say-so; `~/swift-cache` and other regenerable caches were cleared.
- The Linux server target for Phase 0 runs in **WSL2 Ubuntu on the dev machine** (32 GB RAM, i7-240H). The Phase 0 exit gate is functional, not a performance claim, so WSL2 evidence is valid for it.
- **Caveat (standing):** UE 5.8 source + build needs roughly 50-70 GB and WSL2's ext4 vhdx grows aggressively and never shrinks by itself. Before the first engine build, either move the WSL distro to roomier storage (`wsl --export` / `--import`) or verify 80+ GB free on the host drive, and compact the vhdx afterwards (`Optimize-VHD` or `diskpart compact`) if it balloons.
- Bare metal (rented 6c/12t box) is deferred until Phase 6 / BM-03, where the spec itself pins benchmarks to cgroup-pinned bare metal.

## Collaboration protocol (Zed collab and any joining agent)

1. Read this file and README section 1 before any work.
2. Check the Progress Log below for the latest state and any claimed task.
3. Claim a task by appending a log entry before starting, and update the entry when done.
4. `README.md` is the only specification. Propose spec changes as README amendments plus a log entry, and never resurrect removed artifacts without the Technical Director's say-so.
5. Commits use DCO sign-off (`git commit -s`) and conventional subjects (`docs(...)`, `feat(...)`, `fix(...)`).

## Verification gates

Before merge, every change needs a separate reviewer who did not write it, this project's own tests, and passing GitHub checks.
The owner approves every merge.
The gates below come on top of this rule and never replace it.

- While coding, follow the tdd-workflow skill.
- Completion gate: run the verification-loop skill (build, type check, lint, tests with coverage, security grep, diff review) and report its PASS/FAIL verdict before declaring work done.
- For light, contained, review-only checks, deep-change-review is sufficient.
- Escalators (auth, secrets, payments, SQL or migrations, deploy or infra, anything about to be pushed or pull-requested to a shared target) always take the heaviest gate available.
- If unsure which tier applies, take the heavier gate.

Note: work touching the Galactic Vault, item or currency economies, cross-server trust, or anything about to be pushed to a shared target always takes the heaviest gate available.

## Progress log (append-only, newest first)

- 2026-12-15: DONE replaced the no-mistakes text under Verification gates with the owner's rule: a separate reviewer, this project's own tests and passing GitHub checks before merge, and the owner approves every merge. No phase moved.
- 2026-12-01: Art amendment written into README (one sentence in section 3, art tools in section 8, the generator register in the section 11 World Content Pipeline row, and section 12's second sentence, two table cells and new "How Art Is Made" part, plus the footer's specification line).
  Technical Director decision of 2026-12-01, answers quoted: "After Phase 0 frees the PC" (when a hands-on trial happens), "CC0-1.0 with a provenance record" (licence of an AI-made or code-made asset), "Open licences only (MIT, Apache, BSD, CC0)" (model licences the generator register allows), "Draft a README amendment next", "Yes, when the provider grants full ownership" (kit assets from a creator's own paid 3D API key), and "Approved as shown" on both review pages.
  No phase moved.
  No tool, model or asset was added, and no trial has run.
  Left unchanged because the amendment does not name them: Workstream 5 in `docs/ARCHITECTURE_AND_PLAN.md` (it does not mention the generator register), the section 3 repo diagram that labels `genesis-assets` CC-BY-4.0, and the section 12 Avatars row.
- 2026-12-01: DONE whole-tree code and architecture review of `main` at `d63bc29` by the Code Auditor agent on branch `docs/whole-tree-code-review`: `sim-core/`, `platform/` (codegen, recipe validator, coverage gate), `schemas/`, `planet-template/`, `.github/workflows/`, and README / `docs/ARCHITECTURE_AND_PLAN.md` / AGENTS.md read against each other and the code. Fixed test-first in five PRs: `sdf_smooth_blend` added its blend term (a groove along the seam, not a fillet) and sphere, plane and blend distances overflowed to inf for sanitized finite inputs, while the extreme-input test meant to pin that was never called (`fix/sdf-finite-contract`); codegen sorted schema tables alphabetically, so `Quat` came out w, x, y, z and enum discriminants and verb arguments followed names, and declaration order is now the contract (`fix/codegen-declaration-order`); the Luau emitter typed string and bool aliases and string returns as `number` (`fix/luau-emitter-types`); enum variants whose serde name differs from the C++/Luau wire name are now rejected, and a render-profile test that could never fail was repaired (`fix/enum-wire-names`); the drift check now sees generated files missing from git (`fix/codegen-drift-untracked`). Handed to Phase 0 instead of opened, because `feat/phase0-technical-proof` now changes `sim-core/CMakeLists.txt` and `sim-core/tests/fuzz_smoke.cpp`: the sanitizer that `-ffast-math` in an includer silently disabled, fixed by bit-pattern classification (`fix/sanitize-fast-math`), and the unused-test build guard plus edge-biased SDF fuzz (`handoff/sim-core-test-guards`). Waiting on the Technical Director: private vulnerability reporting is off although SECURITY.md names it; `main` has no branch protection or DCO check; before Phase 0 code lands, how sim-core is built under UBT and with which floating-point flags, the coordinate contract, the cube-sphere mapping of record, and how cross-OS determinism is checked; spec contradictions (appearance-only travel vs the Vault, no origin rebasing vs floating origin, zero caps vs the 180 m/s clamp, planet money vs Vault-only minting); and u64 ids reaching Luau as `number`. Exact amendment text for each went to the Technical Director in the review report, which is not kept in this repo; nothing was applied to README.
- 2026-12-01: World content amendment written into README (new section 12, content tools in section 8, a fifth workstream in section 11) and `docs/ARCHITECTURE_AND_PLAN.md` (Workstream 5). Technical Director decision of 2026-12-01, answers quoted: "Apply all of it", "Kit and procedural only until Phase 6", "Curated catalog first, open at Phase 7", "One seeded galaxy, operators claim slots"; section 12 states that planets may carry their own art files from Phase 6 and that wearable submissions open at Phase 7. No phase moved. Section 3 was left unchanged by decision: it names CC-BY-4.0 for art, while section 12 accepts `CC0-1.0` and `CC-BY-4.0`. Follow-up: no schema entries were added, because a schema for a tool that does not exist yet would generate stub bindings against the zero-stub rule; the section 12 schemas (starting with `schemas/prefab_manifest.json`) land with the tools themselves.
- 2026-11-30: Workstream 2 slice via TDD: composable SDF primitives (sphere, box, plane, union, intersect, subtract, smooth blend) in `sim-core`, written test-first (RED evidence: build fails without implementation, then GREEN). The extended fuzz smoke caught two real Layer 0 defects before they shipped: derived-arithmetic overflow turned sanitized-huge inputs into inf distances (fixed with a shared saturating `safe_length` in `src/vec_math.h`, semantics pinned by extreme-input regressions), and a `0 * inf` NaN path in the smooth blend. `fast-lane` gained a `cargo-llvm-cov` coverage report job; threshold will be set after the first real numbers. C++ suite: 4 tests in 0.67s. First CI incident also handled this day: the drift job initially failed on a missing `cargo xtask` alias (fixed in `platform/.cargo/config.toml`), all three jobs now green on ubuntu.
- 2026-11-30: Phase 1 groundwork laid: `schemas/host_api.toml` (6 types, 2 enums, 1 alias, 4 host verbs) and `schemas/recipe_format.json` v0 stub; `platform/` Rust workspace with `cargo xtask codegen` generating Rust structs (`genesis-types`), C++ headers (`sim-core/include/genesis_sim/generated/`), and `planet-template/types/genesis.d.luau`; codegen is deterministic and validates unknown type references, recursive types, and the recipe schema; `sim-core/` C++20 skeleton with cube-sphere mapping (scale-safe normalization, bit-identical shared edges) and NaN/Inf sanitizers plus 3 native tests incl. a deterministic fuzz smoke (0.2s total, budget 3s); `fast-lane.yml` CI (codegen drift, rust fmt/clippy/tests, ctest). 9 Rust tests + 3 C++ tests green, clippy `-D warnings` clean. Phase 1 marked in progress; exit gate (clean-machine repro) not passed. Known gap: MSVC/CMake found inside VS 2022 Build Tools on this machine, no standalone toolchain needed.
- 2026-11-30: Added the unrestricted-creation architecture amendment: new `docs/ARCHITECTURE_AND_PLAN.md` plus README section 11. Engine floor (Layer 0 stability clamps, always on) vs opt-in Layer 1 ruleset manifests (`sandbox_unrestricted` default, budgets ride on the loaded manifest, consistent with Golden Rule 4), atomic primitive table, pooled capability-based Luau runtime on top of the section 7 script cage, universal MCP/CLI agent compatibility with `.mcp.json` and `genesis-cli --json` quickstart, and four engine workstreams mapped onto the existing gated phases (no phase status changed). Section 1 now says any MCP or CLI compatible agent can build, not just Claude Code and Antigravity. A live root `.mcp.json` was deliberately NOT added yet: `./bin/genesis-mcp` does not exist until the Phase 3 toolchain, and a dead server entry would break agent sessions that trust it.
- 2026-11-30: Removed the frozen blueprint PDF from the working tree; the README is now the single canonical specification. The former v6.3 pending items (Vault in `schemas/host_api.toml`, capability flags in `genesis.toml`, staged Phase 7 rollout, Vault outage resilience) now stand as design work to fold into schemas and code when Phase 1 starts.
- 2026-11-30: GitHub org `the-genesis-foundation` created and repo transferred from `fpresta0607/project-genesis`. Canonical URL is now `github.com/the-genesis-foundation/project-genesis`; local remote updated. README section 3 states the org as current, not planned. The originally planned name `genesis-universe` was unavailable (taken 2022 by an unrelated genuniverse.io project).
- 2026-11-30: Corrected stale repo references: README now states the current repo (`github.com/fpresta0607/project-genesis`) with `genesis-universe` as the planned future org. SECURITY.md federation boundary updated to match the Galactic Vault amendment (Vault-signed grants, capability flags) instead of the old cosmetics-only rule.
- 2026-11-30: Galactic Vault amendment written into README (section 1 vision, Golden Rule 5, section 9 Vault design + Jump Gate diagram, Phase 7 exit gate). At this point the frozen v6.2 PDF still carried the old rules, which is what led to its retirement later the same day.
- 2026-11-30: Open decision logged for the Technical Director: central Vault operator vs audited federation with quorum signing. Plan of record: start central for v1.0, keep schemas replaceable.
- 2026-11-30: README rewritten in plain English for newcomer readability; the every-planet-is-its-own-game vision added to section 1.
- 2026-11-30: Pending spec work (formerly tagged v6.3): fold the Vault into `schemas/host_api.toml` (signed item and power records), add capability flags to `genesis.toml` spec, stage the Phase 7 rollout (identity -> appearance -> inventory -> powers -> currency), and add Vault outage resilience to the red-team suite.
