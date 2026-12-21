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
}
