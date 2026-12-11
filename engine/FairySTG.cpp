#include"FairySTG.h"

namespace fairy {
	bool FairySTG::init() {
		if (!platform_.init()) {
			return false;
		}

		if (!renderer_.init(platform_.getWindow())) {
			return false;
		}

		if (!resources_.loadTexture(renderer_.device(), "hater", "D:\\TakumaYaya\\Workspace\\visual-studio\\STG_Engine\\assets\\test\\hater.png")
		    || !resources_.loadSprite("hater", "hater.full")) {
			return false;
		}

		fullSprite_ = resources_.findSprite("hater.full");
		if (!fullSprite_) {
			return false;
		}
		const SDL_FRect& full = fullSprite_->rect();
		const float halfWidth = full.w * 0.5f;
		if (!resources_.loadSprite("hater", "hater.rightHalf", halfWidth, 0.0f, halfWidth, full.h)) {
			return false;
		}
		rightHalfSprite_ = resources_.findSprite("hater.rightHalf");
		if (!rightHalfSprite_) {
			return false;
		}

		worldSystem_.AddWorld(0, { 480.0f,270.0f });

		return true;
	}

	int FairySTG::run() {
		if (!init()) {
			return -1;
		}
		while (running_) {
			running_ = platform_.handleEvents();
			RenderFrame();
		}
		return 0;
	}

	void FairySTG::RenderFrame() {
		if (renderer_.beginRender()) {
			//TODO 未来做性能分析处理

			worldSystem_.SetWorld(0);
			renderer_.drawSprite(*fullSprite_, -200.0f, 0.0f);
			renderer_.drawSprite(*rightHalfSprite_, 200.0f, 0.0f);

			renderer_.endRender();
			//TODO 未来做性能分析处理
		}
	}
}
