#pragma once

#include <margen.h>

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace godot {

/// Debug view of the target-flow RSP path (margen `docs/rsp-flow.md`): design input, graph
/// subdivision, separations and distance resolution, via `margen_generate_rsp_target`.
/// Draws one level's nodes and edges; each edge is coloured by how far its drawn direction
/// is from its intended one (relative to `angle_tolerance_degrees`).
class MargenRspTargetView : public Node2D {
	GDCLASS(MargenRspTargetView, Node2D);

public:
	enum Design {
		DESIGN_SINGLE = 0,
		DESIGN_START_END = 1,
	};

private:
	int seed = 0;
	int subdivisions = 3;
	float loop_weight = 2.0f / 3.0f;
	int design = DESIGN_START_END;
	float orientation_jitter_degrees = 15.0f;
	float angle_tolerance_degrees = 20.0f;
	float gap = 1.0f;
	/// Canvas pixels per relative unit.
	float display_scale = 60.0f;
	/// Level to draw: -1 = final (leaves); otherwise clamped to the available levels.
	int layer = -1;
	bool auto_generate = true;

	struct Layer {
		std::vector<uint32_t> node_ids;
		std::vector<MargenRspConstraint> constraints;
	};

	/// Every node of every level, by id.
	std::unordered_map<uint32_t, Vector2> positions;
	std::unordered_map<uint32_t, uint32_t> parents;
	/// Centre of the positions' bounding box (relative units); drawing is centred on it.
	Vector2 center;
	std::vector<Layer> layers;

	const Layer *shown_layer() const;
	Vector2 to_canvas(const MargenVec2 &p) const;
	Vector2 project_display_center() const;
	void regenerate_if_ready();

protected:
	static void _bind_methods();

public:
	MargenRspTargetView() = default;
	~MargenRspTargetView() override = default;

	void _ready() override;
	void _draw() override;

	void set_seed(int p_seed);
	int get_seed() const;
	void set_subdivisions(int p_subdivisions);
	int get_subdivisions() const;
	void set_loop_weight(float p_loop_weight);
	float get_loop_weight() const;
	void set_design(int p_design);
	int get_design() const;
	void set_orientation_jitter_degrees(float p_degrees);
	float get_orientation_jitter_degrees() const;
	void set_angle_tolerance_degrees(float p_degrees);
	float get_angle_tolerance_degrees() const;
	void set_gap(float p_gap);
	float get_gap() const;
	void set_display_scale(float p_scale);
	float get_display_scale() const;
	void set_layer(int p_layer);
	int get_layer() const;
	void set_auto_generate(bool p_auto_generate);
	bool get_auto_generate() const;

	/// Nodes / edges of the drawn level.
	int get_node_count() const;
	int get_edge_count() const;
	int get_layer_count() const;

	void generate();
	void clear_graph();
};

} // namespace godot

VARIANT_ENUM_CAST(MargenRspTargetView::Design);
