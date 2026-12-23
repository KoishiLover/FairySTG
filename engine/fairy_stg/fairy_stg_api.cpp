#include"fairy_stg.h"

namespace fairy {

	void FairySTG::SetTitle(const std::string& title) {
		bool ok =  platform_.setTitle(title);
	}

	void FairySTG::SetWindowSize(const int w, const int h) {
		bool ok = platform_.setWindowSize(w, h);
	}

	void FairySTG::SetWindowed(bool windowed) {
		bool ok = platform_.setWindowed(windowed);
	}

	void FairySTG::SetResizable(bool resizable) {
		bool ok = platform_.setResizable(resizable);
	}

	void FairySTG::SetResolution(int w, int h) {
		bool ok = renderer_.setResolution(w, h);
	}

	void FairySTG::SetClearColor(Color color) {
		renderer_.setClearColor(color);
	}

	void FairySTG::SetVSync(bool enabled) {
		renderer_.setVSync(enabled);
	}

	void FairySTG::SetFPS(int targetFps) {
		timeSystem_.setFps(targetFps);
	}

	double FairySTG::GetFPS() const noexcept {
		return timeSystem_.fps();
	}

	bool FairySTG::GetKeyState(KeyCode key) const noexcept {
		return inputSystem_.getKeyState(key);
	}

	bool FairySTG::GetKeyDown(KeyCode key) const noexcept {
		return inputSystem_.getKeyDown(key);
	}

	bool FairySTG::GetKeyUp(KeyCode key) const noexcept {
		return inputSystem_.getKeyUp(key);
	}

	void FairySTG::LoadSE(const std::string& se, const std::string& path) {
		if (!resources_.loadSound(audioSystem_.mixer(), se, path)) {

		}
	}

	void FairySTG::PlaySE(const std::string& se, float volume, float pan) {
		auto* sound = resources_.findSound(se);
		if (!sound || !audioSystem_.playSound(*sound,volume,pan)) {

		}
	}

	void FairySTG::StopSE(const std::string& se) {
		if (auto* sound = resources_.findSound(se)) {
			audioSystem_.stopSound(*sound);
		}
	}

	void FairySTG::PauseSE(const std::string& se) {
		if (auto* sound = resources_.findSound(se)) {
			audioSystem_.pauseSound(*sound);
		}
	}

	void FairySTG::ResumeSE(const std::string& se) {
		if (auto* sound = resources_.findSound(se)) {
			audioSystem_.resumeSound(*sound);
		}
	}

	SoundState FairySTG::GetSEState(const std::string& se) const {
		const auto* sound = resources_.findSound(se);
		return sound ? sound->state() : SoundState::Stopped;
	}

	void FairySTG::LoadBGM(const std::string& bgm, const std::string& path,
	                       double loopStart, double loopEnd, bool predecode) {
		resources_.loadMusic(audioSystem_.mixer(), bgm, path, loopStart, loopEnd, predecode);
	}

	void FairySTG::PlayBGM(const std::string& bgm, double startSeconds) {
		if (auto* music = resources_.findMusic(bgm)) {
			music->play(startSeconds);
		}
	}

	void FairySTG::StopBGM(const std::string& bgm) {
		if (auto* music = resources_.findMusic(bgm)) {
			music->stop();
		}
	}

	void FairySTG::PauseBGM(const std::string& bgm) {
		if (auto* music = resources_.findMusic(bgm)) {
			music->pause();
		}
	}

	void FairySTG::ResumeBGM(const std::string& bgm) {
		if (auto* music = resources_.findMusic(bgm)) {
			music->resume();
		}
	}

	void FairySTG::SetBGMVolume(const std::string& bgm, float volume) {
		if (auto* music = resources_.findMusic(bgm)) {
			music->setVolume(volume);
		}
	}

	MusicState FairySTG::GetBGMState(const std::string& bgm) const {
		const auto* music = resources_.findMusic(bgm);
		return music ? music->state() : MusicState::Stopped;
	}
}
