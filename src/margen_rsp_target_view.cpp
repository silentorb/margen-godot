#include "margen_rsp_target_view.h"

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/theme_db.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <cmath>

using namespace godot;

void MargenRspTargetView::_bind_methods() {
	ClassDB::bind_method(D_METHOD("generate"), &MargenRspTargetView::generate);
	ClassDB::bind_method(D_METHOD("clear_graph"), &MargenRspTargetView::clear_graph);
	ClassDB::bind_method(D_METHOD("set_seed", "seed"), &MargenRspTargetView::set_seed);
	ClassDB::bind_method(D_METHOD("get_seed"), &MargenRspTargetView::get_seed);
	ClassDB::bind_method(D_METHOD("set_subdivisions", "subdivisions"), &MargenRspTargetView::set_subdivisions);
	ClassDB::bind_method(D_METHOD("get_subdivisions"), &MargenRspTargetView::get_subdivisions);
	ClassDB::bind_method(D_METHOD("set_loop_weight", "loop_weight"), &MargenRspTargetView::set_loop_weight);
	ClassDB::bind_method(D_METHOD("get_loop_weight"), &MargenRspTargetView::get_loop_weight);
	ClassDB::bind_method(D_METHOD("set_design", "design"), &MargenRspTargetView::set_design);
	ClassDB::bind_method(D_METHOD("get_design"), &MargenRspTargetView::get_design);
	ClassDB::bind_method(D_METHOD("set_orientation_jitter_degrees", "degrees"), &MargenRspTargetView::set_orientation_jitter_degrees);
	ClassDB::bind_method(D_METHOD("get_orientation_jitter_degrees"), &MargenRspTargetView::get_orientation_jitter_degrees);
	ClassDB::bind_method(D_METHOD("set_angle_tolerance_degrees", "degrees"), &MargenRspTargetView::set_angle_tolerance_degrees);
	ClassDB::bind_method(D_METHOD("get_angle_tolerance_degrees"), &MargenRspTargetView::get_angle_tolerance_degrees);
	ClassDB::bind_method(D_METHOD("set_gap", "gap"), &MargenRspTargetView::set_gap);
	ClassDB::bind_method(D_METHOD("get_gap"), &MargenRspTargetView::get_gap);
	ClassDB::bind_method(D_METHOD("set_display_scale", "scale"), &MargenRspTargetView::set_display_scale);
	ClassDB::bind_method(D_METHOD("get_display_scale"), &MargenRspTargetView::get_display_scale);
	ClassDB::bind_method(D_METHOD("set_layer", "layer"), &MargenRspTargetView::set_layer);
	ClassDB::bind_method(D_METHOD("get_layer"), &MargenRspTargetView::get_layer);
	ClassDB::bind_method(D_METHOD("set_auto_generate", "auto_generate"), &MargenRspTargetView::set_auto_generate);
	ClassDB::bind_method(D_METHOD("get_auto_generate"), &MargenRspTargetView::get_auto_generate);
	ClassDB::bind_method(D_METHOD("get_node_count"), &MargenRspTargetView::get_node_count);
	ClassDB::bind_method(D_METHOD("get_edge_count"), &MargenRspTargetView::get_edge_count);
	ClassDB::bind_method(D_METHOD("get_layer_count"), &MargenRspTargetView::get_layer_count);

	BIND_ENUM_CONSTANT(DESIGN_SINGLE);
	BIND_ENUM_CONSTANT(DESIGN_START_END);

	ADD_PROPERTY(PropertyInfo(Variant::INT, "seed"), "set_seed", "get_seed");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "design", PROPERTY_HINT_ENUM, "Single,StartEnd"), "set_design", "get_design");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "subdivisions", PROPERTY_HINT_RANGE, "0,32,1"), "set_subdivisions", "get_subdivisions");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "loop_weight", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_loop_weight", "get_loop_weight");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "orientation_jitter_degrees", PROPERTY_HINT_RANGE, "0,90,0.5"), "set_orientation_jitter_degrees", "get_orientation_jitter_degrees");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "angle_tolerance_degrees", PROPERTY_HINT_RANGE, "0.5,89.5,0.5"), "set_angle_tolerance_degrees", "get_angle_tolerance_degrees");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "gap", PROPERTY_HINT_RANGE, "0.05,10,0.05"), "set_gap", "get_gap");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "display_scale", PROPERTY_HINT_RANGE, "1,500,1"), "set_display_scale", "get_display_scale");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "layer", PROPERTY_HINT_RANGE, "-1,32,1"), "set_layer", "get_layer");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "auto_generate"), "set_auto_generate", "get_auto_generate");
	const uint32_t read_only = PROPERTY_USAGE_EDITOR | PROPERTY_USAGE_READ_ONLY;
	ADD_PROPERTY(PropertyInfo(Variant::INT, "node_count", PROPERTY_HINT_NONE, "", read_only), "", "get_node_count");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "edge_count", PROPERTY_HINT_NONE, "", read_only), "", "get_edge_count");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "layer_count", PROPERTY_HINT_NONE, "", read_only), "", "get_layer_count");
}

void MargenRspTargetView::_ready() {
	if (auto_generate) {
		generate();
	}
}

void MargenRspTargetView::regenerate_if_ready() {
	if (is_node_ready()) {
		generate();
	}
}

#define MARGEN_TARGET_SETTER(name, type, field, expr)   \
	void MargenRspTargetView::name(type value) {       \
		const type next = (expr);                      \
		if (field == next) {                           \
			return;                                    \
		}                                              \
		field = next;                                  \
		regenerate_if_ready();                         \
	}

MARGEN_TARGET_SETTER(set_seed, int, seed, value)
MARGEN_TARGET_SETTER(set_subdivisions, int, subdivisions, value < 0 ? 0 : value)
MARGEN_TARGET_SETTER(set_loop_weight, float, loop_weight, Math::clamp(value, 0.0f, 1.0f))
MARGEN_TARGET_SETTER(set_design, int, design, value == DESIGN_SINGLE ? DESIGN_SINGLE : DESIGN_START_END)
MARGEN_TARGET_SETTER(set_orientation_jitter_degrees, float, orientation_jitter_degrees, Math::clamp(value, 0.0f, 90.0f))
MARGEN_TARGET_SETTER(set_angle_tolerance_degrees, float, angle_tolerance_degrees, Math::clamp(value, 0.5f, 89.5f))
MARGEN_TARGET_SETTER(set_gap, float, gap, value > 0.0f ? value : 1.0f)

#undef MARGEN_TARGET_SETTER

int MargenRspTargetView::get_seed() const { return seed; }
int MargenRspTargetView::get_subdivisions() const { return subdivisions; }
float MargenRspTargetView::get_loop_weight() const { return loop_weight; }
int MargenRspTargetView::get_design() const { return design; }
float MargenRspTargetView::get_orientation_jitter_degrees() const { return orientation_jitter_degrees; }
float MargenRspTargetView::get_angle_tolerance_degrees() const { return angle_tolerance_degrees; }
float MargenRspTargetView::get_gap() const { return gap; }

// Display-only settings redraw without regenerating.
void MargenRspTargetView::set_display_scale(float p_scale) {
	display_scale = p_scale > 0.0f ? p_scale : 60.0f;
	queue_redraw();
}

float MargenRspTargetView::get_display_scale() const { return display_scale; }

void MargenRspTargetView::set_layer(int p_layer) {
	layer = p_layer < -1 ? -1 : p_layer;
	queue_redraw();
}

int MargenRspTargetView::get_layer() const { return layer; }

void MargenRspTargetView::set_auto_generate(bool p_auto_generate) { auto_generate = p_auto_generate; }
bool MargenRspTargetView::get_auto_generate() const { return auto_generate; }

const MargenRspTargetView::Layer *MargenRspTargetView::shown_layer() const {
	if (layers.empty()) {
		return nullptr;
	}
	const int last = static_cast<int>(layers.size()) - 1;
	const int index = (layer < 0 || layer > last) ? last : layer;
	return &layers[static_cast<size_t>(index)];
}

int MargenRspTargetView::get_node_count() const {
	const Layer *shown = shown_layer();
	return shown != nullptr ? static_cast<int>(shown->node_ids.size()) : 0;
}

int MargenRspTargetView::get_edge_count() const {
	const Layer *shown = shown_layer();
	return shown != nullptr ? static_cast<int>(shown->constraints.size()) : 0;
}

int MargenRspTargetView::get_layer_count() const {
	return static_cast<int>(layers.size());
}

Vector2 MargenRspTargetView::to_canvas(const MargenVec2 &p) const {
	// Margen XY: +Y north. Godot canvas: +Y down. Scaling happens at draw time.
	return Vector2(p.x, -p.y);
}

Vector2 MargenRspTargetView::project_display_center() const {
	ProjectSettings *settings = ProjectSettings::get_singleton();
	int width = 1152;
	int height = 648;
	if (settings != nullptr) {
		width = settings->get_setting("display/window/size/viewport_width", 1152);
		height = settings->get_setting("display/window/size/viewport_height", 648);
	}
	return Vector2(static_cast<float>(width > 0 ? width : 1152) * 0.5f,
			static_cast<float>(height > 0 ? height : 648) * 0.5f);
}

void MargenRspTargetView::clear_graph() {
	positions.clear();
	parents.clear();
	layers.clear();
	center = Vector2();
	queue_redraw();
}

void MargenRspTargetView::generate() {
	const float degrees_to_radians = static_cast<float>(Math_PI) / 180.0f;
	MargenRspTargetConfig config{};
	config.design = design;
	config.subdivisions = subdivisions;
	config.loop_weight = loop_weight;
	config.orientation_jitter = orientation_jitter_degrees * degrees_to_radians;
	config.gap = gap;
	config.angle_tolerance = angle_tolerance_degrees * degrees_to_radians;

	MargenRspTarget *handle = nullptr;
	if (margen_generate_rsp_target(seed, &config, &handle) != MARGEN_OK || handle == nullptr) {
		const char *err = margen_last_error();
		UtilityFunctions::push_error("MargenRspTargetView: margen_generate_rsp_target failed: ",
				err != nullptr ? String(err) : String("unknown"));
		clear_graph();
		return;
	}

	const uint32_t *ids = nullptr;
	const uint32_t *raw_parents = nullptr;
	const int32_t *levels = nullptr;
	const MargenVec2 *raw_positions = nullptr;
	size_t node_count = 0;
	size_t layer_count = 0;
	const uint32_t *node_offsets = nullptr;
	const uint32_t *node_counts = nullptr;
	const uint32_t *layer_node_ids = nullptr;
	const uint32_t *constraint_offsets = nullptr;
	const uint32_t *constraint_counts = nullptr;
	const MargenRspConstraint *layer_constraints = nullptr;
	if (margen_rsp_target_nodes(handle, &ids, &raw_parents, &levels, &raw_positions, &node_count) != MARGEN_OK
			|| margen_rsp_target_layers(handle, &layer_count, &node_offsets, &node_counts, &layer_node_ids,
					   &constraint_offsets, &constraint_counts, &layer_constraints) != MARGEN_OK) {
		const char *err = margen_last_error();
		UtilityFunctions::push_error("MargenRspTargetView: reading the RSP target failed: ",
				err != nullptr ? String(err) : String("unknown"));
		margen_rsp_target_free(handle);
		clear_graph();
		return;
	}

	positions.clear();
	parents.clear();
	Vector2 low(0.0f, 0.0f);
	Vector2 high(0.0f, 0.0f);
	for (size_t i = 0; i < node_count; ++i) {
		const Vector2 p = to_canvas(raw_positions[i]);
		positions[ids[i]] = p;
		parents[ids[i]] = raw_parents[i];
		low = i == 0 ? p : low.min(p);
		high = i == 0 ? p : high.max(p);
	}
	center = (low + high) * 0.5f;
	layers.clear();
	layers.resize(layer_count);
	for (size_t k = 0; k < layer_count; ++k) {
		const uint32_t *nodes_begin = layer_node_ids + node_offsets[k];
		layers[k].node_ids.assign(nodes_begin, nodes_begin + node_counts[k]);
		const MargenRspConstraint *constraints_begin = layer_constraints + constraint_offsets[k];
		layers[k].constraints.assign(constraints_begin, constraints_begin + constraint_counts[k]);
	}
	margen_rsp_target_free(handle);
	set_position(project_display_center());
	queue_redraw();
}

void MargenRspTargetView::_draw() {
	const Layer *shown = shown_layer();
	if (shown == nullptr) {
		return;
	}
	const Color node_fill(0.2f, 0.55f, 0.85f);
	const Color node_outline(0.05f, 0.15f, 0.3f);
	const Color label_color(0.95f, 0.95f, 0.98f);
	const Color edge_neutral(0.85f, 0.85f, 0.9f);
	const Color edge_warm(1.0f, 0.65f, 0.2f);
	const Color edge_broken(0.95f, 0.15f, 0.15f);
	const Color intent_color(0.4f, 0.9f, 0.95f, 0.8f);
	const float radius = Math::max(3.0f, 0.25f * display_scale * gap);
	const float tolerance = angle_tolerance_degrees * static_cast<float>(Math_PI) / 180.0f;
	const int font_size = static_cast<int>(Math::clamp(radius * 0.6f, 8.0f, 18.0f));
	const Ref<Font> font = ThemeDB::get_singleton()->get_fallback_font();

	auto at = [&](uint32_t id) { return (positions.at(id) - center) * display_scale; };

	for (const MargenRspConstraint &c : shown->constraints) {
		if (positions.count(c.subject) == 0 || positions.count(c.reference) == 0) {
			continue;
		}
		const Vector2 from = at(c.reference);
		const Vector2 to = at(c.subject);
		// Intended direction in canvas space (margen +Y north is canvas -Y).
		const Vector2 intended(std::cos(c.angle), -std::sin(c.angle));
		const Vector2 drawn = to - from;
		float deviation = 0.0f;
		if (drawn.length() > 1e-6f) {
			deviation = std::fabs(intended.angle_to(drawn.normalized()));
		}
		const float ratio = tolerance > 0.0f ? deviation / tolerance : 0.0f;
		Color color = edge_neutral;
		if (ratio > 1.0f + 1e-3f) {
			color = edge_broken;
		} else if (ratio > 0.5f) {
			color = edge_neutral.lerp(edge_warm, (ratio - 0.5f) * 2.0f);
		}
		draw_line(from, to, color, 2.0f, true);
		// Intended direction: a short tick from the reference.
		draw_line(from, from + intended * (radius * 1.8f), intent_color, 2.0f, true);
	}

	for (uint32_t id : shown->node_ids) {
		if (positions.count(id) == 0) {
			continue;
		}
		const Vector2 center = at(id);
		draw_circle(center, radius, node_fill);
		draw_arc(center, radius, 0.0, Math_TAU, 32, node_outline, 2.0f, true);
		if (!font.is_valid()) {
			continue;
		}
		String label = String::num_int64(id);
		const auto parent = parents.find(id);
		if (parent != parents.end() && parent->second != UINT32_MAX) {
			label += ":";
			label += String::num_int64(parent->second);
		}
		const Vector2 text_size = font->get_string_size(label, HORIZONTAL_ALIGNMENT_LEFT, -1.0f, font_size);
		draw_string(font, center + Vector2(-text_size.x * 0.5f, text_size.y * 0.25f), label,
				HORIZONTAL_ALIGNMENT_LEFT, -1.0f, font_size, label_color);
	}
}
