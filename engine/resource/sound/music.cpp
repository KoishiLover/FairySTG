#include"music.h"
#include<algorithm>
#include<cmath>
#include<limits>
#include<memory>

namespace fairy {
	namespace {
		using AudioPtr = std::unique_ptr<MIX_Audio, decltype(&MIX_DestroyAudio)>;
		using TrackPtr = std::unique_ptr<MIX_Track, decltype(&MIX_DestroyTrack)>;
	}

	Music::~Music() {
		reset();
	}

	void Music::reset() noexcept {
		if (track_) {
			MIX_DestroyTrack(track_);
			track_ = nullptr;
		}

		loopStart_ = 0;
		loopEnd_ = 0;
	}

	bool Music::loadMusic(MIX_Mixer* mixer, const std::string& path, double loopStart, double loopEnd, bool predecode) {
		if (!mixer)
			return false;

		AudioPtr audio(
			MIX_LoadAudio(mixer, path.c_str(), predecode),
			&MIX_DestroyAudio
		);

		if (!audio) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "从路径 %s 加载音乐时失败: %s", path.c_str(), SDL_GetError());
			return false;
		}

		SDL_AudioSpec spec{};

		if (!MIX_GetAudioFormat(audio.get(), &spec)) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "从路径 %s 加载音乐时,获取资源格式失败: %s", path.c_str(), SDL_GetError());
			return false;
		}

		const Sint64 duration = MIX_GetAudioDuration(audio.get());

		Sint64 startFrame = 0;
		Sint64 endFrame = 0;

		// (0, 0) 不指定轨道循环区间，解码器仍可能处理音频自带的循环标签。
		if (loopStart != 0.0 || loopEnd != 0.0) {
			// OGG 的无限循环标签会让解码器报告无限时长，仍可指定轨道循环区间。
			const bool infinite = duration == MIX_DURATION_INFINITE;
			if (!std::isfinite(loopStart) ||
				!std::isfinite(loopEnd) ||
				loopStart < 0.0 ||
				loopStart >= loopEnd ||
				spec.freq <= 0 ||
				(!infinite && duration <= 0))
			{
				SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "从路径 %s 加载音乐时失败，循环参数或音频长度无效", path.c_str());
				return false;
			}

			const double start = std::round(loopStart * spec.freq);
			const double end = std::round(loopEnd * spec.freq);

			if (start >= end ||
				(!infinite && end > static_cast<double>(duration)) ||
				start > (std::numeric_limits<int>::max)() ||
				end >= static_cast<double>((std::numeric_limits<Sint64>::max)()))
			{
				SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "从路径加载音频 %s 时失败:音频采样帧范围无效", path.c_str());
				return false;
			}

			startFrame = static_cast<Sint64>(start);
			endFrame = static_cast<Sint64>(end);
		}

		TrackPtr track(
			MIX_CreateTrack(mixer),
			&MIX_DestroyTrack
		);
		if (!track) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "从路径 %s 加载音乐时失败,创建音频轨道失败: %s", path.c_str(), SDL_GetError());
			return false;
		}

		if (!MIX_SetTrackAudio(track.get(), audio.get())) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "从路径 %s 加载音乐时,将资源绑定到音轨失败: %s", path.c_str(), SDL_GetError());
			return false;
		}

		reset();

		loopStart_ = startFrame;
		loopEnd_ = endFrame;
		track_ = track.release();

		return true;
	}

	bool Music::play(double startSeconds) noexcept {
		if (!track_)
			return false;

		if (!std::isfinite(startSeconds) || startSeconds < 0.0) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "音乐起始时间无效: %g 秒", startSeconds);
			return false;
		}

		Sint64 startFrame = 0;
		if (startSeconds > 0.0) {
			// 借用轨道持有的音频，按音源的采样率转换时间。
			MIX_Audio* audio = MIX_GetTrackAudio(track_);
			SDL_AudioSpec spec{};
			if (!audio || !MIX_GetAudioFormat(audio, &spec) || spec.freq <= 0) {
				SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "无法获取音乐采样率");
				return false;
			}

			const Sint64 endFrame = loopEnd_ > 0 ? loopEnd_ : MIX_GetAudioDuration(audio);
			const double frame = std::round(startSeconds * spec.freq);
			// 带无限循环标签的 OGG 仍可定位，由解码器映射到文件中的循环区间。
			const bool pastEnd = endFrame != MIX_DURATION_INFINITE && frame >= static_cast<double>(endFrame);
			if (pastEnd || frame >= static_cast<double>((std::numeric_limits<Sint64>::max)())) {
				SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "音乐起始位置超出有效范围: %g 秒", startSeconds);
				return false;
			}
			startFrame = static_cast<Sint64>(frame);
		}

		const SDL_PropertiesID options = SDL_CreateProperties();

		if (!options) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "播放音乐时失败，创建播放属性失败:%s", SDL_GetError());
			return false;
		}

		bool success = SDL_SetNumberProperty(options, MIX_PROP_PLAY_LOOPS_NUMBER, -1)
			&& SDL_SetNumberProperty(options, MIX_PROP_PLAY_START_FRAME_NUMBER, startFrame);

		if (success && loopEnd_ > 0) {
			success = SDL_SetNumberProperty(options, MIX_PROP_PLAY_LOOP_START_FRAME_NUMBER, loopStart_)
				&& SDL_SetNumberProperty(options, MIX_PROP_PLAY_MAX_FRAME_NUMBER, loopEnd_);
		}

		if (success) {
			// SDL_mixer 3.2.6 重播时可能保留旧的解码数据，先清空输入缓冲。
			success = MIX_StopTrack(track_, 0) && MIX_PlayTrack(track_, options);
		}

		if (!success) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "播放音乐资源时失败:%s", SDL_GetError());
		}

		SDL_DestroyProperties(options);
		return success;
	}

	bool Music::setVolume(float volume) noexcept {
		if (!track_ || !std::isfinite(volume))
			return false;

		if (!MIX_SetTrackGain(track_, std::clamp(volume, 0.0f, 1.0f))) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "设置音乐音量失败: %s", SDL_GetError());
			return false;
		}
		return true;
	}

	bool Music::stop() noexcept {
		if (!track_)
			return false;

		if (!MIX_StopTrack(track_, 0)) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "停止音乐失败: %s", SDL_GetError());
			return false;
		}

		return true;
	}

	bool Music::pause() noexcept {
		if (!track_)
			return false;

		if (!MIX_PauseTrack(track_)) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "暂停音乐失败: %s", SDL_GetError());
			return false;
		}

		return true;
	}

	bool Music::resume() noexcept {
		if (!track_)
			return false;

		if (!MIX_ResumeTrack(track_)) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "恢复播放音乐失败: %s", SDL_GetError());
			return false;
		}

		return true;
	}

	MusicState Music::state() const noexcept {
		if (!track_)
			return MusicState::Stopped;
		if (MIX_TrackPaused(track_))
			return MusicState::Paused;
		return MIX_TrackPlaying(track_) ? MusicState::Playing : MusicState::Stopped;
	}
}
