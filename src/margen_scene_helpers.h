#pragma once

#include <margen.h>

#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/vector3.hpp>

/// Scene plumbing shared by the margen mesh nodes (MargenWorldMesh, MargenRspWorldMesh).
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

/// Child "WorldCollision" static body with a trimesh of `instance`'s mesh (removed when
/// there is no mesh).
void apply_world_collision(godot::Node3D *owner, godot::MeshInstance3D *instance);
void clear_world_collision(godot::Node3D *owner);

} // namespace margen_godot
