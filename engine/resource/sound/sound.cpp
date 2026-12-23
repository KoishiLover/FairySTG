#include"sound.h"
#include<cassert>
#include<memory>
#include<algorithm>
namespace fairy {

	namespace {
		using AudioPtr = std::unique_ptr<MIX_Audio, decltype(&MIX_DestroyAudio)>;
		using TrackPtr = std::unique_ptr<MIX_Track, decltype(&MIX_DestroyTrack)>;
	}

	bool Sound::loadFromFile(MIX_Mixer* mixer, const std::string& path) {
		if (!mixer || pendingList_) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO,
				"无法加载音效 %s :%s",
				path.c_str(),
				!mixer ? "混音器无效" : "音效处在待处理状态"
			);

			return false;
		}

		AudioPtr audio(
			MIX_LoadAudio(mixer, path.c_str(), true),
			MIX_DestroyAudio
		);

		if (!audio) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "加载音频 %s 时失败:%s",path.c_str(), SDL_GetError());
			return false;
		}

		TrackPtr track(
			MIX_CreateTrack(mixer),
			MIX_DestroyTrack
		);

		if (!track) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "创建音频 %s 的轨道时失败:%s",path.c_str(), SDL_GetError());
			return false;
		}

		if (!MIX_SetTrackAudio(track.get(), audio.get())) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "绑定音频 %s 到轨道上时失败:%s", path.c_str(), SDL_GetError());
			return false;
		}

		if (!MIX_TagTrack(track.get(), TRACK_TAG)) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "标记音效轨道 %s 失败: %s", path.c_str(), SDL_GetError());
			return false;
		}

		reset();

		track_ = track.release();

		return true;

	}

	void Sound::reset() noexcept {
		assert(!pendingList_ && "Sound is still pending!");

		if (track_)
			MIX_DestroyTrack(track_);
		track_ = nullptr;
		pauseKind_ = PauseKind::None;

		pan_ = 0.0f;
		volume_ = 1.0f;
	}

	bool Sound::queuePlay(PendingList& list, float volume, float pan) noexcept {
		if (!track_ || (pendingList_ && pendingList_ != &list))
			return false;

		// 显式重播会替换之前的暂停进度。
		if (pauseKind_ == PauseKind::Track && !stop(list))
			return false;

		pauseKind_ = PauseKind::None;
		volume_ = std::clamp(volume, 0.0f, 1.0f);
		pan_ = std::clamp(pan, -1.0f, 1.0f);

		if (!pendingList_) {
			list.append(*this);
			pendingList_ = &list;
		}

		return true;
	}

	Sound::~Sound() {
		reset();
	}

	void Sound::play(PendingList& list) noexcept {
		assert(list.first() == this);
		dequeue(list);

		const MIX_StereoGains gains{
			.left = pan_ > 0.0f ? 1.0f - pan_ : 1.0f,
			.right = pan_ < 0.0f ? 1.0f + pan_ : 1.0f
		};

		// 单轨重播前清空上一次播放的输入缓冲，避免先听到残留的音效。
		if (!MIX_StopTrack(track_, 0)
			|| !MIX_SetTrackGain(track_, volume_)
			|| !MIX_SetTrackStereo(track_, &gains)
			|| !MIX_PlayTrack(track_, 0))
		{
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "播放音效失败: %s", SDL_GetError());
		}
	}

	bool Sound::stop(PendingList& list) noexcept {
		if (!track_ || (pendingList_ && pendingList_ != &list))
			return false;

		// 同一音效可能正在播放，同时还排着一次重播请求。
		if (pendingList_) {
			dequeue(list);
		}

		// 停止后重采样缓冲区仍可能有残留采样，下次 play 会重新设置音量。
		if (!MIX_StopTrack(track_, 0) || !MIX_SetTrackGain(track_, 0.0f)) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "停止音效失败: %s", SDL_GetError());
			return false;
		}
		return clearPause();
	}

	bool Sound::pause(PendingList& list) noexcept {
		if (!track_)
			return false;
		if (pauseKind_ != PauseKind::None)
			return true;

		if (pendingList_) {
			// 保留最新请求的音量和声像，停止可能仍在播放的上一声。
			if (!stop(list))
				return false;
			pauseKind_ = PauseKind::Pending;
			return true;
		}

		if (!MIX_PauseTrack(track_)) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "暂停音效失败: %s", SDL_GetError());
			return false;
		}
		if (MIX_TrackPaused(track_)) {
			// 单独暂停的轨道只能由单独恢复操作唤醒。
			MIX_UntagTrack(track_, TRACK_TAG);
			pauseKind_ = PauseKind::Track;
			// 保存实际音量，并静音重采样缓冲区中尚未输出的采样。
			volume_ = MIX_GetTrackGain(track_);
			if (!MIX_SetTrackGain(track_, 0.0f)) {
				SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "暂停音效时静音失败: %s", SDL_GetError());
				return false;
			}
		}
		return true;
	}

	bool Sound::resume(PendingList& list) noexcept {
		if (!track_)
			return false;
		if (pauseKind_ == PauseKind::None)
			return true;
		if (pauseKind_ == PauseKind::Pending)
			return queuePlay(list, volume_, pan_);

		if (!clearPause())
			return false;
		if (!MIX_SetTrackGain(track_, volume_) || !MIX_ResumeTrack(track_)) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "恢复音效失败: %s", SDL_GetError());
			MIX_UntagTrack(track_, TRACK_TAG);
			pauseKind_ = PauseKind::Track;
			return false;
		}
		return true;
	}

	bool Sound::clearPause() noexcept {
		if (pauseKind_ == PauseKind::Track && !MIX_TagTrack(track_, TRACK_TAG)) {
			SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "恢复音效轨道标签失败: %s", SDL_GetError());
			return false;
		}
		pauseKind_ = PauseKind::None;
		return true;
	}

	SoundState Sound::state() const noexcept {
		if (!track_)
			return SoundState::Stopped;
		if (pendingList_)
			return SoundState::Pending;
		if (pauseKind_ == PauseKind::Pending || MIX_TrackPaused(track_))
			return SoundState::Paused;
		return MIX_TrackPlaying(track_) ? SoundState::Playing : SoundState::Stopped;
	}

	void Sound::dequeue(PendingList& list) noexcept {
		assert(pendingList_ == &list);

		list.remove(*this);
		pendingList_ = nullptr;
	}
}
