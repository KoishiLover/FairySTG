#include "fairy_stg.h"
#include "IGame.h"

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
		worldSystem_.SetWorld(0);
		initialized_ = true;
		return true;
	}

	int FairySTG::run(IGame& game) {

		if (!initialized_)
			return -1;

		if (!game.GameInit(*this))
			return -1;

		timeSystem_.reset();

		while (running_) {
			timeSystem_.tick();

			running_ = platform_.handleEvents();

			if (!running_) break;

			inputSystem_.update();
			game.UpdateFrame(*this);
			audioSystem_.playAllSound();

			if (renderer_.beginRender()) {
				game.RenderFrame(*this);
				renderer_.endRender();
			}
		}

		game.GameExit(*this);
		return 0;
	}

	FairySTG::~FairySTG() {
		audioSystem_.clearPendingSound();
	}
}
