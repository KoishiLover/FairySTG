#pragma once

#include<SDL3_mixer/SDL_mixer.h>
#include<cstddef>
#include<cstdint>
#include<string>
#include"../../core/container/intrusive_list.hpp"

namespace fairy {
	enum class SoundState : std::uint8_t {
		Stopped,
		Pending,
		Playing,
		Paused
	};

	class Sound {
	public:
		// 参与统一暂停和恢复的音效轨道。
		static constexpr char TRACK_TAG[] = "fairy.se";

		Sound() = default;
		~Sound();

		Sound(const Sound&) = delete;
		Sound& operator=(const Sound&) = delete;

		Sound(Sound&&) = delete;
		Sound& operator=(Sound&&) = delete;

		bool loadFromFile(MIX_Mixer* mixer, const std::string& path);

		void reset() noexcept;

		Sound* prev = nullptr;
		Sound* next = nullptr;

		using PendingList = IntrusiveList<Sound, &Sound::prev, &Sound::next>;

		bool queuePlay(PendingList& list, float volume, float pan) noexcept;
		void play(PendingList& list) noexcept;
		bool stop(PendingList& list) noexcept;
		bool pause(PendingList& list) noexcept;
		bool resume(PendingList& list) noexcept;
		[[nodiscard]] SoundState state() const noexcept;

		void dequeue(PendingList& list) noexcept;

	private:
		// 单独暂停时，区分尚未执行的播放请求和已有播放进度的轨道。
		enum class PauseKind : std::uint8_t { None, Pending, Track };
		PauseKind pauseKind_ = PauseKind::None;
		bool clearPause() noexcept;

		MIX_Track* track_ = nullptr;

		float volume_ = 1.0f;
		float pan_ = 0.0f;

		// 非空时指向所属队列，取消请求时可以校验队列归属。
		PendingList* pendingList_ = nullptr;
	};
}
