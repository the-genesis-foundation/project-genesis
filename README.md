<div align="center">

# Project Genesis

### Self-Building 3D Space-to-Street Universe

**Fly from deep space down to city streets. Reshape whole planets. Walk inside moving starships. And build your own game by just talking to AI.**

[![Engine](https://img.shields.io/badge/Unreal_Engine-5.8_%28C%2B%2B20%29-0E1128?style=for-the-badge&logo=unrealengine)](https://www.unrealengine.com/)
[![Tooling](https://img.shields.io/badge/Rust-1.88%2B_MCP_%26_CLI-DEA584?style=for-the-badge&logo=rust)](https://www.rust-lang.org/)
[![Scripting](https://img.shields.io/badge/Scripting-Sandboxed_Luau-00A2FF?style=for-the-badge)](https://luau.org/)
[![License](https://img.shields.io/badge/License-MIT_%2F_Apache--2.0-2EA44F?style=for-the-badge)](#3-how-the-code--licensing-are-organized)
[![Track](https://img.shields.io/badge/Track-v0.1_Planet_%E2%86%92_v0.5_Host_%E2%86%92_v1.0_Federated-7C3AED?style=for-the-badge)](#10-the-8-phase-proof-driven-roadmap--benchmarks)

![Project Genesis Space-to-Street Universe](docs/images/hero-universe.jpg)

*Engineering Specification v6.2 (29 November 2026). This README is the canonical specification.*

[60-Second Overview](#1-what-is-project-genesis-in-60-seconds) · [Locked Rules](#2-the-7-golden-rules-no-surprises) · [Repos & Tracks](#3-how-the-code--licensing-are-organized) · [Planetary Rendering](#5-how-planets-look--stream-orbit-to-street) · [Ships & Physics](#6-space-flight-orbits--walkable-starships) · [AI World Builder](#8-ai-world-building-with-genesis-mcp) · [Self-Hosting](#9-self-hosting-stage-a--zero-trust-federation) · [Roadmap](#10-the-8-phase-proof-driven-roadmap--benchmarks) · [Architecture & Plan](#11-unrestricted-creation-architecture--workstream-plan) · [World Content](#12-world-content-terrain-objects-wearables-people--space)

</div>

---

## 1. What Is Project Genesis (In 60 Seconds)?

Project Genesis is a free, open-source multiplayer 3D universe.
It runs on **Unreal Engine 5.8** (`C++20`), **Rust**, and **Luau** (the scripting language Roblox uses).
Think of a small solar system where every planet is a real round world you can fly down to, dig into, and fill with cities.

### The Big Idea: Every Planet Is Its Own Game

Each creator picks what their planet becomes.
One person turns their planet into a battle royale, Fortnite style.
Another builds a realistic racing simulator, Forza style.
A third makes an arcade kart racer, Mario Kart style.
All three planets live in the same universe, run on the same engine core, and were all built by chatting with AI agents.

Your game mode belongs to your planet.
It stays on your planet.
It must fit inside your planet's resource budget, so one planet's game mode can never slow down or crash anyone else's world.

### One Galactic Character (Ready Player One Style)

You don't build a new character on every planet.
You build one galactic character, once.
Your identity, look, weapons, powers, and possessions live in the **Galactic Vault**, a signed player registry that every planet checks (details in section 9).
So your character and your stuff exist on every planet.
Each planet's owner still decides what actually *works* there, like a kart world switching off weapons.

### How People Build

You don't learn clunky in-game "Creative Mode" menus.
You tell any AI coding agent (**Claude Code**, **Google Antigravity**, or any MCP or CLI compatible agent) what you want, like "put a fishing town on the coast."
The AI doesn't guess 3D coordinates and hope for the best.
It calls real measuring and layout tools - the **Rust Model Context Protocol (MCP)** solvers - which use the exact same terrain math the game server runs.
So when the AI says "this ground is flat enough to build on," it's true.

### No Paid Parts

The project removes every paid dependency.
No Perforce, no paid mesh plugin, no paid voxel tools.
Everything in the core is free and open source.

### The Big Picture

```mermaid
flowchart TB
    subgraph Creators["Creators & Players"]
        AI["AI Coding Agents (Claude Code / Antigravity)"]
        Player["Game Clients (UE 5.8)"]
        Op["Self-Host Operator (Docker Compose)"]
    end

    subgraph Tooling["AI Building Tools (Rust 1.88+)"]
        CLI["genesis-cli (init / dev / validate / push)"]
        MCP["genesis-mcp (measuring, layout & validation tools)"]
        FFI["Direct plug into the game's own math"]
    end

    subgraph Core["Shared Simulation Brain (Pure C++20)"]
        SimCore["GenesisSimCore (planet shapes, terrain, orbits, script cage)"]
    end

    subgraph Runtime["Unreal Engine 5.8 Adapter & Server"]
        UE["Thin UE 5.8 Plugins (terrain, flight, visuals, scripts)"]
        RMC["RMC Core (MIT) + Iris 30 Hz Networking"]
    end

    subgraph Infra["Self-Hosted Server Stack (24.5 GB budget)"]
        Forgejo["Forgejo (1 repo per planet)"]
        PG["PostgreSQL 17 (money & ship handoff records)"]
        R2["HTTPS / R2 (terrain snapshots)"]
        Redis["Redis + Caddy (find players & encrypt traffic)"]
    end

    Vault["Galactic Vault (signed player profiles & possessions)"]

    AI -->|"Prompts & measuring requests"| MCP
    Player <-->|"30 Hz game state + live terrain edits"| UE
    Player -->|"Download terrain snapshots"| R2
    Op -->|"docker compose up"| Infra
    CLI --> MCP
    MCP --> FFI --> SimCore
    UE --> SimCore
    UE --> RMC
    UE <--> PG
    UE <--> Redis
    UE <-->|"Verify player grants"| Vault
    CLI -->|"git push"| Forgejo
```

**Why this matters:**
- **The AI's tools never lie**: The AI measures terrain through the same math the server uses, so what it builds is what players walk on.
- **One planet first**: Version `v0.1` is a single playable planet with diggable terrain and AI city building. Space flight (`Phase 4`), self-hosting (`v0.5`), and planet-to-planet travel (`v1.0`) unlock later, each behind hard tests.
- **Ready for the next engine**: All heavy math lives in `GenesisSimCore` with zero Unreal Engine code inside. If Unreal Engine 6 arrives later, we swap the thin adapter layer and keep the brain.

---

## 2. The 7 Golden Rules (No Surprises)

Before writing engine code, v6.2 locks seven decisions so nothing breaks halfway through development.

| # | Decision | Plain-English Rule | What That Means in Practice |
| :--- | :--- | :--- | :--- |
| **1** | **Ship `v0.1` as One Planet First** | Prove the fun on one spherical world before building galaxies or planet-to-planet travel. | One hosted planet with diggable terrain and AI building comes first. Space flight (`Phase 4`), self-hosting (`Phase 6`), and Jump Gates (`Phase 7`) unlock only after passing hard tests. |
| **2** | **100% Free Mesh Plugin (Zero Pro)** | Never depend on paid plugin features or costly rendering on terrain. | Uses only the MIT-licensed `RealtimeMeshComponent` Core. Nanite rendering is used only for static building kits, while custom code streams the terrain. |
| **3** | **Safe Server Packaging** | Never ship Epic-linked server software publicly without written permission. | Official server containers stay private. Self-hosters build their own server container locally in about 20 seconds with one script. |
| **4** | **A Planet You Can Walk Across** | Build a crisp, walkable 10 km planet, not an empty, laggy Earth-sized void. | `10 km` default radius (`8-24 km` supported), `16` players (`32` stretch), diggable terrain at `0.5 m` detail, and at most `20` dig operations per second across the planet. |
| **5** | **Planets Don't Trust Each Other, They Trust the Vault** | Never accept another server's word about money, weapons, or possessions. Check the signed Galactic Vault instead. | Identity, appearance, inventory, and powers are signed by the Galactic Vault, so no host can forge them. Each planet decides which item categories it allows with capability flags in `genesis.toml`. Planet currencies stay local until a global one lands in the last stage of `Phase 7`. |
| **6** | **Real Numbers, Not Vibes** | Never claim "60 FPS" without saying which hardware, and never skip fake lag in tests. | Every target is tested as average, 95th, and 99th percentile under simulated lag (`80 ms` round trip, `15 ms` jitter, `0.5%` packet loss) on minimum, recommended, and server hardware. |
| **7** | **The Brain Doesn't Know Unreal Exists** | Keep all game math in a library that never includes Unreal Engine headers. | Terrain math, planet shapes, orbits, building layouts, and the script cage live in pure `C++20` (`GenesisSimCore`), tested natively in under `3s`. |

<details>
<summary><strong>Deep Dive: The 9 Problems Found in the v6.1 Audit and How v6.2 Fixed Each One</strong></summary>

1. **Unreal EULA & public container risk**: Server containers moved to a private registry until Epic approves in writing. A script (`pack-local-server-oci.sh`) lets self-hosters build their own in ~20s.
2. **Free vs paid plugin conflict**: Runtime Nanite was stripped from terrain. Streaming now lives in custom C++ (`GenesisTerrain`).
3. **Travel trust model**: Planet-to-planet travel moved to `Phase 7`, allows appearance only, adds replay defense, warns players the first time they meet a new server, and rolls back safely if the far side fails.
4. **Server RAM & CPU pinning**: Container memory ceiling lowered from `29 GB` to `24.5 GB`, and core assignment now detects the CPU at startup instead of hardcoding names.
5. **Engine upgrade debt**: The pure `GenesisSimCore` library was extracted so it can be built and tested without Unreal.
6. **Unproven claims**: Vague targets were replaced with pass/fail numbers across six automated benchmarks (`BM-01` through `BM-06`).
7. **Cost of diving into atmosphere**: Added a `1.5 ms/frame` upload budget, a `180 m/s` speed clamp low over the ground, and a fallback that keeps collision active while detail loads.
8. **Fake tool demos**: Placeholder constants were replaced with real terrain surveys, real building packing, real road pathfinding, and fingerprint (SHA-256) tests that prove identical output every time.
9. **Networking & script risks**: Voxel chunks were kept out of the general sync system, scripts got safer handles and deferred commands, and automated fuzzing now attacks every data parser.

</details>

---

## 3. How the Code & Licensing Are Organized

### Four Repos, Four Jobs

Putting 50 GB of 3D art inside a code repo ruins download speeds and slows down testing.
But splitting the engine code and the game math into separate repos causes them to drift apart.
Project Genesis lives in the `the-genesis-foundation` GitHub organization.
Today that is one public repo: `github.com/the-genesis-foundation/project-genesis` (this repo).
The other three boundaries below (asset kit, engine fork, planet repos) open as the project grows.

```mermaid
flowchart LR
    R1["1. genesis (~25 MB Text Monorepo)\nPublic GitHub | MIT / Apache-2.0\nschemas, sim-core, engine-game, platform, deploy"]
    R2["2. genesis-assets (Binary Base Kit)\nPublic Git LFS Submodule | CC-BY-4.0\nSource .blend, Nanite kits, materials, SPDX manifest"]
    R3["3. UnrealEngine5.8 (Engine Fork)\nEpic GitHub Network | UE EULA\nPinned 5.8-release for CI InstalledBuild SDKs"]
    R4["4. planet-* (Live World Repos)\nSelf-Hosted Forgejo | 1 Repo per Planet\nlayout recipes, terrain edits, Luau scripts"]

    R1 -->|"Optional submodule mount at\nengine-game/Content/BaseLibrary"| R2
    R3 -->|"Provides read-only InstalledBuild\nto Tier-2 CI builder"| R1
    R1 -->|"Instantiates planet-template\ninto isolated planet repos"| R4
```

**Why this feels great to work in:**
- **2-second clone**: Cloning `genesis` downloads about 25 MB of text, and the game still boots right away using a tiny procedural placeholder kit.
- **No legal traps**: Standard open-source licenses conflict with the Unreal Engine agreement, so every Rust crate, schema, and deployment file uses dual **MIT OR Apache-2.0**, C++ code uses **MIT**, starter templates use **CC0-1.0**, and art uses **CC-BY-4.0** with automated license checks.
  Art made by a generator or an AI model uses **CC0-1.0** with a provenance record, because such output may carry no copyright to attribute.
- **Light sign-off**: Contributors sign off with `git commit -s` instead of heavy legal paperwork.

### One File Defines the Types Everywhere

Game rules and data types are written once, and one command regenerates the matching code for all three languages:

```mermaid
flowchart LR
    S["schemas/\nhost_api.toml + recipe_format.json"] -->|"cargo xtask codegen"| CPP["sim-core/ & engine-game/\nC++20 script bindings"]
    S -->|"cargo xtask codegen"| RS["platform/crates/genesis-types/\nRust Structs & Validators"]
    S -->|"cargo xtask codegen"| LUAU["planet-template/types/\ngenesis.d.luau Autocomplete"]
```

Change the schema once and the C++ game, the Rust tools, and the script autocomplete all update together, with no chance of one drifting ahead of the others.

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

You don't need Unreal Engine 5.8 installed unless you're changing the engine plugins themselves.
Pick the track that fits you:

| Track | Who It Is For | What You Need Installed | Your Everyday Workflow |
| :--- | :--- | :--- | :--- |
| **Track 0: Players & Operators** | Players joining servers or operators hosting their own star systems | Packaged game client or Docker Engine | Join public planets, or run `init-topology.sh && docker compose up` after building a local server container with `pack-local-server-oci.sh`. |
| **Track 1: Planet Vibe Coders** | Creators who want their own planet and their own game mode on it | `genesis` CLI + Local Server + Claude Code / Antigravity | Run `genesis init my-world && genesis dev`, describe what you want to your AI agent (it uses the `.mcp.json` measuring tools), run `genesis validate`, and `git push`. This is the track for "my planet is a battle royale" or "my planet is a racing world." |
| **Track 2: Rust, SimCore & MCP Devs** | Systems developers working on math, CLI, tools, or backend APIs | Rust 1.88+ + Clang/CMake (**no UE5 install**) | Clone `genesis` (~25 MB), edit `sim-core/`, `schemas/`, or `platform/`, and run native C++ tests, fuzzing, and `cargo test --workspace` in under 45 seconds. |
| **Track 3: UE 5.8 C++ Contributors** | Engine developers working on rendering, terrain, flight, or networking | UE 5.8 Source + RockyLinux8 Clang SDK + Rust | Clone `genesis` (boots with `GreyboxKit` or optional `genesis-assets`), run `cargo xtask codegen && cargo xtask ue-gen`, and compile plugins. |

### Two-Tier Code Review Security

```mermaid
flowchart LR
    PR["Pull Request Opened"] --> T1["Tier 1: GitHub-Hosted (<90s on every PR)\n• codegen up to date\n• Rust lint & tests\n• C++ tests + short fuzz smoke\n• strict script analysis + DCO + no stray art files"]
    T1 -->|"Only if engine-game/** or schemas/** changed\nAND maintainer adds safe-to-build-ue label"| T2["Tier 2: Maintainer-Gated Self-Hosted UE 5.8\n• Read-only UE 5.8 InstalledBuild + local shader cache\n• Full automated benchmarks (BM-01 to BM-06)\n• Pushes server container to private registry\n• Signs client releases"]
```

Every pull request gets a fast automated check.
Only changes that touch the engine or the schemas get the slow full-engine build, and only after a maintainer approves it.

---

## 5. How Planets Look & Stream (Orbit to Street)

Every planet is a real 3D sphere you can explore continuously from space, through the clouds, down to street level and into caves.
Each planet picks its own art style in `planet.toml`.
A photorealistic cyberpunk city and a cartoon comic moon can orbit the same star side by side.

![Realistic PBR Lumen vs Cel-Shaded Toon Render Styles](docs/images/render-styles-comparison.jpg)

### Two Art Styles, One Universe

| Visual Dimension | `pbr_lumen` (Realistic City World) | `cel_stylized` (Toon / Comic World) | 3D Orbital & System Space |
| :--- | :--- | :--- | :--- |
| **Surface Shading** | UE 5.8 Substrate physically based materials with wet clearcoat | UE 5.8 native toon shading with custom color ramps | Materials bind per object, so a realistic moon and a cartoon moon can share one camera view |
| **Global Illumination** | Hardware ray tracing + MegaLights (recommended); Lightweight GI (minimum) | Screen traces off; lightweight GI plus a crisp sun | Analytic sunlight and planet bounce light, nothing baked |
| **Edge & Atmosphere** | Physically based sky + `48-96` step volumetric clouds | Ink outlines on objects + stylized cloud bands | A special depth camera handles huge distances, using small baked images for far planets |
| **Ambient Life** | GPU spawns street clutter, pedestrians, and hover traffic locally | GPU spawns stylized plants, rocks, and creatures locally | Planets follow real orbital paths; ships and gates announce through the sector registry |

### Orbit to Street: How the Streaming Works

![Orbit-to-Street Cross-Section Architecture](docs/images/orbit-to-street-architecture.jpg)

1. **A round planet built like a cube, then inflated**:
   The planet starts as a cube with 6 faces, inflated into a sphere so every face keeps roughly the same area, even at the poles and corners.
   Terrain far away (beyond `2 km`) is computed from a fast noise function.
   Terrain nearby switches to voxel data at `0.5 m` detail, which allows real caves, tunnels, and overhangs you can dig.
   The nearby chunks are turned into meshes with a recipe called Naive Surface Nets and streamed to the GPU with smooth level-of-detail blending, while the headless server skips visuals and only builds physics collision within `256 m` of players or ships.

2. **Terrain edits travel on their own tracks, so digging never lags the game**:
   Unreal's Iris sync system moves players, vehicles, ships, and up to `128` special NPCs at `30 Hz`, but never raw terrain chunks.
   Terrain changes use two separate paths, so someone digging can never stall someone joining late:

```mermaid
sequenceDiagram
    participant Client as Game Client
    participant R2 as HTTPS / R2 Snapshot Cache
    participant Server as UE 5.8 Dedicated Server (30 Hz)

    Note over Client,Server: Path 1 - Joining late or loading the world (big download)
    Client->>R2: Fetch compressed terrain snapshot (planet, chunk, version)
    R2-->>Client: Cached terrain baseline, fingerprint-checked

    Note over Client,Server: Path 2 - Someone digging right now (small live updates)
    Client->>Server: Reliable dig request (chunk, brush, material)
    Server->>Server: Check it's legal, update physics nearby
    Server-->>Client: Broadcast the dig to everyone watching that chunk
    Server->>R2: Fold live edits into a fresh snapshot (every 60s or 1,000 edits)
```

3. **Sky, clouds, and ocean scale with the planet**:
   - **Sky and clouds sized to the planet**: The atmosphere shell scales with the planet's radius, and cloud quality shifts from high detail in orbit to lighter detail under the clouds.
   - **A truly round ocean**: Instead of Unreal's flat water, a spherical ocean shell wraps the whole planet, with waves, depth-based color, shoreline foam, and a clean horizon line visible from space.
   - **Free scenery**: Grass, rocks, and street props are placed by the player's own GPU, using a seed tied to the terrain. The server pays nothing and sends nothing.
   - **Smooth entry into the sky**: Effects fade in gradually between `entry_height_m` (about `3,200 m`) and the cloud tops (about `1,100 m`), so cartoon worlds switch lighting modes inside the atmosphere without flickering.

4. **Slow loading can never drop you through the floor**:
   Meshes load in a priority queue that respects what you're looking at and how fast you're moving.
   Uploads to the graphics card are capped at `4` chunks or `1.50 ms` per frame, whichever comes first.
   Low-altitude dives are clamped to `180 m/s` so you can't outrun the loader.
   If disk loading still falls behind, the system keeps the coarser collision active and thickens the clouds until fine detail arrives.
   Either way, there is always ground under your feet.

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

Walking around inside a spaceship that's flying around a rotating planet usually causes horrible physics jitter in multiplayer games.
Project Genesis fixes this with three clean ideas: coordinates that don't run out, orbits computed with real math, and ship cabins that are secretly stationary.

![Walkable Starship Interior Proxy Cell Diagram](docs/images/ship-interior-proxy.jpg)

- **Coordinates that never run out**: Dedicated servers never reset the world origin.
  A whole compressed star system (`20-50 million km` across) fits inside Unreal's coordinate range using 64-bit floating point, and the renderer keeps the camera at the center so far-away objects still draw correctly.
- **Orbits from real math, not network sync**: Each planet computes its own position with the same orbit equations NASA uses, from a shared clock.
  Every client gets the same answer, so orbits cost zero network traffic.
  Entering an atmosphere converts your velocity cleanly into the planet's spinning frame, and your body aligns with downward gravity automatically.
- **Walkable moving starships (the secret room trick)**: Each multi-crew ship spawns a *stationary* interior room at a reserved far-away offset.
  Crew walk around that room with rock-solid gravity and zero jitter.
  The client then paints the stars and rotating planets outside the cockpit windows using the ship's live position in space.
  Inside feels still, outside looks fast.

---

## 7. Hardened Luau Scripting Sandbox (`GenesisLuau`)

Because planet creators and AI agents write game logic in Luau, every script runs inside a strict locked box.
A buggy or malicious script can never crash the server, read memory it shouldn't, or stall the physics.

```mermaid
flowchart LR
    Script["Untrusted Planet / Avatar Luau Script"] --> Cage["Sandbox Guardrails\n• 64 MB memory for planet scripts, 1 MB for avatar scripts\n• Hard time limit per tick (500 us world / 50 us player physics)\n• Frozen globals - scripts can't rewrite the rulebook"]
    Cage -->|"Passes safe ID\n{SlotIndex, Generation}"| Host["Handle Validation\n(Zero raw pointers reach scripts)"]
    Host -->|"Pushes validated request"| Queue["Deferred Command Queue\n(Changes apply only AFTER the script's tick ends)"]
    Queue --> Physics["Chaos Physics & Server State\n+ 200 ms hit rewind for fair shots"]
```

- **Scripts only ever hold safe ID tokens**: A script never touches a raw C++ pointer or Unreal object.
  Every reference is a 64-bit ID checked against the live entity table, so a despawned object can't be used by mistake.
- **Changes queue up, they don't fire instantly**: When a script asks to spawn something, move money, or shove a vehicle, the request is validated and placed in a queue.
  The queue runs only after every script has finished its tick.
  This blocks tricks where a script would poke physics while physics is mid-step.
- **Saving and loading is bounded and fuzzed**: Hot-reload data rejects functions and hidden internals, with hard limits on depth (`16`), keys (`4,096`), and size (`256 KB`).
  Automated fuzzing machines (`libFuzzer`) constantly attack every data parser: the binary save format, the recipe files, the terrain delta format, and every script binding.

---

## 8. AI World-Building with `genesis-mcp`

When an AI builds a 3D town on a curved sphere by guessing coordinates, you get floating buildings, buildings clipped into cliffs, and crooked roads.
`genesis-mcp` removes the guessing.
It plugs straight into the game's own terrain math and runs real geometry tools.

```mermaid
flowchart LR
    Prompt["Creator Prompt\nin Claude Code / Antigravity"] --> Survey["1. terrain_survey\nMeasure the actual ground\n(32x32 grid: heights, slopes, water)"]
    Survey --> Solve["2. district_layout_solve\nPlace buildings with no overlaps,\nroute roads around steep slopes,\nextrude basements so nothing floats"]
    Solve --> Validate["3. validate_planet\nStrict script checks +\n10-million-step simulation +\nbudget checks against genesis.toml"]
    Validate -->|"Identical output on\nLinux, Windows & macOS"| Push["genesis validate && git push\nto the planet's repo"]
```

### The Three Real Tools (Zero Stubs)

1. **`terrain_survey`**: Asks the actual terrain engine (the same noise graph plus any local player edits) for real heights, real slope steepness, and real water coverage on a `32x32` grid around the build site.
2. **`district_layout_solve`**: Places buildings on a flat map of the local ground with real collision math, seeded for reproducibility, rejecting spots that are too steep or underwater.
   It routes roads around steep hills, and it sinks a basement under every building's corners so no structure ever floats.
   The result is written to `layout/districts.yaml` with stable IDs.
3. **`validate_planet`**: Runs strict static analysis on all Luau scripts, then executes the planet's own test spec in a real script engine with a `10,000,000`-step limit and a seeded random number generator, and checks prefab, VRAM, and tick budgets from `genesis.toml`.
   Automated tests prove that the same layout request produces byte-for-byte identical output on Linux, Windows, and macOS.

This is the "any game mode" foundation.
Terrain, layouts, and validation are genre-neutral tools.
Whether your planet becomes a battle royale arena, a race circuit, or a kart track, the AI measures the same ground with the same tools.

### Content Tools (Section 12)

The toolchain adds `world.set_terrain_palette`, `asset.catalog_query`, `asset.validate`, `avatar.compose_appearance`, `world.set_population`, `system.create`, `system.ephemeris` and `galaxy.query`, and extends `terrain_survey` with material IDs and `primitive.compose` with materials and SDF trees.
Each obeys the same rule as the three tools above: deterministic SHA-256 fixtures, zero hardcoded outputs, and a `genesis-cli --json` twin.

### Art Tools (Section 12)

The toolchain adds `asset.generate_procedural`, `asset.generate_model`, `asset.import`, `asset.make_game_ready` and `asset.submit_for_review`, and extends `asset.validate` with provenance and generator checks.
Each obeys the same rule as the tools above: deterministic fixtures, zero hardcoded outputs, and a `genesis-cli --json` twin.
Where an output cannot be byte-identical (a Blender script or an AI model), the fixture pins mesh statistics within a tolerance or the provenance record instead of the mesh.
`genesis-mcp` never holds an API key and never calls a paid service.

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

### One Decent PC Runs a Whole Star System

To stop a full hard drive of background work from killing live gameplay, the containers on a `32 GB` host are capped at `24.5 GB` total, leaving `7.5 GB` for Linux itself.
The operator runs one script first, which detects which CPU cores belong to which physical core, so the pinning works on AMD and Intel alike.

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

### The Galactic Vault: One Character, Every Planet

Project Genesis aims for the Ready Player One model: you create one galactic character, once.
Your identity, appearance, weapons, powers, and possessions live in the **Galactic Vault**, a signed player registry that every planet checks.
Planet servers never mint items or money.
Only the Vault signs a grant, so no rogue host can invent a god-sword or a wallet out of thin air.

| Vault Record | What It Holds | Travels Where |
| :--- | :--- | :--- |
| **Identity** | One verified player ID for the whole universe | Every planet |
| **Appearance** | Your character's look, budget-clamped per destination | Every planet |
| **Inventory** | Weapons, items, and possessions as signed records | Every planet that allows them |
| **Powers** | Abilities mapped to standard host verbs (dash, shield, projectile) | Every planet that supports those verbs |
| **Progression** | Opt-in shared stats and reputation | Every planet (opt-in) |
| **Currency** | Local planet money first, global later | Last stage of `Phase 7` |

Each planet still owns its own rules.
Its `genesis.toml` declares **capability flags**: which item categories are legal there.
A kart world can switch off combat items entirely.
A battle royale world can accept everything.
So the rule is: **your character and possessions live everywhere, their power is decided where you stand.**

One decision stays open for the Technical Director: who operates the Vault.
One central operator is easier and matches the Ready Player One model, but it is a choke point.
A federation of audited operators with quorum signing is more decentralized but heavier to build.
The plan: start central for `v1.0`, and design the schemas so a federation can replace it later.

### Planet-to-Planet Travel (Phase 7): Trust No Server, Trust the Vault

A cryptographic key proves *who* a server is, never *whether* it's honest.
So when independent self-hosted star systems link up with Jump Gates in `Phase 7`, the destination verifies the player's possessions against the Vault, not against the visiting server:

```mermaid
sequenceDiagram
    participant Origin as Origin Cluster
    participant Vault as Galactic Vault
    participant Dest as Destination Cluster
    participant HUD as Player Client HUD

    Origin->>Origin: 1. Save a safe orbital checkpoint before the jump
    Origin->>Vault: 2. Request fresh signed grants for the jumping player
    Vault-->>Dest: 2. Signed identity, appearance, inventory & power records
    Dest->>Dest: 3. Verify signatures; apply local capability flags (allow, clamp, or ignore)
    alt Destination reachable & signatures valid
        Dest-->>Origin: Acknowledged -> Confirmed handoff
        Origin-->>HUD: The crew member arrives as their galactic character
    else Timeout, unreachable Vault, or bad signature
        Origin-->>HUD: Warn the player & roll back to the safe orbital anchor (zero loss)
    end
```

Destinations cache signed grants for a short time, so a Vault outage never freezes an inventory in the middle of a match.
Scripts and game modes always stay home: a planet's game is its own, only players travel.

---

## 10. The 8-Phase Proof-Driven Roadmap & Benchmarks

### Mandatory Acceptance Benchmarks (`BM-01` to `BM-06`)

Every performance claim must survive a 30-minute automated soak test with bot players and simulated real-world lag (`80 ms` round trip with `15 ms` jitter and `0.5%` packet loss).

| ID | Benchmark | Reference Hardware | Defined Workload | Pass Criteria (`p50` / `p95` / `p99`) |
| :--- | :--- | :--- | :--- | :--- |
| **BM-01** | Surface Loop | Minimum PC: `6c/12t` CPU, RTX 2060S (`8 GB`), `16 GB` RAM, NVMe | `10 km` sphere, `150` instanced kit buildings, both art styles, `8` networked players | Frame time `p50 <= 22 ms`, `p95 <= 33.3 ms` (`>= 30 FPS`), VRAM `<= 6.8 GB`, `0` physics fall-throughs. |
| **BM-02** | City + Descent | Recommended PC: `8c` CPU, RTX 4070 (`12 GB`), `32 GB` RAM, NVMe | Orbit (`50 km`) to street landing at `180 m/s` max low-alt speed, full lighting, `5,000` local background agents | Frame time `p50 <= 13 ms`, `p95 <= 16.6 ms` (`>= 60 FPS`), terrain upload `p99 <= 1.5 ms/frame`. |
| **BM-03** | Tick Under CI | Stage A Host: `6c/12t` bare metal, `32 GB` RAM, cgroup-pinned | `16` active players + `64` promoted NPCs + `10` voxel edits/sec while a concurrent build runs on the same machine | `30 Hz` server tick `p50 <= 14 ms`, `p99 <= 30.0 ms`, overrun ticks (`> 33.3 ms`) `< 0.5%`. |
| **BM-04** | Voxel Sync | Stage A Host + `4` Clients (`1` late-joiner at `T+15m`) | `5,000` cumulative terrain edits across cube-face seams and poles + server restart | `100%` chunk checksum match across server and all `4` clients within `5s` of join or restart. |
| **BM-05** | CLI & MCP | GitHub Standard Runner (`4 vCPU`, `16 GB` RAM) | Fixture planet: `50` buildings, `12` road splines, `2,000` lines of strict Luau, `20` unit specs | `genesis validate` `p95 <= 50 ms`; `district_layout_solve` `p95 <= 250 ms`; `100%` SHA-256 fixture match. |
| **BM-06** | Handoff Faults | `1` Space Server + `1` Planet Shard + Fault Injector | `500` automated 4-crew ship entries with `5%` injected shard timeouts and `5%` mid-entry client disconnects | `0` duplicate/lost ships or inventories; `100%` orbital bounce on timeout; `>= 99%` nominal completion. |

### The Roadmap (Phases 0-7)

**Hard Gate Rule:** Never advance a phase just because the code compiles.
A phase advances only when its exit gate passes on a reproducible build, with real evidence (profiles, CSVs, or test fixtures) committed to the release notes.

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
| **Phase 0** | Technical Proof | Minimal UE 5.8 C++ project + `GenesisSimCore`, dedicated Linux server, `1` sphere (noise heightfield), radial gravity, `1` player controller, `2` clients. | Two clients join over simulated lag (`80 ms` RTT), walk completely around a `10 km` sphere including cube seams and poles, and log baseline FPS, tick time, RAM, and bandwidth. |
| **Phase 1** | Reproducible Foundation | Hybrid `genesis` monorepo (~25 MB), `schemas/`, `cargo xtask codegen`, `GreyboxKit`, `pack-local-server-oci.sh`, Tier-1 GitHub CI. | A clean machine clones the repo, runs codegen + tests, builds the local server container, and connects a client with zero undocumented steps (server images stay private). |
| **Phase 2** | Editable Voxel Planet | Surface Nets caves/overhangs on RMC Core, blended detail levels, async physics collision, out-of-band terrain snapshots + live dig ring. | Passes **BM-04** (`5,000` seam/pole edits survive a restart and match checksums for a late joiner) and meets the **BM-01** terrain frame budget. |
| **Phase 3** | **`v0.1` Release: Single-Host Editable Planet** | `genesis-cli`, real `genesis-mcp` measuring/layout/validation tools, hardened `GenesisLuau` script cage + fuzzing, hot-reload. | Passes **BM-05**: Claude Code / Antigravity authors a collision-free district + a Luau game mode from a prompt, passes strict validation, and reproduces identical output. |
| **Phase 4** | Orbit, Ships & Interiors | 64-bit orbital rails, full 6-direction flight, spinning-planet frame conversion, dive drag limits, stationary ship interior rooms. | `4` networked clients walk inside a moving starship cabin, launch from the surface to orbit, land on an orbiting moon, and record bounded position error. |
| **Phase 5** | Multi-Style Visual Polish | `GenesisRenderStyles` (realistic + cartoon), planet-scaled sky and clouds, spherical ocean, GPU scenery, orbital impostors. | Passes **BM-01** and **BM-02** across both a photorealistic and a cartoon planet in one continuous flight session, with upload `p99 <= 1.5 ms`. |
| **Phase 6** | **`v0.5` Release: Self-Hosting** | Stage A `docker-compose.yml` (`24.5 GB` cap + core detection script), Postgres money ledger, Forgejo + isolated build signer, backup/restore drill, runbooks. | Passes **BM-03**; an outside operator deploys a private star system from scratch, pushes a signed planet update, and completes a restore drill in under `30 min`. |
| **Phase 7** | **`v1.0` Release: Federation** | Dynamic planet shards (handoff leases), Jump Gate registry, encrypted + fresh-nonce handshakes, Galactic Vault signed grants staged as identity -> appearance -> inventory -> powers, per-planet capability flags, first-contact key warnings. | Passes **BM-06** plus an adversarial red-team suite (rogue host minting blocked by Vault signatures, replay and stale-grant attacks blocked, a Vault outage degrades to cached grants, a host dying mid-jump recovers cleanly to the origin anchor). |

---

---

## 11. Unrestricted Creation Architecture & Workstream Plan

The engine exists to impose **physics, not opinions**.
Full document: [`docs/ARCHITECTURE_AND_PLAN.md`](docs/ARCHITECTURE_AND_PLAN.md).
The summary below is the canonical placement; the document carries the full detail.

### Two Layers: An Always-On Engine Floor, Opt-In Game Rules

| Layer | What It Is | Always On? |
| :--- | :--- | :--- |
| **Layer 0: Engine Stability Clamps** | Mathematical crash immunity, not gameplay limits: IEEE-754 `NaN`/infinity sanitizers, dynamic collision sub-stepping (no tunneling, no artificial low-speed caps), octree/clipmap LOD streaming, memory pool bounds, cooperative coroutine time-slicing. | Yes, in C++, unremovable. |
| **Layer 1: Ruleset Manifests** | Optional JSON/Luau rulesets (`sandbox_unrestricted.json`, `survival_flux.json`, `competitive_pvp.json`) that add resource, power, heat, or mass budgets, metered in C++ as forces, raycasts, and projectiles actually execute. | No. Default manifest is `sandbox_unrestricted`: zero artificial caps. |

This is how the two truths of this project coexist: creative building and planet generation run with **zero artificial stat caps**, while a host who wants a survival economy or a competitive mode loads the manifest that meters it.
A planet's structured game mode still fits the resource budget its ruleset declares, per Golden Rule 4.

### Freely Composable Atomic Primitives

No rigid "car" or "weapon" presets.
`GenesisSimCore` exposes atomic building blocks that Luau scripts and AI agents compose freely:

| Primitive Domain | Raw C++ Capabilities | Example Creations (Luau / Agent-Built) |
| :--- | :--- | :--- |
| **Planet & Spatial** | 64-bit floating origin, SDF/voxel volumes, programmable 3D vector gravity fields (point-mass, ringworld, anomalies), atmosphere & fluid volumes | Exoplanets, hollow worlds, ringworlds, cave networks, terraforming rigs |
| **Matter & Geometry** | Procedural meshes, SDF solids, custom density, friction, restitution, fracture thresholds | Custom hulls, deformable tires, breakable structures |
| **Constraints & Forces** | 6-DOF joints, servos, springs, force/impulse emitters, aero/hydrofoil surfaces | Walking mechs, VTOLs, orbital tethers, active suspension |
| **Sensors & Signal I/O** | Raycasts, radar sweeps, IMUs, barometers, stress sensors, virtual CAN/signal buses | Autonomous rovers, fly-by-wire avionics, multi-script modular craft |
| **Visuals & Audio** | Programmable shaders/materials, particles, dynamic lights, procedural synth/granular audio | Thruster plumes, exhaust backfires, reactive HUDs |

Worlds run in a **64-bit floating-origin coordinate space** (`double` world coordinates, local `float` physics islands), with hybrid SDF + chunked-octree voxels and SIMD/GPU noise graphs (`fbm`, `voronoi`, `ridged`, `union`, `subtract`, `smooth_blend`) and collision-mesh regeneration during terraforming.

### Pooled Capability-Based Luau Runtime

On top of the section 7 script cage:

- **Pooled sandboxed threads**: `luaL_sandboxthread` with frozen globals, shared read-only prototypes, and a C++ slab allocator, instead of a full `lua_State` per vehicle or weapon.
- **Capability handles, not world access**: a script sees only the components physically wired to its entity; detach a thruster and its capability degrades cleanly.
- **Circuit breakers**: runaway loops trip per-subsystem breakers with telemetry instead of freezing the simulation.
- **Server-authoritative forces, client prediction**: gameplay-critical forces run on fixed server ticks (`-O2` Luau bytecode); cosmetic VFX and predicted inputs stay client-side.

### Any Agent, Any Harness

- **MCP clients** (Claude Code, Codex CLI, Cursor, Windsurf, Cline, Roo Code, OpenCode, Zed): JSON-RPC 2.0 over `stdio`, or Streamable HTTP/SSE for remote and multi-agent swarms.
- **Shell agents** (Aider, SWE-agent, custom loops): `genesis-cli --json`, 1:1 parity with every MCP tool.
- **Zero-hallucination discovery**: auto-generated `.d.luau` definitions, JSON Schemas for planet/primitive specs, and this repo's `AGENTS.md`, so agents inspect real APIs instead of guessing.

```json
{
  "mcpServers": {
    "genesis": {
      "command": "./bin/genesis-mcp",
      "args": ["--mode", "stdio", "--ruleset", "sandbox_unrestricted"]
    }
  }
}
```

```bash
./bin/genesis-cli schema list --json
./bin/genesis-cli world create-planet --spec ./planets/custom_world.json --json
./bin/genesis-cli sim step --ticks 600 --telemetry ./out/telemetry.json
```

### The Five Engine Workstreams

These land inside the phase gates of section 10; they do not replace them.

| Workstream | Scope | Lands In |
| :--- | :--- | :--- |
| **1. Crash-Immune Foundation & Ruleset Layer** | Layer 0 clamps; Layer 1 ruleset loader with flux/capacitor metering. | `GenesisSimCore` from Phase 0; loader with the Phase 3 toolchain. |
| **2. Planet & World-Gen Engine** | SDF/noise evaluator, 64-bit floating origin, vector gravity, atmosphere/fluid volumes. | Phase 2 (terrain) and Phase 4 (orbital rails). |
| **3. Atomic Primitive ECS & Pooled Luau** | Data-oriented ECS of bodies, joints, sensors, buses, VFX; pooled coroutines, capabilities, circuit breakers, fixed-tick netcode. | Phases 2-4 in `GenesisSimCore`; hardens the Phase 3 script cage. |
| **4. Universal `genesis-mcp` & `genesis-cli`** | Dual-transport MCP + JSON CLI parity: `schema.inspect`, `world.*`, `primitive.*`, `sim.*`, plus agent bootstrap files. | Phase 3 `v0.1` toolchain (extends the section 8 tool set). |
| **5. World Content Pipeline** | Prefab and wearable manifests, terrain palettes, avatar base, archetypes, `system.toml`, the generator register, plus the `asset.*`, `avatar.*`, `system.*` and `galaxy.*` tools. | Phases 2-7 as section 12 lists; no phase moves. |

</div>

---

## 12. World Content: Terrain, Objects, Wearables, People & Space

Every planet is built from the same kinds of content, and each kind has one format, one licence rule and one budget.
People and AI agents make the base art, and a person approves every kit entry; agents choose, place, compose and parametrize it through `genesis-mcp`.

### One Asset, Two Art Styles

Every asset has one shape and two looks: a `pbr_lumen` material set and a `cel_stylized` material set.
The planet where the asset is seen decides which look it wears.
Asset source lives in `genesis-assets` as `.blend` and glTF 2.0, with an SPDX licence line per asset in its manifest.
Only `CC0-1.0` and `CC-BY-4.0` art is accepted, and a credits screen is built from the manifests.
Planets may carry their own art files from `Phase 6`, and until then planet art is kit and procedural only.

| Content | Format | Who Makes It | Budget | Lands In |
| :--- | :--- | :--- | :--- | :--- |
| **Terrain materials** | `[terrain]` palette in `planet.toml` (at most `16` materials) + biome rules | People and generators make texture sets; agents choose palettes and rules | Palette size + texture budget in `genesis.toml` | `Phase 2`, cel looks in `Phase 5` |
| **Buildings & props** | `schemas/prefab_manifest.json`; every kit prefab has a `GreyboxKit` twin | People and generators make the kit; agents place it; creators compose their own from SDF solids | Prefab and VRAM budgets in `genesis.toml` | `Phase 2` greybox, `Phase 3` solver, `Phase 5` full kit |
| **Wearables** | Prefab manifest + slot, skeleton, tier `S`/`M`/`L`, fallback | Curated catalog first | Destination appearance tier; over-tier items fall back | `Phase 3` local, `Phase 7` Vault-signed |
| **Avatars** | One open skeleton, parametric body, base animation set | People make the base; players set parameters | Avatar tier per destination | `Phase 3` |
| **Crowds & creatures** | Archetype table: body range + wearables + optional Luau | Agents compose from the catalog | Agent counts in `genesis.toml` (`128` synced NPCs) | `Phase 3` tool, `Phase 5` scale |
| **Star systems** | `system.toml`: star + bodies with Kepler elements + gates | Operators, through agents | Inside the `20-50 million km` range | `Phase 4`, sky in `Phase 5` |
| **Galaxy** | Star systems with 3D positions in the Jump Gate registry | Operators claim a slot | One registry entry per system | `Phase 7` |

### How Art Is Made: Code First, Open Models Second

Kit art comes from three sources, in this order: generators written as code, `CC0-1.0` libraries, and open AI models.
Generators run in GenesisSimCore (SDF, noise, shape grammars, wave function collapse, L-systems) or as Blender Python scripts run headless on a pinned Blender version, so a generated asset is a recipe plus a seed that anyone can re-run.
`genesis-assets/generators.toml` lists every generator and model the tools may use, with its code licence, weights licence, restrictions and source link.
Only models whose code and weights are MIT, Apache-2.0, BSD or CC0 may be listed; source-available, non-commercial, research-only and territory-limited models are refused.
A creator may also bring a model made with their own API key through `asset.import`, but only from a provider listed in the register whose terms give the creator full ownership worldwide. (bring your own key)
Every new asset lands in `genesis-assets/staging/`, is made game-ready (remeshing, UVs, LODs, KTX2 textures, glTF validation), and enters the kit only when a person approves its review pull request.
Generated art carries `CC0-1.0` and a provenance record: generator or provider, version, licences, seed and input hash.

| Art Kind | Made By | Lands In |
| :--- | :--- | :--- |
| **Terrain materials** | Material graphs and noise in code, CC0 scans | `Phase 2` |
| **Buildings & props** | Shape-grammar and WFC kits in code; open image-to-3D models for props | `Phase 2` greybox, `Phase 5` full kit |
| **Imported models (bring your own key)** | A creator's own provider, if it grants full ownership; reviewed like every asset | `Phase 3` |
| **Bodies, rigs & animation** | Open parametric body with CC0 assets, open auto-rigging, CC0 animation sets, engine motion matching | `Phase 3` |
| **Clothing** | Sewing-pattern programs, draped and skinned to the shared skeleton | `Phase 3` local, `Phase 7` Vault-signed |
| **Creatures** | SDF bodies on joints; open image-to-3D plus auto-rigging | `Phase 3` |
| **Sky & space** | Seeded starfield and blackbody light in code | `Phase 5` |

### Wearables Travel as Hashes, Not Meshes

The Vault's Appearance record holds body parameters and one wearable content hash per slot.
Meshes are downloaded over the same HTTPS / R2 path as terrain snapshots and checked against the signed hash.
A destination's `genesis.toml` sets its appearance tier; any wearable above it is replaced by its fallback, so the clamp is deterministic.
A planet may design a wearable, but only the Vault grants it, so Golden Rule 5 holds.
Wearables come from a curated catalog first, and submissions open at `Phase 7`.

### Space and the Sky

GenesisSimCore turns a star's temperature into its light colour, so both art styles share one sun.
The sky is a deterministic starfield from the galaxy seed, with real neighbouring systems drawn at their true direction.
Players cross a system by flight (`Phase 4`) and the galaxy through Jump Gates (`Phase 7`), choosing destinations on a galaxy map read from the registry.

<div align="center">
<sub>Engineering Specification v6.2 (29 November 2026), updated with the Galactic Vault amendment, the unrestricted-creation architecture amendment, and the world content amendment (Technical Director decision of 1 December 2026, including planet art files from Phase 6 and wearable submissions at Phase 7), plus the art amendment (Technical Director decision of 1 December 2026). This README is the canonical specification.</sub>
</div>
