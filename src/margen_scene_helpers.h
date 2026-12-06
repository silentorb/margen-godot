#pragma once

#include <margen.h>

#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/vector3.hpp>

/// Scene plumbing for the margen mesh nodes (MargenWorldMesh; MargenRspWorldMesh while it is out of the build).
namespace margen_godot {

/// Margen is right-handed Z-up (+Y north); Godot is right-handed Y-up.
/// Position map (det +1): (x, y, z) -> (x, z, -y). See margen docs/coordinates.md.
godot::Vector3 margen_to_godot(const MargenVec3 &v);

/// `cached` if set, else the node at `path` (or child "MeshInstance3D" when `path` is empty).
godot::MeshInstance3D *resolve_mesh_instance(
		godot::Node3D *owner,
		const godot::NodePath &path,
		godot::MeshInstance3D *cached);

/// Child "Actors" (created on demand) that holds spawned markers.
godot::Node3D *ensure_actors_root(godot::Node3D *owner);
void clear_actors(godot::Node3D *owner);

/// Player spawn markers realized around one player-spawn location (local multiplayer).
constexpr int kPlayerSpawnClusterSize = 4;
/// Distance between neighbouring markers in the cluster (Godot units): they stand on a 2×2
/// grid centred on the location, so a 3 m grid cell holds all four with room for bodies.
constexpr float kPlayerSpawnClusterSpacing = 1.5f;

/// Add `kPlayerSpawnClusterSize` empty Node3D markers in Godot group `player_spawn` under
/// `actors`, centred on `center` (local to `actors`): `PlayerSpawnLocation` (player 1),
/// then `PlayerSpawnLocation2`, `3` and `4`, in that tree order. `scene_owner` (may be null)
/// owns them for editor saving.
void add_player_spawn_cluster(godot::Node3D *actors, const godot::Vector3 &center, godot::Node *scene_owner);

/// Child "WorldCollision" static body with a trimesh of `instance`'s mesh (removed when
/// there is no mesh).
void apply_world_collision(godot::Node3D *owner, godot::MeshInstance3D *instance);
void clear_world_collision(godot::Node3D *owner);

} // namespace margen_godot
