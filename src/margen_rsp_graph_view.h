#pragma once

#include <margen.h>

#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <cstdint>
#include <vector>

namespace godot {

class MargenRspGraphView : public Node2D {
	GDCLASS(MargenRspGraphView, Node2D);

	int seed = 0;
	int subdivisions = 2;
	/// TernaryClosed share of each per-level form pool in [0, 1] (default 2/3).
	float loop_weight = 2.0f / 3.0f;
	bool auto_generate = true;

	std::vector<uint32_t> node_ids;
	/// Parallel to `node_ids`; `UINT32_MAX` means no parent.
	std::vector<uint32_t> parent_ids;
	std::vector<MargenRspConstraint> constraints;
	std::vector<Vector2> layout_positions;
	/// Parallel to `constraints`: each edge is drawn subject → doorway → reference.
	std::vector<Vector2> doorways;
	/// Parallel to `node_ids`: convex cell outline (canvas space).
	std::vector<PackedVector2Array> cells;

	Vector2 margen_layout_to_canvas(const MargenVec2 &p) const;
	/// Center of the project display box (top-left is world origin).
	Vector2 project_display_center() const;
	void center_on_display();
	void regenerate_if_ready();

protected:
	static void _bind_methods();

public:
	MargenRspGraphView();
	~MargenRspGraphView() override = default;

	void _ready() override;
	void _draw() override;

	void set_seed(int p_seed);
	int get_seed() const;

	void set_subdivisions(int p_subdivisions);
	int get_subdivisions() const;

	void set_loop_weight(float p_loop_weight);
	float get_loop_weight() const;

	void set_auto_generate(bool p_auto_generate);
	bool get_auto_generate() const;

	void generate();
	void clear_graph();
};

} // namespace godot
