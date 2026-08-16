#pragma once

#include <obs-module.h>
#include <graphics/graphics.h>

#include <memory>

class FaceTracker;

struct zoom_filter_data {
	obs_source_t *context = nullptr;
	gs_effect_t *effect = nullptr;
	gs_eparam_t *param_center = nullptr;
	gs_eparam_t *param_half_size = nullptr;

	gs_texrender_t *detect_texrender = nullptr;
	gs_stagesurf_t *detect_stagesurface[2] = {};
	int detect_stage_index = 0;
	bool detect_stage_pending[2] = {};
	uint32_t detect_width = 0;
	uint32_t detect_height = 0;
	uint64_t last_detect_time_ns = 0;

	std::unique_ptr<FaceTracker> tracker;

	obs_hotkey_id hotkey_id = OBS_INVALID_HOTKEY_ID;

	/* settings */
	double zoom_factor = 2.0;
	double idle_zoom_factor = 1.0;
	double duration_sec = 0.5;
	int easing = 0; /* 0 = linear, 1 = ease-in-out, 2 = ease-out */
	double fixed_center_x = 0.5;
	double fixed_center_y = 0.5;
	bool tracking_enabled = false;
	double tracking_smoothing = 0.6;

	/* runtime state */
	bool zoom_engaged = false;
	double zoom_progress = 0.0; /* 0 = not zoomed, 1 = fully zoomed */
	double current_zoom_factor = 1.0;
	double current_center_x = 0.5;
	double current_center_y = 0.5;
	double target_center_x = 0.5;
	double target_center_y = 0.5;
};

void zoom_filter_register();
