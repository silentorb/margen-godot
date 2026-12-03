#include "margen_scene_helpers.h"

#include <godot_cpp/classes/collision_shape3d.hpp>
#include <godot_cpp/classes/concave_polygon_shape3d.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/static_body3d.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

namespace margen_godot {

Vector3 margen_to_godot(const MargenVec3 &v) {
	return Vector3(v.x, v.z, -v.y);
}

MeshInstance3D *resolve_mesh_instance(Node3D *owner, const NodePath &path, MeshInstance3D *cached) {
	if (cached != nullptr) {
		return cached;
	}
	if (path.is_empty()) {
		return Object::cast_to<MeshInstance3D>(owner->get_node_or_null("MeshInstance3D"));
	}
	return Object::cast_to<MeshInstance3D>(owner->get_node_or_null(path));
}

Node3D *ensure_actors_root(Node3D *owner) {
	if (Node3D *existing = Object::cast_to<Node3D>(owner->get_node_or_null("Actors"))) {
		return existing;
	}
	Node3D *actors = memnew(Node3D);
	actors->set_name("Actors");
	owner->add_child(actors);
	if (owner->is_inside_tree()) {
		actors->set_owner(owner->get_owner());
	}
	return actors;
}

void clear_actors(Node3D *owner) {
	Node3D *actors = Object::cast_to<Node3D>(owner->get_node_or_null("Actors"));
	if (actors == nullptr) {
		return;
	}
	while (actors->get_child_count() > 0) {
		Node *child = actors->get_child(0);
		actors->remove_child(child);
		child->queue_free();
	}
}

void add_player_spawn_cluster(Node3D *actors, const Vector3 &center, Node *scene_owner) {
	const float half = kPlayerSpawnClusterSpacing * 0.5f;
	const Vector3 offsets[kPlayerSpawnClusterSize] = {
		Vector3(-half, 0.0f, -half),
		Vector3(half, 0.0f, -half),
		Vector3(-half, 0.0f, half),
		Vector3(half, 0.0f, half),
	};
	for (int i = 0; i < kPlayerSpawnClusterSize; i++) {
		Node3D *spawn = memnew(Node3D);
		spawn->set_name(i == 0 ? String("PlayerSpawnLocation") : String("PlayerSpawnLocation") + String::num_int64(i + 1));
		spawn->add_to_group("player_spawn");
		spawn->set_position(center + offsets[i]);
		actors->add_child(spawn);
		if (scene_owner != nullptr) {
			spawn->set_owner(scene_owner);
		}
	}
}

void clear_world_collision(Node3D *owner) {
	StaticBody3D *body = Object::cast_to<StaticBody3D>(owner->get_node_or_null("WorldCollision"));
	if (body == nullptr) {
		return;
	}
	owner->remove_child(body);
	body->queue_free();
}

void apply_world_collision(Node3D *owner, MeshInstance3D *instance) {
	Ref<Mesh> mesh;
	if (instance != nullptr) {
		mesh = instance->get_mesh();
	}
	if (mesh.is_null()) {
		clear_world_collision(owner);
		return;
	}

	Ref<ConcavePolygonShape3D> trimesh = mesh->create_trimesh_shape();
	if (trimesh.is_null()) {
		UtilityFunctions::push_warning("margen_godot: create_trimesh_shape returned null");
		clear_world_collision(owner);
		return;
	}

	StaticBody3D *body = Object::cast_to<StaticBody3D>(owner->get_node_or_null("WorldCollision"));
	if (body == nullptr) {
		body = memnew(StaticBody3D);
		body->set_name("WorldCollision");
		owner->add_child(body);
		if (owner->is_inside_tree()) {
			body->set_owner(owner->get_owner());
		}
	}

	CollisionShape3D *shape_node =
			Object::cast_to<CollisionShape3D>(body->get_node_or_null("CollisionShape3D"));
	if (shape_node == nullptr) {
		shape_node = memnew(CollisionShape3D);
		shape_node->set_name("CollisionShape3D");
		// Hide the trimesh debug gizmo by default — it coincides with the render mesh and z-fights.
		// Physics still works; toggle Visible on CollisionShape3D in the editor when inspecting collision.
		shape_node->set_visible(false);
		body->add_child(shape_node);
		if (owner->is_inside_tree()) {
			shape_node->set_owner(owner->get_owner());
		}
	}

	shape_node->set_shape(trimesh);
}

} // namespace margen_godot
