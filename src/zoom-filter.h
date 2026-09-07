#pragma once

#include <obs-module.h>
#include <graphics/graphics.h>

#include <memory>
#include <string>
#include <vector>

class FaceTracker;

struct ZoomStage {
	std::string name;
	double zoom_factor = 1.5;
	bool center_tracking = false;
	double center_x = 0.5;
	double center_y = 0.5;
	double duration_sec = 0.5;
	obs_hotkey_id hotkey_id = OBS_INVALID_HOTKEY_ID;
};

struct StageHotkeyCtx {
	struct zoom_filter_data *data = nullptr;
	int stage_index = 0;
};

struct zoom_filter_data {
	obs_source_t *context = nullptr;
	gs_effect_t *effect = nullptr;
	gs_eparam_t *param_center = nullptr;
	gs_eparam_t *param_half_size = nullptr;

#ifndef ZOOMSYNC_FREE_BUILD
	gs_texrender_t *detect_texrender = nullptr;
	gs_stagesurf_t *detect_stagesurface[2] = {};
	int detect_stage_index = 0;
	bool detect_stage_pending[2] = {};
	uint32_t detect_width = 0;
	uint32_t detect_height = 0;
	uint64_t last_detect_time_ns = 0;

	std::unique_ptr<FaceTracker> tracker;
#endif

	/* settings */
	ZoomStage idle_stage;
	std::vector<ZoomStage> stages;
	std::vector<std::unique_ptr<StageHotkeyCtx>> stage_hotkey_ctx;
	int stage_count = 1;
	int easing_in = 1;  /* 0 = linear, 1 = ease-in-out, 2 = ease-out */
	int easing_out = 1; /* same encoding */
	double tracking_smoothing = 0.6;

	/* hotkey lifecycle */
	bool hotkeys_initialized = false;
	obs_hotkey_id hotkey_idle_zoom_in = OBS_INVALID_HOTKEY_ID;
	obs_hotkey_id hotkey_idle_zoom_out = OBS_INVALID_HOTKEY_ID;

	/* runtime state: which stage is active, -1 = idle */
	int active_stage_index = -1;

	/* zoom-factor transition animation state */
	double transition_start_zoom = 1.0;
	double transition_progress = 0.0;

	/* hold-adjust runtime state */
	bool idle_ramp_up = false;
	bool idle_ramp_down = false;

	/* rendered state */
	double current_zoom_factor = 1.0;
	double current_center_x = 0.5;
	double current_center_y = 0.5;
	double target_center_x = 0.5;
	double target_center_y = 0.5;
};

void zoom_filter_register();
