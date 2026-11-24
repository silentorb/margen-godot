#include "margen_rsp_graph_view.h"

#include <margen.h>

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/theme_db.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/core/math_defs.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

void MargenRspGraphView::_bind_methods() {
	ClassDB::bind_method(D_METHOD("generate"), &MargenRspGraphView::generate);
	ClassDB::bind_method(D_METHOD("clear_graph"), &MargenRspGraphView::clear_graph);
	ClassDB::bind_method(D_METHOD("set_seed", "seed"), &MargenRspGraphView::set_seed);
	ClassDB::bind_method(D_METHOD("get_seed"), &MargenRspGraphView::get_seed);
	ClassDB::bind_method(D_METHOD("set_subdivisions", "subdivisions"), &MargenRspGraphView::set_subdivisions);
	ClassDB::bind_method(D_METHOD("get_subdivisions"), &MargenRspGraphView::get_subdivisions);
	ClassDB::bind_method(D_METHOD("set_loop_weight", "loop_weight"), &MargenRspGraphView::set_loop_weight);
	ClassDB::bind_method(D_METHOD("get_loop_weight"), &MargenRspGraphView::get_loop_weight);
	ClassDB::bind_method(D_METHOD("set_auto_generate", "auto_generate"), &MargenRspGraphView::set_auto_generate);
	ClassDB::bind_method(D_METHOD("get_auto_generate"), &MargenRspGraphView::get_auto_generate);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "seed"), "set_seed", "get_seed");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "subdivisions", PROPERTY_HINT_RANGE, "0,32,1"), "set_subdivisions", "get_subdivisions");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "loop_weight", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_loop_weight", "get_loop_weight");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "auto_generate"), "set_auto_generate", "get_auto_generate");
}

MargenRspGraphView::MargenRspGraphView() = default;

void MargenRspGraphView::_ready() {
	if (auto_generate) {
		generate();
	}
}

void MargenRspGraphView::regenerate_if_ready() {
	if (is_node_ready()) {
		generate();
	}
}

void MargenRspGraphView::set_seed(int p_seed) {
	if (seed == p_seed) {
		return;
	}
	seed = p_seed;
	regenerate_if_ready();
}

int MargenRspGraphView::get_seed() const {
	return seed;
}

void MargenRspGraphView::set_subdivisions(int p_subdivisions) {
	const int clamped = p_subdivisions < 0 ? 0 : p_subdivisions;
	if (subdivisions == clamped) {
		return;
	}
	subdivisions = clamped;
	regenerate_if_ready();
}

int MargenRspGraphView::get_subdivisions() const {
	return subdivisions;
}

void MargenRspGraphView::set_loop_weight(float p_loop_weight) {
	const float clamped = Math::clamp(p_loop_weight, 0.0f, 1.0f);
	if (loop_weight == clamped) {
		return;
	}
	loop_weight = clamped;
	regenerate_if_ready();
}

float MargenRspGraphView::get_loop_weight() const {
	return loop_weight;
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

Vector2 MargenRspGraphView::project_display_center() const {
	// The 2D editor's display bounding box is the project window size with its
	// top-left at world (0,0). get_viewport_rect() is the editor canvas, not that box.
	ProjectSettings *settings = ProjectSettings::get_singleton();
	int width = 1152;
	int height = 648;
	if (settings != nullptr) {
		width = settings->get_setting("display/window/size/viewport_width", 1152);
		height = settings->get_setting("display/window/size/viewport_height", 648);
		if (width <= 0) {
			width = 1152;
		}
		if (height <= 0) {
			height = 648;
		}
	}
	return Vector2(static_cast<float>(width) * 0.5f, static_cast<float>(height) * 0.5f);
}

void MargenRspGraphView::center_on_display() {
	set_position(project_display_center());
}

void MargenRspGraphView::clear_graph() {
	node_ids.clear();
	parent_ids.clear();
	constraints.clear();
	layout_positions.clear();
	doorways.clear();
	cells.clear();
	queue_redraw();
}

void MargenRspGraphView::generate() {
	MargenRspGraph *handle = nullptr;
	const MargenStatus status = margen_generate_rsp_skeletal(seed, subdivisions, loop_weight, &handle);
	if (status != MARGEN_OK || handle == nullptr) {
		const char *err = margen_last_error();
		UtilityFunctions::push_error(
				"MargenRspGraphView: margen_generate_rsp_skeletal failed: ",
				err != nullptr ? String(err) : String("unknown"));
		clear_graph();
		return;
	}

	const uint32_t *raw_nodes = nullptr;
	const uint32_t *raw_parents = nullptr;
	const MargenRspConstraint *raw_constraints = nullptr;
	const MargenVec2 *raw_layout = nullptr;
	size_t node_count = 0;
	size_t constraint_count = 0;
	size_t layout_count = 0;
	const MargenStatus bulk_status = margen_rsp_graph_bulk(
			handle,
			&raw_nodes,
			&raw_parents,
			&node_count,
			&raw_constraints,
			&constraint_count,
			&raw_layout,
			&layout_count);
	if (bulk_status != MARGEN_OK || raw_nodes == nullptr || raw_parents == nullptr || raw_layout == nullptr) {
		const char *err = margen_last_error();
		UtilityFunctions::push_error(
				"MargenRspGraphView: margen_rsp_graph_bulk failed: ",
				err != nullptr ? String(err) : String("unknown"));
		margen_rsp_graph_free(handle);
		clear_graph();
		return;
	}

	const MargenVec2 *raw_doorways = nullptr;
	const uint32_t *raw_cell_offsets = nullptr;
	const uint32_t *raw_cell_counts = nullptr;
	const MargenVec2 *raw_cell_vertices = nullptr;
	size_t doorway_count = 0;
	size_t cell_count = 0;
	size_t cell_vertex_count = 0;
	const MargenStatus geometry_status = margen_rsp_graph_geometry(
			handle,
			&raw_doorways,
			&doorway_count,
			&raw_cell_offsets,
			&raw_cell_counts,
			&cell_count,
			&raw_cell_vertices,
			&cell_vertex_count);
	if (geometry_status != MARGEN_OK || doorway_count != constraint_count || cell_count != node_count) {
		const char *err = margen_last_error();
		UtilityFunctions::push_error(
				"MargenRspGraphView: margen_rsp_graph_geometry failed: ",
				err != nullptr ? String(err) : String("inconsistent counts"));
		margen_rsp_graph_free(handle);
		clear_graph();
		return;
	}

	node_ids.assign(raw_nodes, raw_nodes + node_count);
	parent_ids.assign(raw_parents, raw_parents + node_count);
	constraints.assign(raw_constraints, raw_constraints + constraint_count);
	layout_positions.clear();
	layout_positions.reserve(layout_count);
	for (size_t i = 0; i < layout_count; ++i) {
		layout_positions.push_back(margen_layout_to_canvas(raw_layout[i]));
	}
	doorways.clear();
	doorways.reserve(doorway_count);
	for (size_t i = 0; i < doorway_count; ++i) {
		doorways.push_back(margen_layout_to_canvas(raw_doorways[i]));
	}
	cells.clear();
	cells.reserve(cell_count);
	for (size_t i = 0; i < cell_count; ++i) {
		PackedVector2Array outline;
		const size_t offset = raw_cell_offsets[i];
		const size_t count = raw_cell_counts[i];
		for (size_t k = 0; k < count && offset + k < cell_vertex_count; ++k) {
			outline.push_back(margen_layout_to_canvas(raw_cell_vertices[offset + k]));
		}
		if (count > 0 && offset < cell_vertex_count) {
			outline.push_back(margen_layout_to_canvas(raw_cell_vertices[offset]));
		}
		cells.push_back(outline);
	}

	margen_rsp_graph_free(handle);
	center_on_display();
	queue_redraw();
}

void MargenRspGraphView::_draw() {
	const Color node_fill(0.2f, 0.55f, 0.85f);
	const Color node_outline(0.05f, 0.15f, 0.3f);
	const Color edge_color(0.85f, 0.85f, 0.9f);
	const Color label_color(0.95f, 0.95f, 0.98f);
	const Color cell_color(0.6f, 0.65f, 0.75f, 0.35f);
	constexpr float radius = 27.0f;
	constexpr int font_size = 16;
	const Ref<Font> font = ThemeDB::get_singleton()->get_fallback_font();

	for (const PackedVector2Array &outline : cells) {
		if (outline.size() >= 2) {
			draw_polyline(outline, cell_color, 1.0f, true);
		}
	}

	for (size_t edge = 0; edge < constraints.size(); ++edge) {
		const MargenRspConstraint &constraint = constraints[edge];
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
		if (edge < doorways.size()) {
			// Two segments through the doorway on the shared cell wall.
			draw_line(from, doorways[edge], edge_color, 2.0f, true);
			draw_line(doorways[edge], to, edge_color, 2.0f, true);
		} else {
			draw_line(from, to, edge_color, 2.0f, true);
		}
	}

	for (size_t i = 0; i < node_ids.size() && i < layout_positions.size(); ++i) {
		const Vector2 center = layout_positions[i];
		draw_circle(center, radius, node_fill);
		draw_arc(center, radius, 0.0, Math_TAU, 32, node_outline, 2.0f, true);
		if (!font.is_valid()) {
			continue;
		}
		String label = String::num_int64(node_ids[i]);
		if (i < parent_ids.size() && parent_ids[i] != UINT32_MAX) {
			label += ":";
			label += String::num_int64(parent_ids[i]);
		}
		const Vector2 text_size = font->get_string_size(label, HORIZONTAL_ALIGNMENT_LEFT, -1.0f, font_size);
		draw_string(
				font,
				center + Vector2(-text_size.x * 0.5f, text_size.y * 0.25f),
				label,
				HORIZONTAL_ALIGNMENT_LEFT,
				-1.0f,
				font_size,
				label_color);
	}
}
