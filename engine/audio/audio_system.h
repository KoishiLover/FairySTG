#pragma once
#include<SDL3_mixer/SDL_mixer.h>
#include"../resource/sound/sound.h"
namespace fairy {
	class AudioSystem {
	public:
		AudioSystem() = default;
		~AudioSystem();

		AudioSystem(const AudioSystem&) = delete;
		AudioSystem& operator=(const AudioSystem&) = delete;

		bool init();
		MIX_Mixer* mixer() const noexcept { return mixer_; }

		bool playSound(Sound& sound, float volume = 1.0f, float pan = 0.0f) noexcept;
		bool stopSound(Sound& sound) noexcept;
		bool pauseSound(Sound& sound) noexcept;
		bool resumeSound(Sound& sound) noexcept;

		void playAllSound();

		void clearPendingSound()noexcept;

		/// 暂停正在播放的音效，丢弃待播放请求，暂停期间不接受新请求。
		bool pauseAllSound() noexcept;

		/// 从暂停位置继续播放，不启动已停止的音效。
		bool resumeAllSound() noexcept;

	private:
		MIX_Mixer* mixer_ = nullptr;

		Sound::PendingList pendingSounds_;
		bool soundsPaused_ = false;


	};
}
