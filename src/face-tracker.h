#pragma once

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

/* Runs YuNet face detection on a background thread so the render/video
 * thread is never blocked by inference. Frames are submitted by copy;
 * if the worker is still busy the newest frame simply replaces the
 * pending one (older frames are dropped, detection does not need to
 * run on every single frame). */
class FaceTracker {
public:
	explicit FaceTracker(std::string model_path);
	~FaceTracker();

	FaceTracker(const FaceTracker &) = delete;
	FaceTracker &operator=(const FaceTracker &) = delete;

	/* frame_bgra must be width*height*4 bytes, tightly packed */
	void submit_frame(std::vector<uint8_t> &&frame_bgra, int width, int height);

	void set_smoothing(double smoothing);

	/* Returns true and fills cx/cy (normalized 0..1) if a face has been
	 * detected within the last kFaceLostTimeoutNs. cx/cy hold the
	 * smoothed, latest known position. Returns false (regardless of past
	 * detections) once tracking has been lost for that long, so callers
	 * fall back to their default framing instead of freezing on a stale
	 * position. */
	bool get_center(double &cx, double &cy) const;

private:
	static constexpr uint64_t kFaceLostTimeoutNs = 2'000'000'000ULL;
	/* Detections within this normalized-coordinate distance of the
	 * current smoothed center are treated as sensor noise and dropped,
	 * instead of nudging the EMA and producing visible micro-jitter. */
	static constexpr double kDeadZone = 0.01;

	void worker_main();

	std::string model_path_;

	std::thread worker_;
	std::atomic<bool> stop_{false};

	std::mutex frame_mutex_;
	std::condition_variable frame_cv_;
	std::vector<uint8_t> pending_frame_;
	int pending_width_ = 0;
	int pending_height_ = 0;
	bool has_pending_ = false;

	mutable std::mutex result_mutex_;
	bool has_result_ = false;
	double smoothed_cx_ = 0.5;
	double smoothed_cy_ = 0.5;

	std::atomic<uint64_t> last_detect_ns_{0};
	std::atomic<double> smoothing_{0.6};
};
