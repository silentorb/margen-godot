#pragma once

#include <margen.h>

#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/timer.hpp>
#include <godot_cpp/core/class_db.hpp>

namespace godot {

/// Skinned RSP world: floor slabs for rooms (nodes) and pathways (constraints) from
/// `margen_generate_rsp_skin`, enclosed by inward-facing walls and ceilings
/// (`ceiling_height` above the floor), with trimesh collision and a player spawn marker.
///
/// Room radii are rolled in `[room_radius_min, room_radius_max]`. Connected rooms within
/// `composite_threshold` merge into one composite room; its necks are drawn as room floor.
///
/// Skin parameters are in margen layout units; `unit_scale` maps layout units to metres.
/// The mesh is centred on this node in XZ so a fixed camera frames any seed.
///
/// Debug-only switches live in `debug` (inspector group "Debug", properties `debug_*`) and
/// reach margen as a separate `MargenRspSkinDebugConfig`, never mixed into the generation
/// settings.
class MargenRspWorldMesh : public Node3D {
	GDCLASS(MargenRspWorldMesh, Node3D);

	static constexpr double REGEN_DEBOUNCE_SEC = 0.3;

	int seed = 0;
	int subdivisions = 3;
	/// TernaryClosed share of each per-level form pool in [0, 1] (default 2/3).
	float loop_weight = 2.0f / 3.0f;
	float pathway_width = 24.0f;
	float floor_thickness = 6.0f;
	int room_sides = 6;
	float room_radius_min = 18.0f;
	float room_radius_max = 42.0f;
	/// Negative disables merging (the ABI treats 0 as "default").
	float composite_threshold = 30.0f;
	float composite_width_ratio = 0.85f;
	float ceiling_height = 36.0f;
	float unit_scale = 1.0f / 12.0f;
	bool auto_generate = true;

	/// Debug-only generation switches; see `debug_config()`.
	struct DebugSettings {
		bool walls_and_ceilings = true;
	};
	DebugSettings debug;

	NodePath mesh_instance_path;
	MeshInstance3D *mesh_instance = nullptr;
	Timer *regen_timer = nullptr;

	void ensure_regen_timer();
	void schedule_regenerate();
	void _on_regen_debounce_timeout();

	MargenRspSkinConfig skin_config() const;
	MargenRspSkinDebugConfig debug_config() const;

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	MargenRspWorldMesh();
	~MargenRspWorldMesh() override = default;

	void _ready() override;

	void set_seed(int p_seed);
	int get_seed() const;

	void set_subdivisions(int p_subdivisions);
	int get_subdivisions() const;

	void set_loop_weight(float p_loop_weight);
	float get_loop_weight() const;

	void set_pathway_width(float p_pathway_width);
	float get_pathway_width() const;

	void set_floor_thickness(float p_floor_thickness);
	float get_floor_thickness() const;

	void set_room_sides(int p_room_sides);
	int get_room_sides() const;

	void set_room_radius_min(float p_room_radius_min);
	float get_room_radius_min() const;

	void set_room_radius_max(float p_room_radius_max);
	float get_room_radius_max() const;

	void set_composite_threshold(float p_composite_threshold);
	float get_composite_threshold() const;

	void set_composite_width_ratio(float p_composite_width_ratio);
	float get_composite_width_ratio() const;

	void set_ceiling_height(float p_ceiling_height);
	float get_ceiling_height() const;

	void set_unit_scale(float p_unit_scale);
	float get_unit_scale() const;

	void set_auto_generate(bool p_auto_generate);
	bool get_auto_generate() const;

	void set_mesh_instance_path(const NodePath &p_path);
	NodePath get_mesh_instance_path() const;

	void set_debug_walls_and_ceilings(bool p_enabled);
	bool get_debug_walls_and_ceilings() const;

	void generate();
	void clear_mesh();
};

} // namespace godot
