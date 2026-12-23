#include"audio_system.h"
#include<SDL3/SDL_log.h>
namespace fairy {
	bool AudioSystem::init() {
		if (mixer_)
			return true;

		if (!MIX_Init()) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "初始化音频系统失败:%s", SDL_GetError());
			return false;
		}

		mixer_ = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
		if (!mixer_) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "创建音频设备失败:%s", SDL_GetError());
			MIX_Quit();
			return false;
		}

		return true;
	}

	AudioSystem::~AudioSystem() {
		if (mixer_) {
			MIX_DestroyMixer(mixer_);
			MIX_Quit();
		}
	}

	bool AudioSystem::playSound(Sound& sound, float volume, float pan) noexcept {
		if (!mixer_ || soundsPaused_)
			return false;

		return sound.queuePlay(pendingSounds_, volume, pan);
	}

	bool AudioSystem::stopSound(Sound& sound) noexcept {
		// 暂停期间也允许停止，恢复时该轨道将保持停止。
		return mixer_ && sound.stop(pendingSounds_);
	}

	bool AudioSystem::pauseSound(Sound& sound) noexcept {
		return mixer_ && sound.pause(pendingSounds_);
	}

	bool AudioSystem::resumeSound(Sound& sound) noexcept {
		return mixer_ && !soundsPaused_ && sound.resume(pendingSounds_);
	}

	void AudioSystem::playAllSound() {
		while (auto* sound = pendingSounds_.first()) {
			sound->play(pendingSounds_);
		}
	}

	void AudioSystem::clearPendingSound()noexcept {
		while (auto* sound = pendingSounds_.first()) {
			sound->dequeue(pendingSounds_);
		}
	}

	bool AudioSystem::pauseAllSound() noexcept {
		if (!mixer_)
			return false;
		if (soundsPaused_)
			return true;

		if (!MIX_PauseTag(mixer_, Sound::TRACK_TAG)) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "暂停音效失败: %s", SDL_GetError());
			return false;
		}

		soundsPaused_ = true;
		clearPendingSound();
		return true;
	}

	bool AudioSystem::resumeAllSound() noexcept {
		if (!mixer_)
			return false;
		if (!soundsPaused_)
			return true;

		if (!MIX_ResumeTag(mixer_, Sound::TRACK_TAG)) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "恢复音效失败: %s", SDL_GetError());
			return false;
		}

		soundsPaused_ = false;
		return true;
	}
}
