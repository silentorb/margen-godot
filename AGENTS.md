# Agent notes — margen-godot

## Project

**margen-godot** is the Godot **GDExtension** host for [margen](https://github.com/). It converts margen output datasets into Godot entities (meshes, nodes, materials).

- **Do not** put world-generation algorithms here — those live in **margen** (Rust).
- **Do not** put general utilities here — those live in the **mythic-rs** repo (Mythic crates, consumed by margen).

## Current status

`MargenWorldMesh` converts `margen_generate_world_faces` output into an `ArrayMesh` with placeholder `StandardMaterial3D` per used slot, then realizes static trimesh collision (`WorldCollision`) and actor placements, using **`margen_world_faces_bulk`** (contiguous points/uvs) rather than per-point FFI getters. `MargenRspWorldMesh` does the same for skinned RSP floor slabs, walls and ceilings (`margen_generate_rsp_skin`; debug-only switches such as `debug_walls_and_ceilings` go in a separate `MargenRspSkinDebugConfig`), sharing `src/margen_scene_helpers.{h,cpp}` with `MargenWorldMesh`. `MargenRspTargetView` (`Node2D`) draws the target-flow RSP path (`margen_generate_rsp_target`: design input, graph subdivision, separations, distance resolution) one level at a time, colouring each edge by its drawn vs intended direction; it sits beside `MargenRspGraphView`, which draws the current flow. Linux and Windows (clang-cl / cargo-xwin MSVC cross from Linux) debug/release builds are supported.

Diagnostics: stderr/Godot warnings on library init (`margen_godot: library_init …`, `initialized … api=…`); API audit via `./scripts/verify-godot-cpp-api.sh`.

## Relation to other repos

| Repo | Role |
|------|------|
| **margen** | Engine-agnostic world generation (Rust) + **C ABI** (`include/margen.h`) |
| **mythic-rs** | Mythic utility crates margen depends on (must be checked out at `../mythic-rs` to build margen) |
| **margen-godot** | This repo — Godot integration via the C ABI |
| **marloth** | Godot game that loads the extension and hosts debug/integration scenes |

## Build

**Dev container (recommended):** Reopen this repo in [`.devcontainer/`](.devcontainer/) — Rust, Python 3, CMake, Ninja, and `build-essential` live here so marloth/margen images stay lean. The container mounts sibling **`margen`** at `/workspaces/margen`. For Windows natives, prefer Marloth’s **`marloth-win`** service via `./scripts/devcontainer.sh windows-build` from the attached **`marloth`** session (compose-network HTTP agent → cargo-xwin / clang-cl / `windows-msvc`).

```bash
git submodule update --init --recursive   # also runs as postCreateCommand
./scripts/build.sh                        # Linux .so
TARGET=windows ./scripts/build.sh         # Windows .dll (needs cargo-xwin + xwin CRT/SDK)
./scripts/install-to-marloth.sh           # optional: copy natives into marloth addons/
```

Link against **margen-ffi** (`libmargen_ffi` / `margen_ffi.dll`) and include margen’s [`include/margen.h`](../margen/include/margen.h).

## Conventions

- **Line endings:** Unix (LF). See [`.gitattributes`](.gitattributes) and [`.editorconfig`](.editorconfig).
- GDExtension sources remain C++ (godot-cpp); consume margen only through the **C ABI**.
- Algorithm style lives in margen’s [docs/rust-style.md](../margen/docs/rust-style.md).
