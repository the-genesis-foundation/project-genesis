# Project Genesis: Unrestricted Creation Architecture & Implementation Plan

> Relationship to the canonical spec: `README.md` remains the single canonical engineering specification.
> This document defines the engine-floor philosophy, the atomic primitive surface, and the five engine workstreams.
> Its five workstreams are not a competing roadmap: they land inside the README's gated phases (section 10) and pass the same `BM-01` to `BM-06` benchmarks.
> Reconciliation of the one apparent tension: the README keeps the rule that a planet's structured game mode must fit its resource budget.
> Under the model below, budgets are not hardcoded in the engine; they arrive with the ruleset manifest a host chooses to load, which is exactly how a budgeted mode stays enforceable while unrestricted creation stays cap-free.

An open, planet-scale simulation and creation engine built on **unrestricted C++ physics and spatial primitives**, **sandboxed Luau scripting**, and **universal Model Context Protocol (MCP) + CLI support** for any AI coding agent.

Project Genesis imposes **zero arbitrary templates** on what creators or coding agents can build.
Sculpt custom planets with non-standard gravity and atmospheres, engineer vehicles, contraptions, or megastructures from raw physical matter and 6-DOF constraints, and optionally layer ruleset budgets on top for structured gameplay modes.

---

## 1. Design Philosophy & Core Upgrades

### 1.1 Crash-Proof Engine Floor, Optional Game Rulesets

* **Freedom by Default (`sandbox_unrestricted`):** Creative building, planet generation, and world-scale contraptions run with **zero artificial stat caps or mandatory point budgets**.
* **Engine Stability Clamps (Layer 0, always active):** C++ enforces mathematical crash immunity rather than gameplay limits: IEEE-754 `NaN`/infinity sanitizers, dynamic collision sub-stepping (preventing tunneling without artificial low-speed caps), octree/clipmap LOD streaming, memory pool bounds, and cooperative coroutine time-slicing.
* **Pluggable Ruleset Manifests (Layer 1, opt-in):** Multiplayer hosts or game modes can load JSON/Luau rulesets (`sandbox_unrestricted.json`, `survival_flux.json`, `competitive_pvp.json`) when they want resource, power, heat, or mass budgets, without altering the core engine.
* **Runtime Flux & Capacitor Metering (when rulesets are active):** Instead of relying solely on pre-spawn static config tables (which miss procedural Luau loops, dynamic thrusters, and runtime raycasts), active rulesets meter real-time resource pools in C++ as forces, raycasts, and projectiles execute.

### 1.2 Unrestricted Planet & Universe Creation

Worlds operate in a **64-bit floating-origin coordinate space** (`double` world coordinates with local `float` physics islands) so planets, moons, and orbital spaces can span vast scales without floating-point jitter:

* **Hybrid SDF & Chunked Octree Voxels:** Construct spherical planets, ringworlds, torus worlds, hollow shells, asteroid fields, caves, and overhangs using composable Signed Distance Fields (SDFs) and SIMD/GPU noise graphs (`fbm`, `voronoi`, `ridged`, `union`, `subtract`, `smooth_blend`), paired with dynamic collision-mesh regeneration during terraforming.
* **Arbitrary Vector Gravity & Orbital Mechanics:** Gravity is a programmable 3D vector field rather than a hardcoded `-9.81 Y` constant, supporting spherical point-mass gravity, multi-body orbital rails, ringworld/cylindrical gravity, or localized gravity anomalies.
* **Programmable Atmospheres, Fluids & Biomes:** Define atmospheric density/pressure curves, thermal layers, wind fields, volumetric oceans, viscosity, and buoyancy, directly driving aerodynamic lift, drag, reentry heating, and sound propagation.

### 1.3 Freely Composable Atomic Primitives

Rather than locking creators into rigid "car" or "weapon" presets, `GenesisSimCore` provides atomic physical, spatial, sensor, signal, and visual/audio building blocks that compose freely:

| Primitive Domain | Raw C++ Capabilities | Example Creations (Luau / Agent-Built) |
| :--- | :--- | :--- |
| **Planet & Spatial** | 64-bit floating origin, SDF/voxel volumes, 3D vector gravity fields, atmosphere & fluid volumes | Exoplanets, hollow worlds, ringworlds, cave networks, dynamic terraforming rigs |
| **Matter & Geometry** | Procedural meshes, SDF solids, custom density, friction, restitution, fracture thresholds | Custom hulls, deformable tires, breakable structures, ultralight frames |
| **Constraints & Forces** | 6-DOF joints, servos, springs, directional force/impulse emitters, aero/hydrofoil surfaces | Walking mechs, VTOLs, orbital tethers, multi-stage rockets, active suspension |
| **Sensors & Signal I/O** | Raycasts, proximity/radar sweeps, IMUs, barometers, stress sensors, virtual CAN/signal buses | Autonomous rovers, fly-by-wire avionics, radar arrays, multi-script modular craft |
| **Visuals & Audio** | Programmable shaders/materials, particle emitters, dynamic lights, procedural synth/granular audio | Atmospheric scattering, thruster plumes, exhaust backfires, reactive HUDs |

### 1.4 Pooled Capability-Based Luau Runtime

* **Shared-State Sandboxed Threads:** Luau runs via `luaL_sandbox` and `luaL_sandboxthread` using frozen globals, shared read-only prototypes, a custom C++ slab allocator, and lightweight per-entity coroutines, avoiding the heavy memory/cache overhead of allocating a full `lua_State` per weapon or vehicle.
* **Hardware-Driven Capabilities:** Scripts have zero global world access.
  An entity's Luau environment receives capability handles based on wired physical components (thrusters, sensors, signal buses).
  If a component is detached or destroyed, its capability cleanly degrades.
* **Cooperative Time-Slicing & Circuit Breakers:** Heavy planetary generation or complex control loops can yield cooperatively across ticks, while runaway loops trip per-subsystem circuit breakers with clear telemetry instead of freezing the simulation.
* **Server-Authoritative Physics + Client Prediction:** Gameplay-critical forces execute on fixed server ticks (with `-O2` compiled Luau bytecode and compact state replication), while cosmetic VFX/audio and predicted inputs run smoothly on clients.

The security guardrails of the script cage (frozen globals, safe ID handles, deferred command queue) stay exactly as specified in README section 7; this plan adds the pooling, capability, and circuit-breaker layer on top of that foundation.

### 1.5 Universal Coding-Agent Compatibility (`genesis-mcp` + `genesis-cli`)

Project Genesis is designed to work seamlessly with **any AI coding agent or developer harness**, both at engine-development time and world/primitive-creation time:

* **MCP-Native Agents** (Claude Code, OpenAI Codex CLI, Cursor, Windsurf, Cline, Roo Code, OpenCode, Zed, custom MCP clients): Connect via standard JSON-RPC 2.0 over **`stdio`** (local CLI/IDE harnesses) or **Streamable HTTP / SSE** (remote/cloud agents or multi-agent swarms).
* **Shell / Terminal Agents** (Aider, SWE-agent, Devin, custom bash/Python loops): Use `genesis-cli --json`, which provides **1:1 parity** with every MCP tool and returns structured JSON.
* **Zero-Hallucination Self-Discovery:** Exposes auto-generated `.d.luau` type definitions, JSON Schemas for planet/primitive specs, and `AGENTS.md` workspace instructions so agents can inspect APIs, validate Luau types, step headless or live simulations, and read telemetry without guessing.

---

## 2. Implementation Plan (Five Engine Workstreams)

### Workstream 1: Crash-Immune C++ Foundation & Ruleset Layer

1. **Layer 0 Stability Clamps:** Implement `NaN`/`Inf` sanitizers, dynamic collision sub-stepping, octree LOD streaming, and pool allocators in C++ without hardcoding gameplay stat caps.
2. **Layer 1 Ruleset Manifests:** Default to `sandbox_unrestricted.json` and support optional ruleset manifests (`survival_flux.json`, `competitive_pvp.json`) with runtime flux/capacitor metering when enabled.

Mapping into the canonical roadmap: the Layer 0 clamps are part of `GenesisSimCore` from Phase 0 onward; the ruleset loader lands with the Phase 3 toolchain release.

### Workstream 2: Planet & World-Gen Engine

1. **SIMD/GPU SDF & Noise Evaluator:** Build composable noise and SDF operations (`fbm`, `voronoi`, `ridged`, boolean blending, and dynamic voxel/SDF editing with dirty-chunk collision rebuilds).
2. **64-Bit Floating-Origin & Vector Gravity:** Implement 64-bit world coordinates, local physics islands, custom 3D gravity fields/orbital rails, and atmosphere/fluid simulation volumes.

Mapping into the canonical roadmap: extends Phase 2 (editable voxel planet) and Phase 4 (orbital rails); the SDF evaluator is the general form of the Phase 2 terrain stack.

### Workstream 3: Open Atomic Primitive ECS & Pooled Luau Sandbox

1. **Composable ECS Primitives:** Unify terrain/bodies, 6-DOF joints, force/aero applicators, sensors, virtual signal buses, and VFX/audio emitters under a data-oriented ECS.
2. **Pooled Luau Coroutines & Netcode:** Integrate `luaL_sandbox` with pooled slab allocators, capability handles, cooperative time-slicing/circuit breakers, and server-authoritative fixed-tick execution with client prediction.

Mapping into the canonical roadmap: the ECS unification lands alongside Phases 2-4 inside `GenesisSimCore`; the pooled Luau runtime hardens the Phase 3 script cage before the `v0.1` release gate.

### Workstream 4: Universal `genesis-mcp` & `genesis-cli` Tooling

1. **Dual-Transport MCP + CLI Parity:** Ship `genesis-mcp` (`stdio` + Streamable HTTP) and `genesis-cli --json` covering:
   * `schema.inspect` / `luau.typecheck` (serves `.d.luau` definitions, JSON schemas, and static typechecking)
   * `world.create_planet` / `world.edit_sdf` / `world.set_gravity_field` / `world.set_atmosphere`
   * `primitive.compose` / `primitive.wire_bus` / `primitive.attach_script`
   * `sim.step` / `sim.raycast_inspect` / `sim.telemetry_snapshot`
2. **Agent Bootstrap Files:** Provide root `AGENTS.md`, `.mcp.json`, and JSON-RPC/CLI specs so any coding agent can immediately discover and execute workflows.

Mapping into the canonical roadmap: this is the Phase 3 `v0.1` toolchain scope, already described in README section 8 (`terrain_survey`, `district_layout_solve`, `validate_planet`); the tool list above extends that set with schema inspection and primitive composition once the ECS exists.

### Workstream 5: World Content Pipeline

Prefab and wearable manifests, terrain palettes, avatar base, archetypes, `system.toml`, plus the `asset.*`, `avatar.*`, `system.*` and `galaxy.*` tools.

Mapping into the canonical roadmap: Phases 2-7 as README section 12 lists; no phase moves.

---

## 3. Quickstart & Repository Integration

### 3.1 Connect Any MCP Agent (`.mcp.json`, ships with the Phase 3 toolchain)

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

For remote/cloud or multi-agent setups, run `./bin/genesis-mcp --http 127.0.0.1:7890 --ruleset sandbox_unrestricted`.

### 3.2 Use `genesis-cli` From Any Shell or Terminal Agent

```bash
./bin/genesis-cli schema list --json
./bin/genesis-cli world create-planet --spec ./planets/custom_world.json --json
./bin/genesis-cli primitive compose --spec ./blueprints/craft.json --json
./bin/genesis-cli sim step --ticks 600 --telemetry ./out/telemetry.json
```
