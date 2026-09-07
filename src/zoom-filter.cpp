#include "zoom-filter.h"
#ifndef ZOOMSYNC_FREE_BUILD
#include "face-tracker.h"
#endif

#include <plugin-support.h>

#include <util/platform.h>
#include <graphics/vec2.h>
#include <graphics/vec4.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace {

double apply_easing(double t, int mode)
{
	t = std::min(1.0, std::max(0.0, t));
	switch (mode) {
	case 1: /* ease-in-out cubic */
		return t < 0.5 ? 4.0 * t * t * t : 1.0 - std::pow(-2.0 * t + 2.0, 3.0) / 2.0;
	case 2: /* ease-out cubic */
		return 1.0 - std::pow(1.0 - t, 3.0);
	default: /* linear */
		return t;
	}
}

#ifndef ZOOMSYNC_FREE_BUILD

bool any_tracking_wanted(const zoom_filter_data *data)
{
	bool any_tracking = data->idle_stage.center_tracking;
	for (const auto &stage : data->stages)
		any_tracking = any_tracking || stage.center_tracking;
	return any_tracking;
}

void maybe_run_face_detection(zoom_filter_data *data)
{
	if (!any_tracking_wanted(data) || !data->tracker)
		return;

	const uint64_t interval_ns = 150ULL * 1000000ULL; /* ~6-7 Hz */
	uint64_t now = os_gettime_ns();
	if (data->last_detect_time_ns != 0 && now - data->last_detect_time_ns < interval_ns)
		return;
	data->last_detect_time_ns = now;

	obs_source_t *target = obs_filter_get_target(data->context);
	if (!target)
		return;

	uint32_t src_w = obs_source_get_base_width(target);
	uint32_t src_h = obs_source_get_base_height(target);
	if (src_w == 0 || src_h == 0)
		return;

	const uint32_t max_dim = 320;
	uint32_t dw, dh;
	if (src_w >= src_h) {
		dw = max_dim;
		dh = (uint32_t)((uint64_t)src_h * max_dim / src_w);
	} else {
		dh = max_dim;
		dw = (uint32_t)((uint64_t)src_w * max_dim / src_h);
	}
	dw = std::max<uint32_t>(dw, 2);
	dh = std::max<uint32_t>(dh, 2);

	if (!data->detect_texrender || data->detect_width != dw || data->detect_height != dh) {
		if (data->detect_texrender)
			gs_texrender_destroy(data->detect_texrender);
		for (int i = 0; i < 2; i++) {
			if (data->detect_stagesurface[i])
				gs_stagesurface_destroy(data->detect_stagesurface[i]);
			data->detect_stagesurface[i] = gs_stagesurface_create(dw, dh, GS_BGRA);
			data->detect_stage_pending[i] = false;
		}
		data->detect_texrender = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
		data->detect_width = dw;
		data->detect_height = dh;
	}

	/* Read back whichever surface was staged on the previous cycle first -
	 * by now the GPU copy is guaranteed complete, so gs_stagesurface_map()
	 * here won't stall the render thread waiting on the GPU. */
	int prev_index = 1 - data->detect_stage_index;
	if (data->detect_stage_pending[prev_index]) {
		uint8_t *mapped_data;
		uint32_t linesize;
		if (gs_stagesurface_map(data->detect_stagesurface[prev_index], &mapped_data, &linesize)) {
			std::vector<uint8_t> buffer(size_t(dw) * dh * 4);
			for (uint32_t y = 0; y < dh; y++)
				memcpy(buffer.data() + size_t(y) * dw * 4, mapped_data + size_t(y) * linesize,
				       size_t(dw) * 4);
			gs_stagesurface_unmap(data->detect_stagesurface[prev_index]);
			data->tracker->submit_frame(std::move(buffer), int(dw), int(dh));
		}
		data->detect_stage_pending[prev_index] = false;
	}

	gs_texrender_reset(data->detect_texrender);
	if (!gs_texrender_begin(data->detect_texrender, dw, dh))
		return;

	struct vec4 clear_color;
	vec4_zero(&clear_color);
	gs_clear(GS_CLEAR_COLOR, &clear_color, 0.0f, 0);
	gs_ortho(0.0f, (float)src_w, 0.0f, (float)src_h, -100.0f, 100.0f);
	obs_source_video_render(target);
	gs_texrender_end(data->detect_texrender);

	gs_stage_texture(data->detect_stagesurface[data->detect_stage_index],
			  gs_texrender_get_texture(data->detect_texrender));
	data->detect_stage_pending[data->detect_stage_index] = true;
	data->detect_stage_index = 1 - data->detect_stage_index;
}

#endif /* ZOOMSYNC_FREE_BUILD */

void unregister_stage_hotkey(ZoomStage &stage)
{
	if (stage.hotkey_id != OBS_INVALID_HOTKEY_ID) {
		obs_hotkey_unregister(stage.hotkey_id);
		stage.hotkey_id = OBS_INVALID_HOTKEY_ID;
	}
}

void stage_hotkey_callback(void *ctx_ptr, obs_hotkey_id id, obs_hotkey_t *hotkey, bool pressed)
{
	UNUSED_PARAMETER(id);
	UNUSED_PARAMETER(hotkey);
	if (!pressed)
		return;
	auto *ctx = static_cast<StageHotkeyCtx *>(ctx_ptr);
	auto *data = ctx->data;

	int new_index = (data->active_stage_index == ctx->stage_index) ? -1 : ctx->stage_index;
	if (new_index == data->active_stage_index)
		return;
	data->active_stage_index = new_index;
	data->transition_start_zoom = data->current_zoom_factor;
	data->transition_progress = 0.0;
}

void sync_stage_hotkeys(zoom_filter_data *data)
{
	int wanted = std::min(8, std::max(1, data->stage_count));

	while ((int)data->stages.size() > wanted) {
		unregister_stage_hotkey(data->stages.back());
		data->stages.pop_back();
		data->stage_hotkey_ctx.pop_back();
	}
	while ((int)data->stages.size() < wanted) {
		data->stages.emplace_back();
		data->stage_hotkey_ctx.push_back(nullptr);
	}

	if (data->active_stage_index >= (int)data->stages.size())
		data->active_stage_index = -1;

	obs_source_t *parent = obs_filter_get_parent(data->context);
	if (!parent)
		return;

	for (int i = 0; i < (int)data->stages.size(); i++) {
		if (data->stages[i].hotkey_id != OBS_INVALID_HOTKEY_ID)
			continue;
		auto ctx = std::make_unique<StageHotkeyCtx>();
		ctx->data = data;
		ctx->stage_index = i;
		std::string hotkey_name = "zoomsync.stage_" + std::to_string(i + 1);
		std::string desc = std::string(obs_module_text("Hotkey.ToggleStage")) + " " + std::to_string(i + 1);
		data->stages[i].hotkey_id =
			obs_hotkey_register_source(parent, hotkey_name.c_str(), desc.c_str(), stage_hotkey_callback,
						    ctx.get());
		data->stage_hotkey_ctx[i] = std::move(ctx);
	}
}

void persist_idle_zoom_factor(zoom_filter_data *data)
{
	obs_data_t *settings = obs_source_get_settings(data->context);
	obs_data_set_double(settings, "idle_zoom_factor", data->idle_stage.zoom_factor);
	obs_data_release(settings);
}

void idle_zoom_in_callback(void *data_ptr, obs_hotkey_id id, obs_hotkey_t *hotkey, bool pressed)
{
	UNUSED_PARAMETER(id);
	UNUSED_PARAMETER(hotkey);
	auto *data = static_cast<zoom_filter_data *>(data_ptr);
	data->idle_ramp_up = pressed;
	if (!pressed)
		persist_idle_zoom_factor(data);
}

void idle_zoom_out_callback(void *data_ptr, obs_hotkey_id id, obs_hotkey_t *hotkey, bool pressed)
{
	UNUSED_PARAMETER(id);
	UNUSED_PARAMETER(hotkey);
	auto *data = static_cast<zoom_filter_data *>(data_ptr);
	data->idle_ramp_down = pressed;
	if (!pressed)
		persist_idle_zoom_factor(data);
}

const char *zoom_filter_get_name(void *unused)
{
	UNUSED_PARAMETER(unused);
#ifdef ZOOMSYNC_FREE_BUILD
	return obs_module_text("ZoomSync.FilterNameFree");
#else
	return obs_module_text("ZoomSync.FilterName");
#endif
}

void zoom_filter_update(void *data_ptr, obs_data_t *settings);

void *zoom_filter_create(obs_data_t *settings, obs_source_t *source)
{
	auto *data = new zoom_filter_data();
	data->context = source;

	char *effect_path = obs_module_file("zoom-crop.effect");
	obs_enter_graphics();
	data->effect = gs_effect_create_from_file(effect_path, nullptr);
	obs_leave_graphics();
	bfree(effect_path);

	if (data->effect) {
		data->param_center = gs_effect_get_param_by_name(data->effect, "center");
		data->param_half_size = gs_effect_get_param_by_name(data->effect, "half_size");
	} else {
		obs_log(LOG_ERROR, "failed to load zoom-crop.effect");
	}

	/* Filters are private obs_source_t objects; obs_hotkey_register_source()
	 * silently refuses to register on private sources (returns
	 * OBS_INVALID_HOTKEY_ID). Register the hotkey on the filter's parent
	 * (the actual camera source) instead, lazily once it is attached -
	 * the parent is not yet set while create() is still running. See
	 * zoom_filter_video_tick(). */

	zoom_filter_update(data, settings);

	data->current_zoom_factor = data->idle_stage.zoom_factor;
	data->transition_start_zoom = data->idle_stage.zoom_factor;
	data->transition_progress = 1.0;

	return data;
}

void zoom_filter_destroy(void *data_ptr)
{
	auto *data = static_cast<zoom_filter_data *>(data_ptr);

	for (auto &stage : data->stages)
		unregister_stage_hotkey(stage);
	if (data->hotkey_idle_zoom_in != OBS_INVALID_HOTKEY_ID)
		obs_hotkey_unregister(data->hotkey_idle_zoom_in);
	if (data->hotkey_idle_zoom_out != OBS_INVALID_HOTKEY_ID)
		obs_hotkey_unregister(data->hotkey_idle_zoom_out);

	obs_enter_graphics();
	if (data->effect)
		gs_effect_destroy(data->effect);
#ifndef ZOOMSYNC_FREE_BUILD
	for (int i = 0; i < 2; i++) {
		if (data->detect_stagesurface[i])
			gs_stagesurface_destroy(data->detect_stagesurface[i]);
	}
	if (data->detect_texrender)
		gs_texrender_destroy(data->detect_texrender);
#endif
	obs_leave_graphics();

	delete data;
}

void zoom_filter_update(void *data_ptr, obs_data_t *settings)
{
	auto *data = static_cast<zoom_filter_data *>(data_ptr);

	data->idle_stage.zoom_factor = obs_data_get_double(settings, "idle_zoom_factor");
	data->idle_stage.center_tracking = obs_data_get_bool(settings, "idle_center_tracking");
	data->idle_stage.center_x = obs_data_get_double(settings, "idle_center_x");
	data->idle_stage.center_y = obs_data_get_double(settings, "idle_center_y");
	data->idle_stage.duration_sec = obs_data_get_double(settings, "idle_duration");

	data->easing_in = (int)obs_data_get_int(settings, "easing_in");
	data->easing_out = (int)obs_data_get_int(settings, "easing_out");
	data->tracking_smoothing = obs_data_get_double(settings, "tracking_smoothing");

	data->stage_count = (int)obs_data_get_int(settings, "stage_count");
	sync_stage_hotkeys(data);

	for (int i = 0; i < (int)data->stages.size(); i++) {
		std::string prefix = "stage_" + std::to_string(i + 1) + "_";
		ZoomStage &stage = data->stages[i];
		const char *name = obs_data_get_string(settings, (prefix + "name").c_str());
		stage.name = name ? name : "";
		stage.zoom_factor = obs_data_get_double(settings, (prefix + "zoom_factor").c_str());
		stage.center_tracking = obs_data_get_bool(settings, (prefix + "center_tracking").c_str());
		stage.center_x = obs_data_get_double(settings, (prefix + "center_x").c_str());
		stage.center_y = obs_data_get_double(settings, (prefix + "center_y").c_str());
		stage.duration_sec = obs_data_get_double(settings, (prefix + "duration").c_str());
	}

#ifndef ZOOMSYNC_FREE_BUILD
	bool any_tracking = any_tracking_wanted(data);

	if (any_tracking && !data->tracker) {
		char *model_path = obs_module_file("models/face_detection_yunet.onnx");
		if (model_path) {
			data->tracker = std::make_unique<FaceTracker>(std::string(model_path));
			bfree(model_path);
		} else {
			obs_log(LOG_ERROR, "face detection model not found in plugin data directory");
		}
	}
	if (data->tracker)
		data->tracker->set_smoothing(data->tracking_smoothing);
#endif
}

void zoom_filter_get_defaults(obs_data_t *settings)
{
	obs_data_set_default_double(settings, "idle_zoom_factor", 1.0);
	obs_data_set_default_bool(settings, "idle_center_tracking", false);
	obs_data_set_default_double(settings, "idle_center_x", 0.5);
	obs_data_set_default_double(settings, "idle_center_y", 0.5);
	obs_data_set_default_double(settings, "idle_duration", 0.5);

	obs_data_set_default_int(settings, "easing_in", 1);
	obs_data_set_default_int(settings, "easing_out", 1);
	obs_data_set_default_double(settings, "tracking_smoothing", 0.6);
	obs_data_set_default_bool(settings, "help_show", false);

	obs_data_set_default_int(settings, "stage_count", 1);
	for (int i = 1; i <= 8; i++) {
		std::string prefix = "stage_" + std::to_string(i) + "_";
		std::string default_name = "Stage " + std::to_string(i);
		obs_data_set_default_string(settings, (prefix + "name").c_str(), default_name.c_str());
		obs_data_set_default_double(settings, (prefix + "zoom_factor").c_str(), 2.0);
		obs_data_set_default_bool(settings, (prefix + "center_tracking").c_str(), false);
		obs_data_set_default_double(settings, (prefix + "center_x").c_str(), 0.5);
		obs_data_set_default_double(settings, (prefix + "center_y").c_str(), 0.5);
		obs_data_set_default_double(settings, (prefix + "duration").c_str(), 0.5);
	}
}

bool center_tracking_modified(obs_properties_t *props, obs_property_t *property, obs_data_t *settings)
{
	std::string name = obs_property_name(property);
	std::string suffix = "center_tracking";
	std::string prefix = name.substr(0, name.size() - suffix.size());
	bool tracking = obs_data_get_bool(settings, name.c_str());
#ifdef ZOOMSYNC_FREE_BUILD
	obs_property_set_visible(obs_properties_get(props, (prefix + "tracking_paid_notice").c_str()), tracking);
#else
	obs_property_set_visible(obs_properties_get(props, (prefix + "center_x").c_str()), !tracking);
	obs_property_set_visible(obs_properties_get(props, (prefix + "center_y").c_str()), !tracking);
#endif
	return true;
}

void add_zoom_config_group(obs_properties_t *props, const std::string &prefix, const char *group_label,
			    bool with_name_field)
{
	obs_properties_t *group = obs_properties_create();

	if (with_name_field)
		obs_properties_add_text(group, (prefix + "name").c_str(), obs_module_text("Zoom.Stage.Name"),
					 OBS_TEXT_DEFAULT);

	obs_properties_add_float_slider(group, (prefix + "zoom_factor").c_str(), obs_module_text("Zoom.Stage.Factor"),
					 1.0, 5.0, 0.1);

	obs_properties_add_float_slider(group, (prefix + "duration").c_str(), obs_module_text("Zoom.Stage.Duration"),
					 0.05, 3.0, 0.05);

	obs_property_t *tracking = obs_properties_add_bool(group, (prefix + "center_tracking").c_str(),
							     obs_module_text("Zoom.TrackingEnabled"));
	obs_property_set_modified_callback(tracking, center_tracking_modified);

#ifdef ZOOMSYNC_FREE_BUILD
	obs_property_t *paid_notice = obs_properties_add_text(
		group, (prefix + "tracking_paid_notice").c_str(), obs_module_text("Zoom.TrackingPaidOnly"), OBS_TEXT_INFO);
	obs_property_set_visible(paid_notice, false);
#endif

	obs_properties_add_float_slider(group, (prefix + "center_x").c_str(), obs_module_text("Zoom.CenterX"), 0.0,
					 1.0, 0.01);
	obs_properties_add_float_slider(group, (prefix + "center_y").c_str(), obs_module_text("Zoom.CenterY"), 0.0,
					 1.0, 0.01);

	obs_properties_add_group(props, (prefix + "group").c_str(), group_label, OBS_GROUP_NORMAL, group);
}

bool stage_count_modified(obs_properties_t *props, obs_property_t *property, obs_data_t *settings)
{
	UNUSED_PARAMETER(property);
	int count = (int)obs_data_get_int(settings, "stage_count");
	for (int i = 2; i <= 8; i++) {
		std::string group_name = "stage_" + std::to_string(i) + "_group";
		obs_property_set_visible(obs_properties_get(props, group_name.c_str()), i <= count);
	}
	return true;
}

bool help_show_modified(obs_properties_t *props, obs_property_t *property, obs_data_t *settings)
{
	UNUSED_PARAMETER(property);
	obs_property_set_visible(obs_properties_get(props, "help_info"), obs_data_get_bool(settings, "help_show"));
	return true;
}

obs_properties_t *zoom_filter_get_properties(void *data_ptr)
{
	auto *data = static_cast<zoom_filter_data *>(data_ptr);
	obs_properties_t *props = obs_properties_create();

	add_zoom_config_group(props, "idle_", obs_module_text("Zoom.Group.Idle"), false);

	obs_property_t *count =
		obs_properties_add_int_slider(props, "stage_count", obs_module_text("Zoom.StageCount"), 1, 8, 1);
	obs_property_set_modified_callback(count, stage_count_modified);

	static const char *stage_labels[8] = {
		"Zoom.Group.Stage1", "Zoom.Group.Stage2", "Zoom.Group.Stage3", "Zoom.Group.Stage4",
		"Zoom.Group.Stage5", "Zoom.Group.Stage6", "Zoom.Group.Stage7", "Zoom.Group.Stage8",
	};
	for (int i = 1; i <= 8; i++) {
		std::string prefix = "stage_" + std::to_string(i) + "_";
		add_zoom_config_group(props, prefix, obs_module_text(stage_labels[i - 1]), true);
	}

	obs_property_t *easing_in = obs_properties_add_list(props, "easing_in", obs_module_text("Zoom.EasingIn"),
							     OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	obs_property_t *easing_out = obs_properties_add_list(props, "easing_out", obs_module_text("Zoom.EasingOut"),
							      OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	for (obs_property_t *easing : {easing_in, easing_out}) {
		obs_property_list_add_int(easing, obs_module_text("Zoom.Easing.Linear"), 0);
		obs_property_list_add_int(easing, obs_module_text("Zoom.Easing.EaseInOut"), 1);
		obs_property_list_add_int(easing, obs_module_text("Zoom.Easing.EaseOut"), 2);
	}

	obs_properties_add_float_slider(props, "tracking_smoothing", obs_module_text("Zoom.TrackingSmoothing"), 0.0,
					 0.95, 0.01);

	/* Collapsible help: a toggle plus an info text that starts hidden.
	 * OBS property groups can't collapse on their own, so this fakes it. */
	obs_properties_t *help = obs_properties_create();
	obs_property_t *help_toggle = obs_properties_add_bool(help, "help_show", obs_module_text("Help.Toggle"));
	obs_property_set_modified_callback(help_toggle, help_show_modified);
	obs_property_t *help_info = obs_properties_add_text(help, "help_info", obs_module_text("Help.Text"), OBS_TEXT_INFO);
	obs_property_text_set_info_word_wrap(help_info, true);
	bool help_show = false;
	if (data && data->context) {
		obs_data_t *s = obs_source_get_settings(data->context);
		help_show = obs_data_get_bool(s, "help_show");
		obs_data_release(s);
	}
	obs_property_set_visible(help_info, help_show);
	obs_properties_add_group(props, "help_group", obs_module_text("Help.Group"), OBS_GROUP_NORMAL, help);

	obs_properties_t *about = obs_properties_create();
	obs_property_t *about_info =
		obs_properties_add_text(about, "about_info", obs_module_text("About.Text"), OBS_TEXT_INFO);
	obs_property_text_set_info_word_wrap(about_info, true);
	obs_properties_add_group(props, "about_group", obs_module_text("About.Group"), OBS_GROUP_NORMAL, about);

	return props;
}

void zoom_filter_video_tick(void *data_ptr, float seconds)
{
	auto *data = static_cast<zoom_filter_data *>(data_ptr);

	if (!data->hotkeys_initialized) {
		obs_source_t *parent = obs_filter_get_parent(data->context);
		if (parent) {
			sync_stage_hotkeys(data);
			data->hotkey_idle_zoom_in = obs_hotkey_register_source(
				parent, "zoomsync.idle_zoom_in", obs_module_text("Hotkey.IdleZoomIn"),
				idle_zoom_in_callback, data);
			data->hotkey_idle_zoom_out = obs_hotkey_register_source(
				parent, "zoomsync.idle_zoom_out", obs_module_text("Hotkey.IdleZoomOut"),
				idle_zoom_out_callback, data);
			data->hotkeys_initialized = true;
		}
	}

	const double idle_ramp_rate = 0.6; /* zoom-factor units per second */
	if (data->idle_ramp_up)
		data->idle_stage.zoom_factor =
			std::min(5.0, data->idle_stage.zoom_factor + idle_ramp_rate * double(seconds));
	if (data->idle_ramp_down)
		data->idle_stage.zoom_factor =
			std::max(1.0, data->idle_stage.zoom_factor - idle_ramp_rate * double(seconds));

	const ZoomStage &current_target =
		(data->active_stage_index == -1) ? data->idle_stage : data->stages[data->active_stage_index];

	double rate = current_target.duration_sec > 0.0 ? (1.0 / current_target.duration_sec) : 1000.0;
	data->transition_progress = std::min(1.0, data->transition_progress + double(seconds) * rate);

	int easing_mode =
		(current_target.zoom_factor > data->transition_start_zoom) ? data->easing_in : data->easing_out;
	double eased = apply_easing(data->transition_progress, easing_mode);
	data->current_zoom_factor =
		data->transition_start_zoom + eased * (current_target.zoom_factor - data->transition_start_zoom);

#ifndef ZOOMSYNC_FREE_BUILD
	if (current_target.center_tracking && data->tracker) {
		double fx, fy;
		if (data->tracker->get_center(fx, fy)) {
			data->target_center_x = fx;
			data->target_center_y = fy;
		}
	} else
#endif
	{
		data->target_center_x = current_target.center_x;
		data->target_center_y = current_target.center_y;
	}

	double tau = 0.02 + data->tracking_smoothing * 0.5;
	double alpha = 1.0 - std::exp(-double(seconds) / std::max(tau, 0.001));
	data->current_center_x += (data->target_center_x - data->current_center_x) * alpha;
	data->current_center_y += (data->target_center_y - data->current_center_y) * alpha;
}

void zoom_filter_video_render(void *data_ptr, gs_effect_t *effect)
{
	UNUSED_PARAMETER(effect);
	auto *data = static_cast<zoom_filter_data *>(data_ptr);

#ifndef ZOOMSYNC_FREE_BUILD
	maybe_run_face_detection(data);
#endif

	if (!data->effect) {
		obs_source_skip_video_filter(data->context);
		return;
	}

	if (!obs_source_process_filter_begin(data->context, GS_RGBA, OBS_ALLOW_DIRECT_RENDERING))
		return;

	/* keep the crop box fully inside the source so it never samples
	 * past the edges when the tracked/fixed center is near a border */
	double half_d = 0.5 / std::max(data->current_zoom_factor, 1.0);
	double cx_d = std::min(1.0 - half_d, std::max(half_d, data->current_center_x));
	double cy_d = std::min(1.0 - half_d, std::max(half_d, data->current_center_y));
	float half = float(half_d);
	float cx = float(cx_d);
	float cy = float(cy_d);

	struct vec2 center_vec;
	vec2_set(&center_vec, cx, cy);
	struct vec2 half_size_vec;
	vec2_set(&half_size_vec, half, half);

	gs_effect_set_vec2(data->param_center, &center_vec);
	gs_effect_set_vec2(data->param_half_size, &half_size_vec);

	obs_source_process_filter_end(data->context, data->effect, 0, 0);
}

} // namespace

void zoom_filter_register()
{
	struct obs_source_info info = {};
	info.id = "zoomsync_filter";
	info.type = OBS_SOURCE_TYPE_FILTER;
	info.output_flags = OBS_SOURCE_VIDEO;
	info.get_name = zoom_filter_get_name;
	info.create = zoom_filter_create;
	info.destroy = zoom_filter_destroy;
	info.update = zoom_filter_update;
	info.get_defaults = zoom_filter_get_defaults;
	info.get_properties = zoom_filter_get_properties;
	info.video_tick = zoom_filter_video_tick;
	info.video_render = zoom_filter_video_render;

	obs_register_source(&info);
}
