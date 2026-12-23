#pragma once

#include<SDL3_mixer/SDL_mixer.h>
#include<cstdint>
#include<string>

namespace fairy {

	enum class MusicState : std::uint8_t {
		Stopped,
		Playing,
		Paused,
	};

	class Music {
	public:
		Music() = default;
		~Music();

		Music(const Music&) = delete;
		Music& operator=(const Music&) = delete;

		Music(Music&&) = delete;
		Music& operator=(Music&&) = delete;

		bool loadMusic(MIX_Mixer* mixer, const std::string& path, double loopStart = 0.0, double loopEnd = 0.0, bool predecode = false);

		/// 从指定秒数开始播放，后续循环仍使用加载时设置的区间。
		bool play(double startSeconds = 0.0) noexcept;

		/// 设置当前音乐的音量，范围为 [0, 1]。
		bool setVolume(float volume) noexcept;

		bool stop() noexcept;

		bool pause() noexcept;

		bool resume() noexcept;

		[[nodiscard]] MusicState state() const noexcept;

	private:
		MIX_Track* track_ = nullptr;

		Sint64 loopStart_ = 0;
		Sint64 loopEnd_ = 0;

		void reset() noexcept;
	};
}
