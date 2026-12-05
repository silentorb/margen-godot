#include "margen_rsp_world_mesh.h"

#include "margen_scene_helpers.h"

#include <margen.h>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <cfloat>
#include <cstdint>

using namespace godot;
using namespace margen_godot;

namespace {

struct SurfaceArrays {
	PackedVector3Array vertices;
	PackedVector3Array normals;
	PackedInt32Array indices;
};

Ref<StandardMaterial3D> flat_material(const Color &color) {
	Ref<StandardMaterial3D> material;
	material.instantiate();
	material->set_albedo(color);
	material->set_roughness(0.9f);
	return material;
}

void add_surface(Ref<ArrayMesh> &mesh, const SurfaceArrays &surface, const Color &color) {
	if (surface.vertices.is_empty()) {
		return;
	}
	Array arrays;
	arrays.resize(Mesh::ARRAY_MAX);
	arrays[Mesh::ARRAY_VERTEX] = surface.vertices;
	arrays[Mesh::ARRAY_NORMAL] = surface.normals;
	arrays[Mesh::ARRAY_INDEX] = surface.indices;
	mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays);
	mesh->surface_set_material(mesh->get_surface_count() - 1, flat_material(color));
}

} // namespace

void MargenRspWorldMesh::_bind_methods() {
	ClassDB::bind_method(D_METHOD("generate"), &MargenRspWorldMesh::generate);
	ClassDB::bind_method(D_METHOD("clear_mesh"), &MargenRspWorldMesh::clear_mesh);
	ClassDB::bind_method(D_METHOD("set_seed", "seed"), &MargenRspWorldMesh::set_seed);
	ClassDB::bind_method(D_METHOD("get_seed"), &MargenRspWorldMesh::get_seed);
	ClassDB::bind_method(D_METHOD("set_subdivisions", "subdivisions"), &MargenRspWorldMesh::set_subdivisions);
	ClassDB::bind_method(D_METHOD("get_subdivisions"), &MargenRspWorldMesh::get_subdivisions);
	ClassDB::bind_method(D_METHOD("set_loop_weight", "loop_weight"), &MargenRspWorldMesh::set_loop_weight);
	ClassDB::bind_method(D_METHOD("get_loop_weight"), &MargenRspWorldMesh::get_loop_weight);
	ClassDB::bind_method(D_METHOD("set_pathway_width", "pathway_width"), &MargenRspWorldMesh::set_pathway_width);
	ClassDB::bind_method(D_METHOD("get_pathway_width"), &MargenRspWorldMesh::get_pathway_width);
	ClassDB::bind_method(D_METHOD("set_floor_thickness", "floor_thickness"), &MargenRspWorldMesh::set_floor_thickness);
	ClassDB::bind_method(D_METHOD("get_floor_thickness"), &MargenRspWorldMesh::get_floor_thickness);
	ClassDB::bind_method(D_METHOD("set_room_sides", "room_sides"), &MargenRspWorldMesh::set_room_sides);
	ClassDB::bind_method(D_METHOD("get_room_sides"), &MargenRspWorldMesh::get_room_sides);
	ClassDB::bind_method(D_METHOD("set_room_radius_min", "room_radius_min"), &MargenRspWorldMesh::set_room_radius_min);
	ClassDB::bind_method(D_METHOD("get_room_radius_min"), &MargenRspWorldMesh::get_room_radius_min);
	ClassDB::bind_method(D_METHOD("set_room_radius_max", "room_radius_max"), &MargenRspWorldMesh::set_room_radius_max);
	ClassDB::bind_method(D_METHOD("get_room_radius_max"), &MargenRspWorldMesh::get_room_radius_max);
	ClassDB::bind_method(D_METHOD("set_composite_threshold", "composite_threshold"), &MargenRspWorldMesh::set_composite_threshold);
	ClassDB::bind_method(D_METHOD("get_composite_threshold"), &MargenRspWorldMesh::get_composite_threshold);
	ClassDB::bind_method(D_METHOD("set_composite_width_ratio", "composite_width_ratio"), &MargenRspWorldMesh::set_composite_width_ratio);
	ClassDB::bind_method(D_METHOD("get_composite_width_ratio"), &MargenRspWorldMesh::get_composite_width_ratio);
	ClassDB::bind_method(D_METHOD("set_ceiling_height", "ceiling_height"), &MargenRspWorldMesh::set_ceiling_height);
	ClassDB::bind_method(D_METHOD("get_ceiling_height"), &MargenRspWorldMesh::get_ceiling_height);
	ClassDB::bind_method(D_METHOD("set_unit_scale", "unit_scale"), &MargenRspWorldMesh::set_unit_scale);
	ClassDB::bind_method(D_METHOD("get_unit_scale"), &MargenRspWorldMesh::get_unit_scale);
	ClassDB::bind_method(D_METHOD("set_auto_generate", "auto_generate"), &MargenRspWorldMesh::set_auto_generate);
	ClassDB::bind_method(D_METHOD("get_auto_generate"), &MargenRspWorldMesh::get_auto_generate);
	ClassDB::bind_method(D_METHOD("set_mesh_instance_path", "mesh_instance_path"), &MargenRspWorldMesh::set_mesh_instance_path);
	ClassDB::bind_method(D_METHOD("get_mesh_instance_path"), &MargenRspWorldMesh::get_mesh_instance_path);
	ClassDB::bind_method(D_METHOD("set_debug_walls_and_ceilings", "enabled"), &MargenRspWorldMesh::set_debug_walls_and_ceilings);
	ClassDB::bind_method(D_METHOD("get_debug_walls_and_ceilings"), &MargenRspWorldMesh::get_debug_walls_and_ceilings);

	ADD_PROPERTY(PropertyInfo(Variant::INT, "seed"), "set_seed", "get_seed");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "subdivisions", PROPERTY_HINT_RANGE, "0,8,1"), "set_subdivisions", "get_subdivisions");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "loop_weight", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_loop_weight", "get_loop_weight");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "pathway_width", PROPERTY_HINT_RANGE, "1,120,0.5,or_greater"), "set_pathway_width", "get_pathway_width");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "floor_thickness", PROPERTY_HINT_RANGE, "0.5,60,0.5,or_greater"), "set_floor_thickness", "get_floor_thickness");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "room_sides", PROPERTY_HINT_RANGE, "3,32,1,or_greater"), "set_room_sides", "get_room_sides");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "room_radius_min", PROPERTY_HINT_RANGE, "1,240,0.5,or_greater"), "set_room_radius_min", "get_room_radius_min");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "room_radius_max", PROPERTY_HINT_RANGE, "1,240,0.5,or_greater"), "set_room_radius_max", "get_room_radius_max");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "composite_threshold", PROPERTY_HINT_RANGE, "-1,240,0.5,or_greater"), "set_composite_threshold", "get_composite_threshold");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "composite_width_ratio", PROPERTY_HINT_RANGE, "0.01,0.866,0.01"), "set_composite_width_ratio", "get_composite_width_ratio");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "ceiling_height", PROPERTY_HINT_RANGE, "1,240,0.5,or_greater"), "set_ceiling_height", "get_ceiling_height");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "unit_scale", PROPERTY_HINT_RANGE, "0.001,1,0.001,or_greater"), "set_unit_scale", "get_unit_scale");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "auto_generate"), "set_auto_generate", "get_auto_generate");
	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "mesh_instance_path"), "set_mesh_instance_path", "get_mesh_instance_path");

	// Debug-only switches, separate from the generation settings above.
	ADD_GROUP("Debug", "debug_");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "debug_walls_and_ceilings"), "set_debug_walls_and_ceilings", "get_debug_walls_and_ceilings");
}

MargenRspWorldMesh::MargenRspWorldMesh() = default;

void MargenRspWorldMesh::_ready() {
	if (auto_generate) {
		generate();
	}
}

void MargenRspWorldMesh::_notification(int p_what) {
	if (p_what == NOTIFICATION_EXIT_TREE && regen_timer != nullptr) {
		regen_timer->stop();
	}
}

void MargenRspWorldMesh::ensure_regen_timer() {
	if (regen_timer != nullptr) {
		return;
	}
	regen_timer = memnew(Timer);
	regen_timer->set_name("RegenDebounceTimer");
	regen_timer->set_one_shot(true);
	regen_timer->set_wait_time(REGEN_DEBOUNCE_SEC);
	regen_timer->set_process_mode(PROCESS_MODE_ALWAYS);
	add_child(regen_timer, false, INTERNAL_MODE_FRONT);
	regen_timer->connect("timeout", callable_mp(this, &MargenRspWorldMesh::_on_regen_debounce_timeout));
}

void MargenRspWorldMesh::schedule_regenerate() {
	if (!is_node_ready()) {
		return;
	}
	ensure_regen_timer();
	regen_timer->start(REGEN_DEBOUNCE_SEC);
}

void MargenRspWorldMesh::_on_regen_debounce_timeout() {
	if (is_inside_tree()) {
		generate();
	}
}

void MargenRspWorldMesh::set_seed(int p_seed) {
	if (seed == p_seed) {
		return;
	}
	seed = p_seed;
	schedule_regenerate();
}

int MargenRspWorldMesh::get_seed() const {
	return seed;
}

void MargenRspWorldMesh::set_subdivisions(int p_subdivisions) {
	const int clamped = p_subdivisions < 0 ? 0 : p_subdivisions;
	if (subdivisions == clamped) {
		return;
	}
	subdivisions = clamped;
	schedule_regenerate();
}

int MargenRspWorldMesh::get_subdivisions() const {
	return subdivisions;
}

void MargenRspWorldMesh::set_loop_weight(float p_loop_weight) {
	const float clamped = Math::clamp(p_loop_weight, 0.0f, 1.0f);
	if (loop_weight == clamped) {
		return;
	}
	loop_weight = clamped;
	schedule_regenerate();
}

float MargenRspWorldMesh::get_loop_weight() const {
	return loop_weight;
}

void MargenRspWorldMesh::set_pathway_width(float p_pathway_width) {
	if (pathway_width == p_pathway_width) {
		return;
	}
	pathway_width = p_pathway_width;
	schedule_regenerate();
}

float MargenRspWorldMesh::get_pathway_width() const {
	return pathway_width;
}

void MargenRspWorldMesh::set_floor_thickness(float p_floor_thickness) {
	if (floor_thickness == p_floor_thickness) {
		return;
	}
	floor_thickness = p_floor_thickness;
	schedule_regenerate();
}

float MargenRspWorldMesh::get_floor_thickness() const {
	return floor_thickness;
}

void MargenRspWorldMesh::set_room_sides(int p_room_sides) {
	const int clamped = p_room_sides < 3 ? 3 : p_room_sides;
	if (room_sides == clamped) {
		return;
	}
	room_sides = clamped;
	schedule_regenerate();
}

int MargenRspWorldMesh::get_room_sides() const {
	return room_sides;
}

void MargenRspWorldMesh::set_room_radius_min(float p_room_radius_min) {
	if (room_radius_min == p_room_radius_min || !(p_room_radius_min > 0.0f)) {
		return;
	}
	room_radius_min = p_room_radius_min;
	schedule_regenerate();
}

float MargenRspWorldMesh::get_room_radius_min() const {
	return room_radius_min;
}

void MargenRspWorldMesh::set_room_radius_max(float p_room_radius_max) {
	if (room_radius_max == p_room_radius_max || !(p_room_radius_max > 0.0f)) {
		return;
	}
	room_radius_max = p_room_radius_max;
	schedule_regenerate();
}

float MargenRspWorldMesh::get_room_radius_max() const {
	return room_radius_max;
}

void MargenRspWorldMesh::set_composite_threshold(float p_composite_threshold) {
	if (composite_threshold == p_composite_threshold) {
		return;
	}
	composite_threshold = p_composite_threshold;
	schedule_regenerate();
}

float MargenRspWorldMesh::get_composite_threshold() const {
	return composite_threshold;
}

void MargenRspWorldMesh::set_composite_width_ratio(float p_composite_width_ratio) {
	const float clamped = Math::clamp(p_composite_width_ratio, 0.01f, 0.866f);
	if (composite_width_ratio == clamped) {
		return;
	}
	composite_width_ratio = clamped;
	schedule_regenerate();
}

float MargenRspWorldMesh::get_composite_width_ratio() const {
	return composite_width_ratio;
}

void MargenRspWorldMesh::set_ceiling_height(float p_ceiling_height) {
	if (ceiling_height == p_ceiling_height || !(p_ceiling_height > 0.0f)) {
		return;
	}
	ceiling_height = p_ceiling_height;
	schedule_regenerate();
}

float MargenRspWorldMesh::get_ceiling_height() const {
	return ceiling_height;
}

void MargenRspWorldMesh::set_unit_scale(float p_unit_scale) {
	if (unit_scale == p_unit_scale || !(p_unit_scale > 0.0f)) {
		return;
	}
	unit_scale = p_unit_scale;
	schedule_regenerate();
}

float MargenRspWorldMesh::get_unit_scale() const {
	return unit_scale;
}

void MargenRspWorldMesh::set_auto_generate(bool p_auto_generate) {
	auto_generate = p_auto_generate;
}

bool MargenRspWorldMesh::get_auto_generate() const {
	return auto_generate;
}

void MargenRspWorldMesh::set_mesh_instance_path(const NodePath &p_path) {
	mesh_instance_path = p_path;
	mesh_instance = nullptr;
}

NodePath MargenRspWorldMesh::get_mesh_instance_path() const {
	return mesh_instance_path;
}

void MargenRspWorldMesh::set_debug_walls_and_ceilings(bool p_enabled) {
	if (debug.walls_and_ceilings == p_enabled) {
		return;
	}
	debug.walls_and_ceilings = p_enabled;
	schedule_regenerate();
}

bool MargenRspWorldMesh::get_debug_walls_and_ceilings() const {
	return debug.walls_and_ceilings;
}

MargenRspSkinConfig MargenRspWorldMesh::skin_config() const {
	MargenRspSkinConfig config{};
	config.pathway_width = pathway_width;
	config.floor_thickness = floor_thickness;
	config.ceiling_height = ceiling_height;
	config.target_sides = room_sides;
	config.room_radius_min = room_radius_min;
	config.room_radius_max = room_radius_max;
	// The ABI reads 0 as "default"; this node uses any value <= 0 to mean "never merge".
	config.composite_threshold = composite_threshold > 0.0f ? composite_threshold : -1.0f;
	config.composite_width_ratio = composite_width_ratio;
	// Zero fields fall back to margen defaults (scaled from pathway_width).
	return config;
}

MargenRspSkinDebugConfig MargenRspWorldMesh::debug_config() const {
	MargenRspSkinDebugConfig config{};
	config.omit_walls_and_ceilings = debug.walls_and_ceilings ? 0 : 1;
	return config;
}

void MargenRspWorldMesh::clear_mesh() {
	MeshInstance3D *instance = resolve_mesh_instance(this, mesh_instance_path, mesh_instance);
	if (instance != nullptr) {
		instance->set_mesh(Ref<ArrayMesh>());
	}
	clear_world_collision(this);
	clear_actors(this);
}

void MargenRspWorldMesh::generate() {
	const MargenRspSkinConfig config = skin_config();
	const MargenRspSkinDebugConfig debug_settings = debug_config();

	MargenRspSkin *handle = nullptr;
	if (margen_generate_rsp_skin(seed, subdivisions, loop_weight, &config, &debug_settings, &handle) != MARGEN_OK
			|| handle == nullptr) {
		const char *err = margen_last_error();
		UtilityFunctions::push_error(
				"MargenRspWorldMesh: margen_generate_rsp_skin failed: ",
				err != nullptr ? String(err) : String("unknown error"));
		clear_mesh();
		return;
	}

	const MargenVec3 *positions = nullptr;
	const MargenVec3 *normals = nullptr;
	size_t vertex_count = 0;
	const uint32_t *indices = nullptr;
	size_t index_count = 0;
	const MargenRspSkinPiece *pieces = nullptr;
	size_t piece_count = 0;
	const uint32_t *room_nodes = nullptr;
	const MargenVec2 *room_centers = nullptr;
	const float *room_radii = nullptr;
	size_t room_count = 0;
	if (margen_rsp_skin_mesh(handle, &positions, &normals, &vertex_count, &indices, &index_count, &pieces, &piece_count) != MARGEN_OK
			|| margen_rsp_skin_rooms(handle, &room_nodes, &room_centers, &room_radii, &room_count) != MARGEN_OK) {
		UtilityFunctions::push_error(
				"MargenRspWorldMesh: reading skin failed: ",
				margen_last_error() != nullptr ? String(margen_last_error()) : String("unknown"));
		margen_rsp_skin_free(handle);
		clear_mesh();
		return;
	}

	// Centre the XZ bounds on this node.
	float min_x = FLT_MAX;
	float max_x = -FLT_MAX;
	float min_z = FLT_MAX;
	float max_z = -FLT_MAX;
	for (size_t i = 0; i < vertex_count; ++i) {
		const Vector3 p = margen_to_godot(positions[i]) * unit_scale;
		min_x = Math::min(min_x, p.x);
		max_x = Math::max(max_x, p.x);
		min_z = Math::min(min_z, p.z);
		max_z = Math::max(max_z, p.z);
	}
	const Vector3 offset = vertex_count > 0
			? Vector3(-0.5f * (min_x + max_x), 0.0f, -0.5f * (min_z + max_z))
			: Vector3();

	SurfaceArrays rooms;
	SurfaceArrays pathways;
	SurfaceArrays walls;
	SurfaceArrays ceilings;
	size_t floor_piece_count = 0;
	size_t room_floor_count = 0;
	for (size_t piece_index = 0; piece_index < piece_count; ++piece_index) {
		const MargenRspSkinPiece &piece = pieces[piece_index];
		SurfaceArrays *target = nullptr;
		switch (piece.surface) {
			case MARGEN_RSP_SURFACE_FLOOR:
				// Necks join the rooms of a composite, so they are drawn as room floor.
				target = piece.kind == MARGEN_RSP_PIECE_PATHWAY ? &pathways : &rooms;
				++floor_piece_count;
				if (piece.kind == MARGEN_RSP_PIECE_ROOM) {
					++room_floor_count;
				}
				break;
			case MARGEN_RSP_SURFACE_WALL:
				target = &walls;
				break;
			case MARGEN_RSP_SURFACE_CEILING:
				target = &ceilings;
				break;
			default:
				UtilityFunctions::push_warning("MargenRspWorldMesh: unknown piece surface ", static_cast<int64_t>(piece.surface));
				continue;
		}
		SurfaceArrays &surface = *target;
		const size_t end = static_cast<size_t>(piece.index_begin) + piece.index_count;
		if (end > index_count) {
			UtilityFunctions::push_warning("MargenRspWorldMesh: piece index range out of bounds");
			continue;
		}
		// Margen triangles are counter-clockwise from outside; Godot front faces are
		// clockwise, so each triangle is emitted as (a, c, b).
		for (size_t tri = piece.index_begin; tri + 2 < end; tri += 3) {
			const uint32_t corners[3] = { indices[tri], indices[tri + 2], indices[tri + 1] };
			if (corners[0] >= vertex_count || corners[1] >= vertex_count || corners[2] >= vertex_count) {
				continue;
			}
			for (uint32_t corner : corners) {
				surface.indices.push_back(static_cast<int32_t>(surface.vertices.size()));
				surface.vertices.push_back(margen_to_godot(positions[corner]) * unit_scale + offset);
				surface.normals.push_back(margen_to_godot(normals[corner]));
			}
		}
	}

	// Spawn above the room with the lowest node id (rooms are sorted by node id).
	bool has_spawn = room_count > 0;
	Vector3 spawn_position;
	if (has_spawn) {
		const MargenVec3 center{ room_centers[0].x, room_centers[0].y, 0.0f };
		constexpr float spawn_lift_godot_y = 0.1f;
		spawn_position = margen_to_godot(center) * unit_scale + offset + Vector3(0.0f, spawn_lift_godot_y, 0.0f);
	}
	const float skin_scale = margen_rsp_skin_scale(handle);
	const uint32_t composite_count = margen_rsp_skin_composite_count(handle);
	margen_rsp_skin_free(handle);

	Ref<ArrayMesh> mesh;
	mesh.instantiate();
	add_surface(mesh, rooms, Color(0.62f, 0.58f, 0.52f));
	add_surface(mesh, pathways, Color(0.42f, 0.5f, 0.58f));
	add_surface(mesh, walls, Color(0.5f, 0.47f, 0.44f));
	add_surface(mesh, ceilings, Color(0.36f, 0.34f, 0.33f));

	MeshInstance3D *instance = resolve_mesh_instance(this, mesh_instance_path, mesh_instance);
	if (instance == nullptr) {
		instance = memnew(MeshInstance3D);
		instance->set_name("MeshInstance3D");
		add_child(instance);
		if (is_inside_tree()) {
			instance->set_owner(get_owner());
		}
	}
	mesh_instance = instance;
	instance->set_mesh(mesh);
	apply_world_collision(this, instance);

	clear_actors(this);
	if (has_spawn) {
		Node3D *actors = ensure_actors_root(this);
		add_player_spawn_cluster(actors, spawn_position, is_inside_tree() ? get_owner() : nullptr);
	}

	UtilityFunctions::print_verbose(
			"MargenRspWorldMesh: ", static_cast<int64_t>(room_count), " rooms, ",
			static_cast<int64_t>(composite_count), " composites, ",
			static_cast<int64_t>(floor_piece_count - room_floor_count), " half-pathways/necks, skin scale ", skin_scale);
}
