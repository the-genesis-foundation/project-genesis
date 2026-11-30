<div align="center">

# Project Genesis

### Self-Building 3D Space-to-Street Universe

**Fly from deep orbit to city streets, carve spherical voxel worlds, walk inside moving starships, and build districts with AI coding agents.**

[![Engine](https://img.shields.io/badge/Unreal_Engine-5.8_%28C%2B%2B20%29-0E1128?style=for-the-badge&logo=unrealengine)](https://www.unrealengine.com/)
[![Tooling](https://img.shields.io/badge/Rust-1.88%2B_MCP_%26_CLI-DEA584?style=for-the-badge&logo=rust)](https://www.rust-lang.org/)
[![Scripting](https://img.shields.io/badge/Scripting-Sandboxed_Luau-00A2FF?style=for-the-badge)](https://luau.org/)
[![License](https://img.shields.io/badge/License-MIT_%2F_Apache--2.0-2EA44F?style=for-the-badge)](#3-how-the-code--licensing-are-organized)
[![Track](https://img.shields.io/badge/Track-v0.1_Planet_%E2%86%92_v0.5_Host_%E2%86%92_v1.0_Federated-7C3AED?style=for-the-badge)](#10-the-8-phase-proof-driven-roadmap--benchmarks)

![Project Genesis Space-to-Street Universe](docs/images/hero-universe.jpg)

*Open-Source Master Engineering Blueprint v6.2 (29 November 2026) - distilled into a plain-English visual guide.*

[60-Second Overview](#1-what-is-project-genesis-in-60-seconds) · [Locked Rules](#2-the-7-golden-rules-no-surprises) · [Repos & Tracks](#3-how-the-code--licensing-are-organized) · [Planetary Rendering](#5-how-planets-look--stream-orbit-to-street) · [Ships & Physics](#6-space-flight-orbits--walkable-starships) · [AI World Builder](#8-ai-world-building-with-genesis-mcp) · [Self-Hosting](#9-self-hosting-stage-a--zero-trust-federation) · [Roadmap](#10-the-8-phase-proof-driven-roadmap--benchmarks)

</div>

---

## 1. What Is Project Genesis (In 60 Seconds)?

Project Genesis is an open-source, multiplayer 3D universe built on **Unreal Engine 5.8** (`C++20`), **Rust 1.88+**, and **Luau**.
Think of it like a tiny playable solar system where every planet is a real 3D sphere you can fly down to, reshape with voxel tools, and populate with cities.

Instead of forcing players to learn clunky in-game "Creative Mode" menus, creators build districts, roads, and game modes by talking to AI coding agents (**Claude Code** or **Google Antigravity**).
Those AI agents don't guess 3D coordinates.
They call deterministic **Rust Model Context Protocol (MCP)** spatial solvers backed by the exact same C++ terrain math the game server runs.

Instead of paying for proprietary middleware, Project Genesis removes paid dependencies completely.
There is no Perforce P4, no commercial RealtimeMeshComponent (RMC) Pro, and no paid voxel plugins.

### The Big Picture

```mermaid
flowchart TB
    subgraph Creators["Creators & Players"]
        AI["AI Coding Agents (Claude Code / Antigravity)"]
        Player["Game Clients (UE 5.8)"]
        Op["Self-Host Operator (Docker Compose)"]
    end

    subgraph Tooling["Deterministic Authoring & CLI (Rust 1.88+)"]
        CLI["genesis-cli (init / dev / validate / push)"]
        MCP["genesis-mcp (SAT OBB Packing & Slope A* Solvers)"]
        FFI["C FFI Bridge"]
    end

    subgraph Core["Shared Simulation Brain (Pure C++20 Static Lib)"]
        SimCore["GenesisSimCore (Cube-Sphere, FastNoise2, Surface Nets, Kepler Orbits, Luau VM Cage)"]
    end

    subgraph Runtime["Unreal Engine 5.8 Adapter & Server"]
        UE["Thin UE 5.8 Plugins (GenesisTerrain, GenesisFlight, GenesisRenderStyles, GenesisLuau)"]
        RMC["RMC Core (MIT) + Iris 30 Hz Networking"]
    end

    subgraph Infra["Stage A Self-Hosted Stack (24.5 GB Ceiling)"]
        Forgejo["Forgejo (1 Repo per Planet)"]
        PG["PostgreSQL 17 (Ledgers & Leases)"]
        R2["HTTPS / R2 (.vxdelta Snapshots)"]
        Redis["Redis (3D Sector Hash) + Caddy TLS"]
    end

    AI -->|"Prompts & Spatial Queries"| MCP
    Player <-->|"30 Hz Iris + Live Delta Ring"| UE
    Player -->|"Bulk .vxdelta Pull"| R2
    Op -->|"docker compose up"| Infra
    CLI --> MCP
    MCP --> FFI --> SimCore
    UE --> SimCore
    UE --> RMC
    UE <--> PG
    UE <--> Redis
    CLI -->|"git push"| Forgejo
```

**Why this matters:**
- **Zero drift between tools and game**: Because `genesis-mcp` calls `GenesisSimCore` over a C Foreign Function Interface (FFI), your AI tool measures the exact same hills, slopes, and oceans that players walk on.
- **Playable planet first**: Version `v0.1` ships as one networked spherical planet with editable voxels and AI district building before expanding into multi-planet space flight (`Phase 4`), self-hosting (`v0.5`), and Jump Gate federation (`v1.0`).
- **UE6 future-proof**: All heavy math lives inside `GenesisSimCore` with zero Unreal Engine headers, so upgrading engines later only swaps thin adapter glue.

---

## 2. The 7 Golden Rules (No Surprises)

Before writing a single line of engine code, v6.2 locks seven foundational engineering decisions so nothing breaks halfway through development.

| # | Decision | Plain-English Rule | Concrete Engineering Spec |
| :--- | :--- | :--- | :--- |
| **1** | **Ship `v0.1` as One Planet First** | Prove the gameplay loop on one spherical world before building galaxies or federation ops. | Single-host networked sphere with voxel sculpting and AI authoring first; space flight (`Phase 4`), self-hosting (`Phase 6`), and Jump Gates (`Phase 7`) unlock behind hard test gates. |
| **2** | **100% MIT RMC Core (Zero Pro)** | Never depend on paid RMC Pro features or runtime Nanite on procedural terrain. | Uses MIT `RealtimeMeshComponent` Core only; Nanite is used strictly for static `.uasset` building kits via `UHierarchicalInstancedStaticMeshComponent`, while `FGenesisCubeSphereQuadtree` handles streaming. |
| **3** | **EULA-Safe Server Packaging** | Never distribute Epic-linked dedicated server binaries publicly without written clearance. | Official dedicated server Open Container Initiative (OCI) images stay private; self-hosters build `genesis-server:local` locally in ~20s via `scripts/pack-local-server-oci.sh`. |
| **4** | **Operational Planet Size** | Build a crisp, walkable 10 km planet instead of an empty, laggy Earth-sized void. | `10 km` default radius (`8-24 km` supported), `6` cube faces, `32^3` Surface Nets leaf chunks (`0.5 m` voxels, `16 m` edge, `78.6 KB` padded buffer), `16` players (`32` stretch), `<= 20` sculpt ops/sec shard-wide. |
| **5** | **Strict Jump Gate Boundary** | Never trust another server's wallet balances, weapons, or scripts. | In `Phase 7`, only player identity (`eos_puid` / Decentralized Identifier), friend presence, and budget-clamped cosmetic visuals cross Jump Gates; currencies, stats, and scripts stay cluster-locked. |
| **6** | **Measured Percentile Benchmarks** | Never claim "60 FPS" or "0 ms jitter" without hardware specs and simulated lag. | Every target is tested as `p50` / `p95` / `p99` percentiles under `tc netem` (`80 ms` Round-Trip Time, `15 ms` jitter, `0.5%` packet loss) across Minimum, Recommended, and Stage A rigs. |
| **7** | **Engine-Agnostic Core (`UE6` Seam)** | Keep game math independent of Unreal Engine's internal headers. | Terrain math, Surface Nets, Keplerian orbits, East-North-Up (ENU) solvers, and the Luau VM cage live in pure C++20 (`GenesisSimCore`), tested natively in under `3s`. |

<details>
<summary><strong>Deep Dive: How v6.2 Resolved All 9 Issues Found in the v6.1 Feasibility Audit</strong></summary>

1. **UE5 EULA & Public OCI Risk**: Moved server containers to a private registry until written Epic approval; added `scripts/pack-local-server-oci.sh` for ~20s local wrapping.
2. **RMC Core vs. Pro Conflict**: Stripped runtime Nanite from procedural terrain and moved quadtree spatial streaming into custom C++ `GenesisTerrain`.
3. **Federation Trust Model**: Deferred Jump Gates to `Phase 7`, enforced cosmetic-only portability, added nonce + 30s TTL replay defense, Trust-On-First-Use (TOFU) key-pin Head-Up Display (HUD) warnings, and `PRE_JUMP` origin rollback.
4. **Stage A RAM & CPU Pinning**: Lowered container memory ceiling from `29 GB` to `24.5 GB` (leaving `7.5 GB` for Linux page cache and runtime) and replaced hardcoded `cpuset` strings with `init-topology.sh` using `lscpu`.
5. **UE 5.8 Migration Debt**: Extracted `GenesisSimCore` pure C++20 static library with standalone Clang/MSVC tests and a C FFI bridge to Rust.
6. **Unproven Performance Claims**: Replaced vague targets with `p50` / `p95` / `p99` pass criteria across six automated Gauntlet/`netem` benchmarks (`BM-01` through `BM-06`).
7. **Seamless Descent Cost**: Added a `1.5 ms/frame` RMC GPU upload budget, `180 m/s` atmospheric dive speed clamp, and parent-LOD collision + cloud-thickening fallback.
8. **Stubbed MCP Snippets**: Replaced placeholder constants with real `GenesisSimCore` FFI terrain surveys, ChaCha8 SAT OBB packing, slope-penalized A* roads, and SHA-256 golden fixture tests.
9. **Iris & Luau Sandbox Caveats**: Kept voxel chunks out of Iris (using R2 `.vxdelta` + reliable delta rings), added 64-bit generational entity handles, deferred Luau command queues, and added `libFuzzer` CBOR fuzzing.

</details>

---

## 3. How the Code & Licensing Are Organized

### Four-Boundary Repository Split

Putting 50 GB of binary 3D art inside a code repo ruins `git clone` speeds and slows down Continuous Integration (CI).
On the other hand, splitting C++ plugins and Rust services into separate repos causes protocol drift.
Project Genesis splits code and heavy assets cleanly across four boundaries under `github.com/genesis-universe/`:

```mermaid
flowchart LR
    R1["1. genesis (~25 MB Text Monorepo)\nPublic GitHub | MIT / Apache-2.0\nschemas, sim-core, engine-game, platform, deploy"]
    R2["2. genesis-assets (Binary Base Kit)\nPublic Git LFS Submodule | CC-BY-4.0\nSource .blend, Nanite kits, materials, SPDX manifest"]
    R3["3. UnrealEngine5.8 (Engine Fork)\nEpic GitHub Network | UE EULA\nPinned 5.8-release for CI InstalledBuild SDKs"]
    R4["4. planet-* (Live World Repos)\nSelf-Hosted Forgejo | 1 Repo per Planet\nENU YAML recipes, sparse .vxdelta, Luau scripts"]

    R1 -->|"Optional submodule mount at\nengine-game/Content/BaseLibrary"| R2
    R3 -->|"Provides read-only InstalledBuild\nto Tier-2 CI builder"| R1
    R1 -->|"Instantiates planet-template\ninto isolated planet repos"| R4
```

**Why this feels great to work in:**
- **2-second clone**: Cloning `genesis` downloads only ~25 MB of text, and the game still boots right away using the `<5 MB` procedural `GreyboxKit` fallback.
- **No GPLv3 legal traps**: Standard GPLv3 conflicts with the Unreal Engine End User License Agreement (EULA).
  Every Rust crate, schema, and deployment file uses dual **MIT OR Apache-2.0**; C++ core and adapters use **MIT**; starter templates use **CC0-1.0**; and original art assets use **CC-BY-4.0** verified by automated Software Package Data Exchange (SPDX) checks.
- **Lightweight sign-off**: Contributors use Developer Certificate of Origin (DCO 1.1) via `git commit -s` (`Signed-off-by:`), avoiding heavy Contributor License Agreement (CLA) paperwork.

### Single Source of Truth Schema Codegen

Instead of manually updating C++ headers, Rust structs, and Luau autocomplete types separately, `schemas/` drives all three deterministically in one command:

```mermaid
flowchart LR
    S["schemas/\nhost_api.toml + recipe_format.json"] -->|"cargo xtask codegen"| CPP["sim-core/ & engine-game/\nC++20 Luau Host Bindings"]
    S -->|"cargo xtask codegen"| RS["platform/crates/genesis-types/\nRust Structs & Validators"]
    S -->|"cargo xtask codegen"| LUAU["planet-template/types/\ngenesis.d.luau Autocomplete"]
```

<details>
<summary><strong>Explore the Full <code>genesis/</code> Monorepo Directory Tree</strong></summary>

```text
genesis/                                  # Primary Public Code Monorepo (~25 MB)
├── LICENSE-MIT & LICENSE-APACHE
├── CONTRIBUTING.md & SECURITY.md         # DCO 1.1, UE EULA guardrails, security disclosure
├── .gitmodules                           # Optional mount: engine-game/Content/BaseLibrary
├── .github/workflows/                    # fast-lane.yml (GH-hosted) & ue5-build.yml (gated)
├── schemas/
│   ├── host_api.toml                     # Generates C++ Luau bindings + Rust stubs + genesis.d.luau
│   └── recipe_format.json                # ENU district/landmark & signed bundle manifest schema
├── sim-core/                             # Pure C++20 Static Lib (ZERO UE headers, MIT)
│   ├── CMakeLists.txt                    # Compiles in <3s for native unit tests & libFuzzer
│   ├── include/genesis_sim/              # Cube-sphere, FastNoise2, Surface Nets, Kepler, Luau cage
│   └── fuzz/                             # libFuzzer targets: CBOR, YAML recipes, .vxdelta, bindings
├── engine-game/                          # Thin UE 5.8 Adapter Project (MIT)
│   ├── Genesis.uproject & Config/        # DefaultEngine.ini (Iris, LWC, Substrate, Custom Stencil)
│   ├── Content/GreyboxKit/               # <5 MB procedural fallback meshes/materials (always boots)
│   ├── Source/                           # Genesis, GenesisEditor, GenesisClient, GenesisServer Target.cs
│   └── Plugins/
│       ├── RealtimeMeshComponent/        # MIT Core ONLY (TriAxis-Games/RealtimeMeshComponent)
│       ├── GenesisUniverse/              # Thin UE adapter for 64-bit Kepler rails, SOI & handoff
│       ├── GenesisTerrain/               # FGenesisCubeSphereQuadtree + RMC Core + .vxdelta sync
│       ├── GenesisFlight/                # 6-DoF flight, Mach-dive drag & ShipInteriorGrid proxy cell
│       ├── GenesisLuau/                  # Bridges GenesisSimCore Luau VM + deferred command queue
│       └── GenesisRenderStyles/          # SkyAtmosphere/Cloud scaler, Spherical Ocean, PCG, PPV blend
└── platform/                             # Rust 1.88+ Workspace (MIT OR Apache-2.0)
    ├── Cargo.toml & xtask/               # `cargo xtask codegen | ue-gen | smoke-test`
    └── crates/
        ├── genesis-types/                # Auto-generated Rust structs from schemas/
        ├── genesis-cli/                  # `genesis init | dev | validate | test | push | mcp`
        ├── genesis-mcp/                  # `rmcp` 3.8 + GenesisSimCore FFI (SAT OBB, A* splines)
        ├── genesis-recipe-compiler/      # Compiles YAML ENU recipes -> deterministic chunk ops
        └── fleet-director/               # Docker socket backend (Stage A/B) & health orchestration
```

</details>

---

## 4. Pick Your Track (4 Ways to Jump In)

You don't need Unreal Engine 5.8 installed unless you are actively changing engine plugins.
Pick the track that fits what you want to do:

| Track | Who It Is For | What You Need Installed | Your Everyday Workflow |
| :--- | :--- | :--- | :--- |
| **Track 0: Players & Operators** | Players joining servers or operators hosting private star systems | Packaged client or Docker Engine | Join public planets, or run `init-topology.sh && docker compose up` after building a local server container via `pack-local-server-oci.sh`. |
| **Track 1: Planet Vibe Coders** | World builders designing towns, terrain, and Luau gameplay | `genesis` CLI + Local Server + Claude Code / Antigravity | Run `genesis init my-world && genesis dev`, prompt your AI agent via `.mcp.json` spatial solvers, run `genesis validate`, and `git push`. |
| **Track 2: Rust, SimCore & MCP Devs** | Systems devs working on math, CLI, MCP solvers, or backend APIs | Rust 1.88+ + Clang/CMake (**0 UE5 install**) | Clone `genesis` (~25 MB), edit `sim-core/`, `schemas/`, or `platform/`, and run native C++ tests, `libFuzzer`, and `cargo test --workspace` in `<45s`. |
| **Track 3: UE 5.8 C++ Contributors** | Engine devs working on rendering, RMC terrain, flight, or Iris networking | UE 5.8 Source + RockyLinux8 Clang SDK + Rust | Clone `genesis` (boots with `GreyboxKit` or optional `genesis-assets`), run `cargo xtask codegen && cargo xtask ue-gen`, and compile plugins. |

### Two-Tier Fork-Safe CI Security

```mermaid
flowchart LR
    PR["Pull Request Opened"] --> T1["Tier 1: GitHub-Hosted (<90s on every PR)\n• cargo xtask codegen --check\n• cargo clippy -- -D warnings & cargo nextest\n• sim-core CTest + short libFuzzer smoke\n• luau-analyze --strict + DCO + zero stray .uasset guard"]
    T1 -->|"Only if engine-game/** or schemas/** changed\nAND maintainer adds safe-to-build-ue label"| T2["Tier 2: Maintainer-Gated Self-Hosted UE 5.8\n• Read-only UE 5.8 InstalledBuild + local Zen DDC\n• Headless Gauntlet benchmarks (BM-01 to BM-06)\n• Pushes server OCI to private registry\n• Signs client releases with Sigstore Cosign"]
```

---

## 5. How Planets Look & Stream (Orbit to Street)

Every planet is 100% 3D and continuously explorable from orbital space down to street level and underground caves.
Instead of forcing the whole galaxy to look identical, each planet sets its own `render_profile` in `planet.toml`.
Photorealistic cyberpunk cities and cel-shaded comic moons can orbit the same star side by side without screen-space post-processing bleeding between them.

![Realistic PBR Lumen vs Cel-Shaded Toon Render Styles](docs/images/render-styles-comparison.jpg)

### Multi-Style Visual Matrix

| Visual Dimension | `pbr_lumen` (Hyper-Real Metropolis) | `cel_stylized` (Toon / Comic World) | 3D Orbital & System Space |
| :--- | :--- | :--- | :--- |
| **Surface Shading** | UE 5.8 Substrate Physically Based Rendering (PBR) metallic/roughness materials + wet clearcoat | UE 5.8 native Substrate Toon stepped Bidirectional Reflectance Distribution Function (BRDF) + custom color ramps | Object-level material binding so mixed-style moons coexist in one camera view |
| **Global Illumination** | Hardware-RT Lumen + MegaLights (Recommended); Lightweight GI (Minimum) | Lumen screen traces suppressed; UE 5.8 Lightweight GI + crisp directional sun | Analytical sun + planet albedo bounce; zero skybox baking |
| **Edge & Atmosphere** | Physical Rayleigh/Mie `SkyAtmosphere` + `48-96` step Volumetric Clouds | Custom Depth/Stencil (`0x01`) Sobel ink outlines + stylized cloud bands | Dual-frustum 64-bit depth camera + ~500 KB CI-baked 3D orbital impostors |
| **Ambient Life & Scatter** | GPU runtime Procedural Content Generation (PCG) street clutter + `MassEntity` pedestrian/hover traffic | GPU runtime PCG stylized flora/rocks + `MassEntity` village/creature loops | Keplerian planetary rails + Redis 3D sector-hash ship/gate beacons |

### Orbit-to-Street Architecture & Voxel Streaming

![Orbit-to-Street Cross-Section Architecture](docs/images/orbit-to-street-architecture.jpg)

1. **Equal-Area Tangential Cube-Sphere + `32^3` Surface Nets**:
   Each planet maps 6 cube faces (`f` in `0..5`) with coordinates `(u, v)` in `[-1, 1]^2` via `d = Normalize(tan(pi * u / 4), tan(pi * v / 4), 1)` multiplied by `(R_planet + h)` so chunks stay roughly equal in area even near poles and cube corners.
   Tiles farther than `2 km` sample Single Instruction, Multiple Data (SIMD) **FastNoise2** heightfields.
   Chunks closer than `2 km` switch to **`32^3` Naive Surface Nets** (`34^3` padded = `78,608` bytes fitting inside CPU L2 cache: `int8` quantized Signed Distance Field + `uint8` Substrate material index), allowing true caves, tunnels, and overhangs.
   `FGenesisCubeSphereQuadtree` streams vertex/index buffers straight into MIT **RMC Core** (`URealtimeMeshSimple`) with dithered Level of Detail (LOD) blends, while the headless server skips visual meshes entirely and cooks Chaos physics collision only within `256 m` of active players or ships.

2. **Out-of-Band Voxel Sync (Keeping Iris Fast)**:
   Unreal's **Iris** replication system handles players, vehicles, ships, and up to `128` promoted Non-Player Characters (NPCs) at `30 Hz` - never raw voxel terrain chunks.
   Terrain edits use two dedicated paths so late-joiners and diggers never stall gameplay:

```mermaid
sequenceDiagram
    participant Client as Game Client
    participant R2 as HTTPS / R2 Snapshot Cache
    participant Server as UE 5.8 Dedicated Server (30 Hz)

    Note over Client,Server: Path 1 - Late Join or World Load (Bulk Pull)
    Client->>R2: Fetch compressed RLE .vxdelta (planet_id, chunk_key, snapshot_seq)
    R2-->>Client: Cached SHA-256 terrain baseline

    Note over Client,Server: Path 2 - Live Player Digging (Delta Ring <= 20 ops/sec)
    Client->>Server: Reliable Sculpt RPC (chunk_key, brush, material_id)
    Server->>Server: Validate & update Chaos collision (256 m bubble)
    Server-->>Client: FGenesisVoxelEditRing broadcast (monotonic op_seq)
    Server->>R2: Compact live edits into new snapshot (every 60s or 1,000 ops)
```

3. **Real-Time Planetary Environment (`GenesisRenderStyles`)**:
   - **Per-Radius Sky & Clouds**: Scales `BottomRadius = radius_km`, multiplies Rayleigh/Mie scattering by `6360.0 / radius_km`, and shifts `r.VolumetricCloud.ViewRaySampleMaxCount` from `96` samples in orbit down to `48` below the clouds.
   - **Custom Spherical Ocean (`M_GenesisSphericalOcean`)**: Replaces UE5's flat Water plugin with a true spherical shell at `radius_km + sea_level_m`, blending Gerstner waves, Beer-Lambert depth refraction, and shoreline foam within `1.5 km` into an analytical Fresnel horizon from space.
   - **Zero-Network GPU PCG Scatter**: Grass, rocks, and street props spawn locally on the client GPU (`UPCGComponent`), seeded deterministically from `HashCombine(planet_seed, chunk_key)` and masked around `.vxdelta` caves and ENU road/building footprints - costing `0` server CPU and `0` network bandwidth.
   - **Smooth Orbital Transition (`UGenesisAtmosphereBlender`)**: Smoothly ramps atmospheric post-processing between `entry_height_m` (e.g., `3,200 m`) and `cloud_top_m` (e.g., `1,100 m`), switching `cel_stylized` worlds to Lightweight GI inside the atmosphere so toon shading never flickers.

4. **Budgeted Streaming Continuity (Zero Floor Fall-Throughs)**:
   Background workers push Surface Nets meshes into a frustum-and-velocity priority queue.
   `FGenesisMeshCommitScheduler` limits main-thread Render Hardware Interface (RHI) uploads to `<= 4` chunks or `<= 1.50 ms` per frame, whichever comes first.
   Atmospheric drag clamps low-altitude dives below `1,500 m` Above Ground Level (AGL) to `<= 180 m/s`.
   If slow disk I/O still falls behind, the quadtree holds parent-LOD collision and thickens cloud opacity until leaf collision finishes cooking, guaranteeing zero floor fall-throughs even on Minimum PCs.

<details>
<summary><strong>Reference Configs: <code>planet.toml</code>, UE 5.8 Iris <code>Target.cs</code>, <code>DefaultEngine.ini</code> &amp; <code>GenesisAtmosphereBlender.cpp</code></strong></summary>

```toml
# planet-template/planet.toml
[planet]
slug              = "neo-tokyo"
seed              = 8849201948271
generator_version = 1
radius_km         = 10.0
gravity_g         = 0.92
sea_level_m       = 0.0
render_profile    = "pbr_lumen"       # "pbr_lumen" | "cel_stylized"

[atmosphere]
entry_height_m        = 3200.0
cloud_bottom_m        = 650.0
cloud_top_m           = 1150.0
ray_samples_orbit     = 96
ray_samples_surface   = 48
max_low_alt_speed_mps = 180.0

[streaming_budgets]
max_rmc_commits_frame = 4
max_upload_ms_frame   = 1.5
pcg_scatter_radius_m  = 350.0
```

```csharp
// engine-game/Source/GenesisServer.Target.cs
using UnrealBuildTool;
public class GenesisServerTarget : TargetRules {
    public GenesisServerTarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        CppStandard = CppStandardVersion.Cpp20;
        bUseIris = true; // Must match GenesisClientTarget
        bUseLoggingInShipping = true;
        bCompileWithPluginSupport = true;
        ExtraModuleNames.Add("GenesisCore");
    }
}
```

```ini
; engine-game/Config/DefaultEngine.ini
[SystemSettings]
net.Iris.UseIrisReplication=1
wp.Runtime.EnableServerStreaming=1

[/Script/OnlineSubsystemUtils.IpNetDriver]
ReplicationSystemClassName="/Script/IrisCore.ReplicationSystem"
NetServerMaxTickRate=30
MaxClientRate=100000
MaxInternetClientRate=100000

[/Script/Engine.RendererSettings]
r.Substrate=1
r.Lumen.HardwareRayTracing=1
r.MegaLights.Allowed=1
r.CustomDepth=3 ; CustomDepth + Stencil (0x01) for per-object cel outlines
```

```cpp
// engine-game/Plugins/GenesisRenderStyles/Source/Private/GenesisAtmosphereBlender.cpp
void UGenesisAtmosphereBlender::UpdateViewTransition(
    const FVector& CameraWorldPos,
    const FGenesisPlanetRenderConfig& PlanetCfg,
    APostProcessVolume* PlanetPPV)
{
    const double DistFromCenterCm = FVector::Distance(CameraWorldPos, PlanetCfg.CenterWorldCm);
    const double AltitudeMeters = (DistFromCenterCm - PlanetCfg.RadiusCm) * 0.01;
    // 0.0 in deep space -> 1.0 below the upper cloud-entry shell
    const float RawAlpha = FMath::GetRangePct(
        PlanetCfg.AtmoEntryHeightM, // e.g., 3,200 m on a 10 km radius planet
        PlanetCfg.CloudTopHeightM,  // e.g., 1,100 m
        static_cast<float>(AltitudeMeters));
    const float SmoothAlpha = FMath::SmoothStep(0.0f, 1.0f, FMath::Clamp(RawAlpha, 0.0f, 1.0f));
    PlanetPPV->BlendWeight = SmoothAlpha;

    const bool bInStylizedAtmo = (PlanetCfg.Profile == EGenesisRenderProfile::CelStylized) && (SmoothAlpha > 0.05f);
    if (bInStylizedAtmo != bLastStylizedAtmoState) {
        bLastStylizedAtmoState = bInStylizedAtmo;
        ApplyStylizedGiOverrides(bInStylizedAtmo); // Switches to UE 5.8 Lightweight GI
    }
}
```

</details>

---

## 6. Space Flight, Orbits & Walkable Starships

Moving around a rotating planet inside a flying spaceship usually causes terrible physics jitter in multiplayer games.
Project Genesis solves this cleanly using 64-bit coordinates, deterministic orbits, and stationary interior proxy cells.

![Walkable Starship Interior Proxy Cell Diagram](docs/images/ship-interior-proxy.jpg)

- **Native 64-Bit Large World Coordinates (LWC)**: Dedicated servers never call `SetWorldOriginLocation`.
  Compressed star systems (`20-50 million km` across) fit comfortably inside UE5's `~88 million km` `WORLD_MAX` using IEEE-754 double `FVector` coordinates, while `FLargeWorldRenderPosition` automatically keeps shaders camera-relative.
- **Deterministic Keplerian Rails**: Planets compute mean anomaly `M(t) = M0 + n * (t - t0)` and solve `E - e * sin(E) = M(t)` in `4` Newton-Raphson iterations (`<30 ns`, zero network sync).
  Entering a planet's atmosphere converts velocity cleanly via `v_surface = v_inertial - (omega_planet x r)`, while characters smoothly align radial gravity `g = Normalize(P_planet - P_actor)` via `CMC::SetGravityDirection`.
- **Walkable Moving Starships (`ShipInteriorGrid`)**: Each multi-crew ship spawns a stationary **Interior Proxy Cell** at a reserved world offset.
  Crew members walk around the cabin under rock-solid deck gravity with zero network jitter, while the client composites the stars and rotating planets outside the cockpit windows using the ship's live orbital transform.

---

## 7. Hardened Luau Scripting Sandbox (`GenesisLuau`)

Because planet creators and AI agents write gameplay scripts in Luau, every script runs inside a strict defensive cage so buggy or malicious code can never crash the server or corrupt memory.

```mermaid
flowchart LR
    Script["Untrusted Planet / Avatar Luau Script"] --> Cage["Sandbox Guardrails\n• 64 MB Planet / 1 MB Avatar Arena (GenesisLuauAlloc)\n• Cycles64() Deadline (500 us World / 50 us PlayerPhysics)\n• Frozen Globals (luaL_sandbox + luaL_sandboxthread)"]
    Cage -->|"Passes 64-bit Opaque Handle\n{SlotIndex, Generation}"| Host["Host Closure Validation\n(Zero raw C++ pointers or UObject*)"]
    Host -->|"Pushes validated struct"| Queue["Per-VM Deferred Host Command Queue\n(Applied strictly AFTER script tick ends)"]
    Queue --> Physics["Chaos Physics & Server State\n+ 200 ms Local-Frame Hitscan Rewind"]
```

- **Opaque Generational Handles Only**: Luau never touches raw C++ pointers or `UObject*`.
  Every host call passes a 64-bit `FGenesisEntityHandle { uint32 SlotIndex; uint32 Generation; }` checked against the host table to eliminate use-after-free bugs when actors despawn.
- **Deferred Command Queue**: Mutators (`world.spawnProp`, `economy.requestTransfer`, `vehicle.applyImpulse`) queue validated commands that execute only after all scripts finish ticking, blocking reentrant Chaos physics exploits.
- **Bounded CBOR Hot-Reload & Fuzzing**: `onSave()` and `onRestore()` reject functions, userdata, and metatables while enforcing `max_depth <= 16`, `max_keys <= 4,096`, and `<= 256 KB` (`262,144` bytes).
  Automated `libFuzzer` harnesses in `sim-core/fuzz/` continuously hammer the CBOR deserializer, YAML recipe parser, `.vxdelta` decoder, and every C++ Luau host binding.

---

## 8. AI World-Building with `genesis-mcp`

When an AI assistant builds a 3D town on a curved sphere, guessing coordinates causes floating buildings, clipped cliffs, and crooked roads.
`genesis-mcp` (Rust 1.88+, `rmcp 3.8.0`, `mlua 0.12`) eliminates guesswork by linking directly to `GenesisSimCore` over C FFI and running real geometry solvers.

```mermaid
flowchart LR
    Prompt["Creator Prompt\nin Claude Code / Antigravity"] --> Survey["1. terrain_survey\n32x32 ENU grid over FastNoise2 + .vxdelta\n(min/mean/max height, slope histogram, ocean mask)"]
    Survey --> Solve["2. district_layout_solve\nChaCha8 2D SAT OBB packing\n+ Slope-penalized A* roads\n+ Basement extrusion (zero floating buildings)"]
    Solve --> Validate["3. validate_planet\nluau-analyze --strict\n+ 10M-step mlua simulation_spec\n+ VRAM/prefab/tick budget check"]
    Validate -->|"SHA-256 identical across\nLinux, Windows & macOS"| Push["genesis validate && git push\nto Forgejo planet repo"]
```

### The Three Real Spatial Solvers (Zero Stubs)

1. **`terrain_survey`**: Evaluates the exact FastNoise2 graph plus local `terrain/edits/*.vxdelta` files across a `32x32` East-North-Up (ENU) grid, returning real elevation bounds, central-difference slope histograms, and ocean-mask overlap ratios.
2. **`district_layout_solve`**: Packs buildings on the local ENU tangent plane using deterministic ChaCha8-seeded 2D Separating Axis Theorem (SAT) Oriented Bounding Box (OBB) collision checks (rejecting slopes steeper than `max_slope_deg` and underwater cells).
   It routes roads with slope-penalized A* (`w = d * [1 + 8 * tan^2(theta)]`), calculates basement extrusion `Delta_z = max(z_anchor - z_terrain) + 0.5 m` across building corners so zero structures float, and writes stable entity IDs to `layout/districts.yaml`.
3. **`validate_planet`**: Runs `luau-analyze --strict --defs=types/genesis.d.luau`, executes `tests/simulation_spec.luau` in `mlua` with a `10,000,000`-step limit and seeded Pseudo-Random Number Generator (PRNG), and verifies prefab, VRAM, and tick budgets against `genesis.toml`.
   `cargo test -p genesis-mcp` enforces that `SHA256(district_layout_solve(seed=1337, fixture="coastal_town"))` produces byte-for-byte identical YAML on Linux, Windows, and macOS.

### Human + Bounded AI Agent Governance

| Role | Owns | Hard Guardrail (Must Not Own Alone) |
| :--- | :--- | :--- |
| **Human Technical Director** | Architecture, `schemas/` contracts, security sign-off, phase-gate certification. | Never merges unmeasured perf claims or unreviewed C++ memory/netcode changes. |
| **Unreal C++ Agent** | `GenesisTerrain`, `GenesisFlight`, `GenesisRenderStyles` modules & unit tests. | Cannot alter `schemas/`, Iris replication contracts, or Luau sandbox limits without review. |
| **Rust / MCP Agent** | `genesis-cli`, `genesis-mcp` solvers, `xtask` codegen, recipe compiler, golden fixtures. | Cannot mark any MCP tool complete without deterministic fixture tests and zero hardcoded outputs. |
| **Platform / DB Agent** | `state-api`, `fleet-director`, SQL migrations, topology scripts, Prometheus dashboards. | Cannot weaken cluster ledger isolation or cross-host trust boundaries. |
| **QA / Perf Agent** | Gauntlet bot scenarios, `tc netem` harnesses, `libFuzzer` suites, regression CSV reports. | Cannot certify any exit gate without attaching repeatable benchmark capture artifacts. |

---

## 9. Self-Hosting (Stage A) & Zero-Trust Federation

### 32 GB Stage A Bare-Metal Host Budget (`24.5 GB` Ceiling)

To prevent Linux Out-of-Memory (OOM) kills during live gameplay and background planet builds, container limits total `24.5 GB`, leaving `7.5 GB` reserved for the OS kernel, filesystem page cache, and Docker runtime.
Operators run `deploy/stage-a/init-topology.sh` first so `lscpu` detects Simultaneous Multithreading (SMT) siblings portably across AMD Ryzen, EPYC, and Intel Xeon CPUs.

```mermaid
flowchart TB
    Host["32 GB Bare-Metal Host (6 Physical Cores / 12 Threads)"]
    Host --> Game["starsystem-01 | 10.0 GB\n${GAME_CPUS}: 3 Cores (6 Threads)\nHeadless UE 5.8 (-nullrhi, 30 Hz Iris)"]
    Host --> CI["${CI_CPUS}: 2 Cores (4 Threads)"]
    Host --> DB["${DB_CPUS}: 1 Core (2 Threads)"]
    Host --> OS["Linux Kernel, Page Cache & Docker\n7.5 GB Reserved Headroom"]

    CI --> Signer["ci-signer | 6.0 GB\nMutex-queued (1 build), cpu_shares: 256, read_only"]
    CI --> Forgejo["forgejo (10) | 2.0 GB\nSelf-hosted planet Git repos & webhooks"]

    DB --> Postgres["postgres (17) | 3.5 GB\nshared_buffers=1GB, WAL archive -> R2"]
    DB --> Control["controlplane | 1.5 GB\nRust state-api + fleet-director (~80 MB RSS)"]
    DB --> Edge["redis + caddy | 1.5 GB\n27-cell 3D sector hash + automatic TLS"]
```

<details>
<summary><strong>Stage A Deployment Files: <code>init-topology.sh</code>, <code>docker-compose.yml</code> &amp; PostgreSQL 17 Ledger Schema</strong></summary>

```bash
#!/usr/bin/env bash
# deploy/stage-a/init-topology.sh - Maps physical cores portably across AMD & Intel
set -euo pipefail
mapfile -t CORES < <(lscpu -p=CORE | grep -v '^#' | sort -nu)
if (( ${#CORES[@]} < 6 )); then
  echo "ERROR: Stage A requires >= 6 physical cores (found ${#CORES[@]})" >&2
  exit 1
fi
cpus_for_cores() {
  local target_re="^($(IFS='|'; echo "$*"))$"
  lscpu -p=CPU,CORE | grep -v '^#' | awk -F, -v re="$target_re" '$2 ~ re {print $1}' | paste -sd,
}
cat > .env.cpuset <<EOF
GAME_CPUS=$(cpus_for_cores "${CORES[0]}" "${CORES[1]}" "${CORES[2]}")
DB_CPUS=$(cpus_for_cores "${CORES[3]}")
CI_CPUS=$(cpus_for_cores "${CORES[4]}" "${CORES[5]}")
EOF
```

```yaml
# deploy/stage-a/docker-compose.yml (Excerpt with dynamic cpuset & 24.5 GB ceiling)
services:
  postgres:
    image: postgres:17-alpine
    cpuset: "${DB_CPUS}"
    mem_limit: 3584m
    volumes:
      - pg_data:/var/lib/postgresql/data
      - ../../platform/migrations:/docker-entrypoint-initdb.d:ro

  control-plane:
    image: genesis-control-plane:local
    environment:
      AUTH_MODE: ${AUTH_MODE:-local_oidc} # "local_oidc" (LAN/offline) or "eos" (public)
    cpuset: "${DB_CPUS}"
    mem_limit: 1536m
    depends_on: [postgres, redis]

  ci-signer:
    image: genesis-ci-signer:local
    cpuset: "${CI_CPUS}"
    cpu_shares: 256
    mem_limit: 6g
    read_only: true

  star-system-01:
    image: genesis-server:local # Built locally via scripts/pack-local-server-oci.sh
    command: ["/Game/Maps/PlanetProof", "-nullrhi", "-nosound", "-unattended", "UseIrisReplication=1", "-port=7777"]
    cpuset: "${GAME_CPUS}"
    mem_limit: 10g
    ports: ["7777:7777/udp"]
```

```sql
-- platform/migrations/0001_core_ledger_and_leases.sql (Core Tables)
CREATE TABLE cluster_identity (
  cluster_id     UUID PRIMARY KEY DEFAULT gen_random_uuid(),
  cluster_name   TEXT NOT NULL,
  ed25519_pubkey BYTEA NOT NULL
);

CREATE TABLE ledger_entries (
  entry_id        UUID PRIMARY KEY DEFAULT gen_random_uuid(),
  cluster_id      UUID NOT NULL REFERENCES cluster_identity(cluster_id),
  idempotency_key TEXT UNIQUE NOT NULL,
  debit_wallet    UUID NOT NULL REFERENCES wallets(wallet_id),
  credit_wallet   UUID NOT NULL REFERENCES wallets(wallet_id),
  amount          BIGINT NOT NULL CHECK (amount > 0 AND debit_wallet <> credit_wallet)
);

CREATE TABLE handoff_leases (
  lease_id       UUID PRIMARY KEY,
  ship_entity_id UUID NOT NULL,
  ship_payload   JSONB NOT NULL, -- Atomic ship + crew + docked craft + velocity
  status         TEXT NOT NULL CHECK (status IN ('OFFERED','ACKED','CONFIRMED','ABORTED')),
  expires_at     TIMESTAMPTZ NOT NULL
);
```

</details>

### Phase 7 Zero-Trust Jump Gate Federation

An Ed25519 key proves **who** a server is, never **whether** that server is honest.
When independent self-hosted star systems link via Jump Gates in `Phase 7`, transfers follow a zero-trust lease protocol:

```mermaid
sequenceDiagram
    participant Origin as Origin Cluster
    participant Dest as Destination Cluster
    participant HUD as Player Client HUD

    Origin->>Origin: 1. Write PRE_JUMP safe orbital checkpoint
    Origin->>Dest: 2. mTLS 1.3 + Ed25519 challenge (cluster_id, player_did, monotonic_nonce, issued_at_unix, ttl=30s)
    Dest->>Dest: 3. Verify signature, nonce & TTL; clamp incoming ship/avatar cosmetics locally (ignore external wallets/items)
    alt Destination reachable & TOFU key matches
        Dest-->>Origin: ACKED -> CONFIRMED handoff_lease
        Origin-->>HUD: Transfer crew & cosmetic recipe cleanly
    else Timeout, unreachable host, or Ed25519 key mismatch
        Origin-->>HUD: TOFU warning & clean rollback to PRE_JUMP orbital anchor (zero loss)
    end
```

---

## 10. The 8-Phase Proof-Driven Roadmap & Benchmarks

### Mandatory Acceptance Benchmarks (`BM-01` to `BM-06`)

Every performance claim must pass a 30-minute automated Gauntlet bot soak under simulated real-world lag (`tc netem delay 40ms 7.5ms distribution normal loss 0.5%` = `80 ms` RTT with `15 ms` jitter).

| ID | Benchmark | Reference Hardware | Defined Workload | Pass Criteria (`p50` / `p95` / `p99`) |
| :--- | :--- | :--- | :--- | :--- |
| **BM-01** | Surface Loop | Minimum PC: `6c/12t` CPU, RTX 2060S (`8 GB`), `16 GB` RAM, NVMe | `10 km` sphere, `150` instanced kit buildings, `pbr_lumen` (Lightweight GI) & `cel_stylized`, `8` networked players | Frame time `p50 <= 22 ms`, `p95 <= 33.3 ms` (`>= 30 FPS`), VRAM `<= 6.8 GB`, `0` physics fall-throughs. |
| **BM-02** | City + Descent | Recommended PC: `8c` CPU, RTX 4070 (`12 GB`), `32 GB` RAM, NVMe | Orbit (`50 km`) to street landing at `180 m/s` max low-alt speed, Hardware-RT Lumen + MegaLights, `5,000` local Mass agents | Frame time `p50 <= 13 ms`, `p95 <= 16.6 ms` (`>= 60 FPS`), RMC upload `p99 <= 1.5 ms/frame`. |
| **BM-03** | Tick Under CI | Stage A Host: `6c/12t` bare metal, `32 GB` RAM, cgroup-pinned | `16` active players + `64` promoted NPCs + `10` voxel edits/sec while `ci-signer` runs a concurrent smoke build | `30 Hz` server tick `p50 <= 14 ms`, `p99 <= 30.0 ms`, overrun ticks (`> 33.3 ms`) `< 0.5%`. |
| **BM-04** | Voxel Sync | Stage A Host + `4` Clients (`1` late-joiner at `T+15m`) | `5,000` cumulative `.vxdelta` cave/crater edits across cube-face seams and poles + server restart | `100%` chunk CRC32 match across server and all `4` clients within `5s` of join or restart. |
| **BM-05** | CLI & MCP | GitHub Standard Runner (`4 vCPU`, `16 GB` RAM) | Fixture planet: `50` OBB buildings, `12` road splines, `2,000` LOC strict Luau, `20` unit specs | `genesis validate` `p95 <= 50 ms`; `district_layout_solve` `p95 <= 250 ms`; `100%` SHA-256 fixture match. |
| **BM-06** | Handoff Faults | `1` Space Server + `1` Planet Shard + Fault Injector | `500` automated 4-crew ship entries with `5%` injected shard timeouts and `5%` mid-entry client disconnects | `0` duplicate/lost ships or inventories; `100%` orbital bounce on timeout; `>= 99%` nominal completion. |

### Reordered Proof-Driven Roadmap (Phases 0-7)

**Hard Gate Rule:** Never advance a phase just because code compiles.
Advance only when the exit gate passes on a reproducible build with captured Unreal Insights, CSV, or test-fixture evidence committed to milestone release notes.

```mermaid
flowchart LR
    P0["Phase 0\nTechnical Proof"] --> P1["Phase 1\nReproducible\nFoundation"]
    P1 --> P2["Phase 2\nEditable Voxel\nPlanet"]
    P2 --> P3["Phase 3\nAI Toolchain\n(v0.1 Release)"]
    P3 --> P4["Phase 4\nOrbit, Ships &\nInteriors"]
    P4 --> P5["Phase 5\nMulti-Style\nVisual Polish"]
    P5 --> P6["Phase 6\nSelf-Hosting\n(v0.5 Release)"]
    P6 --> P7["Phase 7\nFederation\n(v1.0 Release)"]
```

| Phase | Milestone | Build Scope | Mandatory Exit Gate (Reproducible Evidence Required) |
| :--- | :--- | :--- | :--- |
| **Phase 0** | Technical Proof | Minimal UE 5.8 C++ project + `GenesisSimCore`, dedicated Linux server, `1` sphere (`FastNoise2` heightfield), radial `SetGravityDirection`, `1` player controller, `2` clients. | Two clients join over `netem` (`80 ms` RTT), walk completely around a `10 km` sphere including cube seams/poles, and log baseline FPS, tick time, RAM, and bandwidth. |
| **Phase 1** | Reproducible Foundation | Hybrid `genesis` monorepo (~25 MB), `schemas/`, `cargo xtask codegen`, `GreyboxKit`, `pack-local-server-oci.sh`, Tier-1 GitHub CI. | Clean machine clones repo, runs codegen + tests, wraps local server container, and connects client with zero undocumented steps (server images stay private). |
| **Phase 2** | Editable Voxel Planet | `32^3` Naive Surface Nets caves/overhangs on RMC Core, dithered LODs, async Chaos collision, out-of-band `.vxdelta` R2 snapshots + live delta ring. | Passes **BM-04** (`5,000` seam/pole edits survive restart and match CRC32 on late-joiner) and meets **BM-01** terrain frame budget. |
| **Phase 3** | **`v0.1` Release: Single-Host Editable Planet** | `genesis-cli`, real `genesis-mcp` ENU SAT/A* solvers, hardened `GenesisLuau` VM cage + `libFuzzer`, CBOR hot-reload. | Passes **BM-05**: Claude Code / Antigravity authors a collision-free district + Luau game mode from prompt, passes strict validation, and reproduces identical SHA-256 output. |
| **Phase 4** | Orbit, Ships & Interiors | `64`-bit Keplerian rails, `6`-DoF patched-conics flight, rotating surface frame conversion, Mach-dive drag envelope, stationary `ShipInteriorGrid` proxy cell. | `4` networked clients walk inside a moving starship cabin, launch from surface to orbit, land on an orbiting moon, and record bounded position-reconciliation error. |
| **Phase 5** | Multi-Style Visual Polish | `GenesisRenderStyles` (`pbr_lumen` + `cel_stylized` Substrate Toon/Stencil), per-radius `SkyAtmosphere`/clouds, spherical ocean, GPU PCG scatter, orbital impostors. | Passes **BM-01** and **BM-02** across both photorealistic and cel-shaded planets in one continuous flight session with upload `p99 <= 1.5 ms`. |
| **Phase 6** | **`v0.5` Release: Self-Hosting** | Stage A `docker-compose.yml` (`24.5 GB` cap + `init-topology.sh`), Postgres double-entry ledger, Forgejo + isolated `ci-signer`, R2 WAL backup/restore, runbooks. | Passes **BM-03**; external operator deploys a private star system from scratch, pushes a signed planet update, and passes a `<30 min` R2 restore drill. |
| **Phase 7** | **`v1.0` Release: Federation** | Dynamic Planet Shards (`handoff_leases`), Jump Gate registry, mTLS/Ed25519 `nonce + TTL` handshake, cosmetic-only ship/avatar clamp, TOFU key-pin HUD warnings. | Passes **BM-06** plus adversarial red-team suite (rogue host item/currency injection blocked, replay blocked, mid-jump host kill recovers cleanly to origin anchor). |

---

<div align="center">
<sub>Source specification: <a href="Project%20Genesis%20Open-Source%20Master%20Engineering%20Blueprint%20v6.2">Project Genesis Open-Source Master Engineering Blueprint v6.2</a> (29 November 2026)</sub>
</div>
