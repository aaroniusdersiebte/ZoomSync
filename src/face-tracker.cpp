#include "face-tracker.h"

#include <util/base.h>
#include <util/platform.h>
#include <plugin-support.h>

#include <cmath>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect.hpp>

FaceTracker::FaceTracker(std::string model_path) : model_path_(std::move(model_path))
{
	worker_ = std::thread(&FaceTracker::worker_main, this);
}

FaceTracker::~FaceTracker()
{
	stop_.store(true);
	frame_cv_.notify_all();
	if (worker_.joinable())
		worker_.join();
}

void FaceTracker::submit_frame(std::vector<uint8_t> &&frame_bgra, int width, int height)
{
	{
		std::lock_guard<std::mutex> lock(frame_mutex_);
		pending_frame_ = std::move(frame_bgra);
		pending_width_ = width;
		pending_height_ = height;
		has_pending_ = true;
	}
	frame_cv_.notify_one();
}

void FaceTracker::set_smoothing(double smoothing)
{
	smoothing_.store(smoothing);
}

bool FaceTracker::get_center(double &cx, double &cy) const
{
	uint64_t last = last_detect_ns_.load();
	if (last == 0 || os_gettime_ns() - last > kFaceLostTimeoutNs)
		return false;

	std::lock_guard<std::mutex> lock(result_mutex_);
	if (!has_result_)
		return false;
	cx = smoothed_cx_;
	cy = smoothed_cy_;
	return true;
}

void FaceTracker::worker_main()
{
	cv::Ptr<cv::FaceDetectorYN> detector;
	try {
		detector = cv::FaceDetectorYN::create(model_path_, "", cv::Size(320, 320), 0.6f, 0.3f, 5000);
	} catch (const cv::Exception &e) {
		obs_log(LOG_ERROR, "failed to load face detection model '%s': %s", model_path_.c_str(), e.what());
		return;
	}

	cv::Size last_input_size(0, 0);

	while (!stop_.load()) {
		std::vector<uint8_t> frame_bgra;
		int width = 0;
		int height = 0;

		{
			std::unique_lock<std::mutex> lock(frame_mutex_);
			frame_cv_.wait(lock, [this] { return has_pending_ || stop_.load(); });
			if (stop_.load())
				break;

			frame_bgra = std::move(pending_frame_);
			width = pending_width_;
			height = pending_height_;
			has_pending_ = false;
		}

		if (width <= 0 || height <= 0 || frame_bgra.size() < size_t(width) * height * 4)
			continue;

		cv::Mat bgra(height, width, CV_8UC4, frame_bgra.data());
		cv::Mat bgr;
		cv::cvtColor(bgra, bgr, cv::COLOR_BGRA2BGR);

		cv::Size input_size(width, height);
		if (input_size != last_input_size) {
			detector->setInputSize(input_size);
			last_input_size = input_size;
		}

		cv::Mat faces;
		try {
			detector->detect(bgr, faces);
		} catch (const cv::Exception &e) {
			obs_log(LOG_WARNING, "face detection failed: %s", e.what());
			continue;
		}

		if (faces.rows <= 0)
			continue;

		int best_row = 0;
		float best_score = -1.0f;
		for (int i = 0; i < faces.rows; i++) {
			float score = faces.at<float>(i, 14);
			if (score > best_score) {
				best_score = score;
				best_row = i;
			}
		}

		float fx = faces.at<float>(best_row, 0);
		float fy = faces.at<float>(best_row, 1);
		float fw = faces.at<float>(best_row, 2);
		float fh = faces.at<float>(best_row, 3);

		double norm_cx = (fx + fw * 0.5) / double(width);
		double norm_cy = (fy + fh * 0.5) / double(height);
		norm_cx = std::min(1.0, std::max(0.0, norm_cx));
		norm_cy = std::min(1.0, std::max(0.0, norm_cy));

		std::lock_guard<std::mutex> lock(result_mutex_);
		if (!has_result_) {
			smoothed_cx_ = norm_cx;
			smoothed_cy_ = norm_cy;
			has_result_ = true;
		} else {
			double dx = norm_cx - smoothed_cx_;
			double dy = norm_cy - smoothed_cy_;
			if (std::sqrt(dx * dx + dy * dy) < kDeadZone) {
				last_detect_ns_.store(os_gettime_ns());
				continue;
			}
			double alpha = smoothing_.load();
			smoothed_cx_ = smoothed_cx_ * alpha + norm_cx * (1.0 - alpha);
			smoothed_cy_ = smoothed_cy_ * alpha + norm_cy * (1.0 - alpha);
		}
		last_detect_ns_.store(os_gettime_ns());
	}
}
