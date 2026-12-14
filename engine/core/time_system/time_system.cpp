#include "time_system.h"
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_timer.h>

namespace fairy {
	void TimeSystem::reset() noexcept {
		firstTick_ = true;
		lastTime_ = 0;
		deltaTime_ = 0.0;
		fpsStartTime_ = 0;
		frameCount_ = 0;
		fps_ = 0.0;
	}

	void TimeSystem::tick() noexcept {
		if (firstTick_) {
			lastTime_ = SDL_GetTicksNS();
			fpsStartTime_ = lastTime_;
			firstTick_ = false;
			return;
		}

		const auto now = waitForNextFrame();
		updateDeltaTime(now);
		updateFPS();
	}

	void TimeSystem::setFps(int targetFps) noexcept {
		if (targetFps < 0) {
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "目标帧率不能为负数");
			return;
		}
		targetFps_ = targetFps;
	}

	std::uint64_t TimeSystem::waitForNextFrame() const noexcept {
		const auto now = SDL_GetTicksNS();
		if (targetFps_ == 0) {
			return now;
		}

		// 向上取整到纳秒，只等待上一帧尚未用完的时间。
		const std::uint64_t interval = (SDL_NS_PER_SECOND + targetFps_ - 1) / targetFps_;
		const auto elapsed = now - lastTime_;
		if (elapsed >= interval) {
			return now;
		}

		SDL_DelayPrecise(interval - elapsed);
		return SDL_GetTicksNS();
	}

	void TimeSystem::updateDeltaTime(std::uint64_t now) noexcept {
		deltaTime_ = static_cast<double>(now - lastTime_) / SDL_NS_PER_SECOND;
		lastTime_ = now;
	}

	void TimeSystem::updateFPS() noexcept {
		++frameCount_;
		const auto elapsed = lastTime_ - fpsStartTime_;
		if (elapsed >= SDL_NS_PER_SECOND) {
			fps_ = static_cast<double>(frameCount_) * SDL_NS_PER_SECOND / elapsed;
			fpsStartTime_ = lastTime_;
			frameCount_ = 0;
		}
	}
}
