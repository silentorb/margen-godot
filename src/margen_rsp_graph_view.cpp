#include "margen_rsp_graph_view.h"

#include <margen.h>

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/theme_db.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math_defs.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

namespace {

bool ivec3_eq(const MargenIVec3 &a, int32_t x, int32_t y, int32_t z) {
	return a.x == x && a.y == y && a.z == z;
}

} // namespace

void MargenRspGraphView::_bind_methods() {
	ClassDB::bind_method(D_METHOD("generate"), &MargenRspGraphView::generate);
	ClassDB::bind_method(D_METHOD("clear_graph"), &MargenRspGraphView::clear_graph);
	ClassDB::bind_method(D_METHOD("set_auto_generate", "auto_generate"), &MargenRspGraphView::set_auto_generate);
	ClassDB::bind_method(D_METHOD("get_auto_generate"), &MargenRspGraphView::get_auto_generate);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "auto_generate"), "set_auto_generate", "get_auto_generate");
}

MargenRspGraphView::MargenRspGraphView() = default;

void MargenRspGraphView::_ready() {
	if (auto_generate) {
		generate();
	}
}

void MargenRspGraphView::set_auto_generate(bool p_auto_generate) {
	auto_generate = p_auto_generate;
}

bool MargenRspGraphView::get_auto_generate() const {
	return auto_generate;
}

Vector2 MargenRspGraphView::margen_layout_to_canvas(const MargenVec2 &p) const {
	// Margen layout XY: +Y north. Godot canvas: +Y down.
	return Vector2(p.x, -p.y);
}

String MargenRspGraphView::direction_label(const MargenIVec3 &direction) const {
	if (ivec3_eq(direction, MARGEN_RSP_DIR_NORTH_X, MARGEN_RSP_DIR_NORTH_Y, MARGEN_RSP_DIR_NORTH_Z)) {
		return "N";
	}
	if (ivec3_eq(direction, MARGEN_RSP_DIR_SOUTH_X, MARGEN_RSP_DIR_SOUTH_Y, MARGEN_RSP_DIR_SOUTH_Z)) {
		return "S";
	}
	if (ivec3_eq(direction, MARGEN_RSP_DIR_EAST_X, MARGEN_RSP_DIR_EAST_Y, MARGEN_RSP_DIR_EAST_Z)) {
		return "E";
	}
	if (ivec3_eq(direction, MARGEN_RSP_DIR_WEST_X, MARGEN_RSP_DIR_WEST_Y, MARGEN_RSP_DIR_WEST_Z)) {
		return "W";
	}
	if (ivec3_eq(direction, MARGEN_RSP_DIR_UP_X, MARGEN_RSP_DIR_UP_Y, MARGEN_RSP_DIR_UP_Z)) {
		return "U";
	}
	if (ivec3_eq(direction, MARGEN_RSP_DIR_DOWN_X, MARGEN_RSP_DIR_DOWN_Y, MARGEN_RSP_DIR_DOWN_Z)) {
		return "D";
	}
	return String();
}

void MargenRspGraphView::clear_graph() {
	node_ids.clear();
	constraints.clear();
	layout_positions.clear();
	queue_redraw();
}

void MargenRspGraphView::generate() {
	MargenRspGraph *handle = nullptr;
	const MargenStatus status = margen_generate_rsp_skeletal(&handle);
	if (status != MARGEN_OK || handle == nullptr) {
		const char *err = margen_last_error();
		UtilityFunctions::push_error(
				"MargenRspGraphView: margen_generate_rsp_skeletal failed: ",
				err != nullptr ? String(err) : String("unknown"));
		clear_graph();
		return;
	}

	const uint32_t *raw_nodes = nullptr;
	const MargenRspConstraint *raw_constraints = nullptr;
	const MargenVec2 *raw_layout = nullptr;
	size_t node_count = 0;
	size_t constraint_count = 0;
	size_t layout_count = 0;
	const MargenStatus bulk_status = margen_rsp_graph_bulk(
			handle,
			&raw_nodes,
			&node_count,
			&raw_constraints,
			&constraint_count,
			&raw_layout,
			&layout_count);
	if (bulk_status != MARGEN_OK || raw_nodes == nullptr || raw_layout == nullptr) {
		const char *err = margen_last_error();
		UtilityFunctions::push_error(
				"MargenRspGraphView: margen_rsp_graph_bulk failed: ",
				err != nullptr ? String(err) : String("unknown"));
		margen_rsp_graph_free(handle);
		clear_graph();
		return;
	}

	node_ids.assign(raw_nodes, raw_nodes + node_count);
	constraints.assign(raw_constraints, raw_constraints + constraint_count);
	layout_positions.clear();
	layout_positions.reserve(layout_count);
	for (size_t i = 0; i < layout_count; ++i) {
		layout_positions.push_back(margen_layout_to_canvas(raw_layout[i]));
	}

	margen_rsp_graph_free(handle);
	queue_redraw();
}

void MargenRspGraphView::_draw() {
	const Color node_fill(0.2f, 0.55f, 0.85f);
	const Color node_outline(0.05f, 0.15f, 0.3f);
	const Color edge_color(0.85f, 0.85f, 0.9f);
	const Color label_color(0.95f, 0.95f, 0.98f);
	constexpr float radius = 18.0f;
	const Ref<Font> font = ThemeDB::get_singleton()->get_fallback_font();

	for (const MargenRspConstraint &constraint : constraints) {
		int subject_index = -1;
		int reference_index = -1;
		for (size_t i = 0; i < node_ids.size(); ++i) {
			if (node_ids[i] == constraint.subject) {
				subject_index = static_cast<int>(i);
			}
			if (node_ids[i] == constraint.reference) {
				reference_index = static_cast<int>(i);
			}
		}
		if (subject_index < 0 || reference_index < 0) {
			continue;
		}
		if (subject_index >= static_cast<int>(layout_positions.size())
				|| reference_index >= static_cast<int>(layout_positions.size())) {
			continue;
		}
		const Vector2 from = layout_positions[reference_index];
		const Vector2 to = layout_positions[subject_index];
		draw_line(from, to, edge_color, 2.0f, true);
		const Vector2 mid = (from + to) * 0.5f;
		const String label = direction_label(constraint.direction);
		if (!label.is_empty() && font.is_valid()) {
			draw_string(
					font,
					mid + Vector2(6.0f, -4.0f),
					label,
					HORIZONTAL_ALIGNMENT_LEFT,
					-1.0f,
					14,
					label_color);
		}
	}

	for (size_t i = 0; i < node_ids.size() && i < layout_positions.size(); ++i) {
		const Vector2 center = layout_positions[i];
		draw_circle(center, radius, node_fill);
		draw_arc(center, radius, 0.0, Math_TAU, 32, node_outline, 2.0f, true);
		if (font.is_valid()) {
			draw_string(
					font,
					center + Vector2(-6.0f, 5.0f),
					String::num_int64(node_ids[i]),
					HORIZONTAL_ALIGNMENT_LEFT,
					-1.0f,
					16,
					label_color);
		}
	}
}
