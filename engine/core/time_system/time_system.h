#pragma once

#include <cstdint>

namespace fairy {
	class TimeSystem {
	public:
		/// 清空统计并保留目标帧率，下一次 tick 建立计时起点。
		void reset() noexcept;

		/// 每轮主循环开始时调用一次，包含上一帧的耗时和限帧等待。
		void tick() noexcept;

		/// 相邻两次循环开始之间的秒数，首帧为零。
		double deltaTime() const noexcept { return deltaTime_; }

		/// 最近一个完整统计周期的主循环平均帧率。
		double fps() const noexcept { return fps_; }

		/// 设置帧率上限，0 表示不限帧。
		void setFps(int targetFps) noexcept;

	private:
		std::uint64_t waitForNextFrame() const noexcept;
		void updateDeltaTime(std::uint64_t now) noexcept;
		void updateFPS() noexcept;

		int targetFps_ = 60;
		bool firstTick_ = true;
		std::uint64_t lastTime_ = 0;
		double deltaTime_ = 0.0;

		std::uint64_t fpsStartTime_ = 0;
		std::uint32_t frameCount_ = 0;
		double fps_ = 0.0;
	};
}
