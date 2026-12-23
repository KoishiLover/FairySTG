#include "fairy_stg.h"

namespace fairy {
	bool FairySTG::init() {
		if (initialized_) {
			return false;
		}

		const int canvasWidth = static_cast<int>(renderer_.canvasWidth());
		const int canvasHeight = static_cast<int>(renderer_.canvasHeight());
		if (!platform_.init(canvasWidth, canvasHeight)) {
			return false;
		}

		if (!audioSystem_.init()) {
			return false;
		}

		if (!renderer_.init(platform_.getWindow())) {
			return false;
		}

		worldSystem_.AddWorld(0, { renderer_.canvasWidth() * 0.5f, renderer_.canvasHeight() * 0.5f });
		initialized_ = true;
		return true;
	}

	int FairySTG::run() {

		if (!initialized_) {
			return -1;
		}

		timeSystem_.reset();

		while (running_) {
			timeSystem_.tick();

			running_ = platform_.handleEvents();

			if (!running_) break;

			inputSystem_.update();

			UpdateFrame();
			audioSystem_.playAllSound();
			RenderFrame();
		}

		return 0;
	}

	void FairySTG::RenderFrame() {
		if (!renderer_.beginRender()) {
			return;
		}

		worldSystem_.SetWorld(0);
		objects_.render([this](const GameObject& obj) {
			if (!obj.img)
				return;

			renderer_.drawSprite(*obj.img, static_cast<float>(obj.x), static_cast<float>(obj.y),
				static_cast<float>(obj.rot), static_cast<float>(obj.hscale), static_cast<float>(obj.vscale));
		});

		renderer_.endRender();
	}

	void FairySTG::UpdateFrame() {
		objects_.update();
		objects_.updateMotion();
		objects_.lateUpdate();

		// 游戏层在这里按需调用 collisionCheck，指定参与检测的分组。
		objects_.boundCheck();
		objects_.updateLast();
	}

	FairySTG::~FairySTG() {
		audioSystem_.clearPendingSound();
	}
}
