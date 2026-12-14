#include "fairy_stg.h"

namespace fairy {
	bool FairySTG::init() {

		if (initialized_) {
			return false;
		}
		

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

		resources_.setSpriteState("hater.full", BlendMode::Add, Color{ 127,255,0,0 });

		worldSystem_.AddWorld(0, { renderer_.canvasWidth() *0.5f, renderer_.canvasHeight() *0.5f});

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

			UpdateFrame();

			RenderFrame();
		}

		return 0;
	}

	void FairySTG::RenderFrame() {
		if (renderer_.beginRender()) {
			//TODO 未来做性能分析处理

			worldSystem_.SetWorld(0);

			const Color color{ 127.5f, 255, 255, 255 };

			// 左侧，普通透明混合
			resources_.setSpriteState("hater.full", BlendMode::Alpha, color);

			renderer_.drawSprite(*fullSprite_, -200.0f, 0.0f);
			renderer_.drawSprite(*fullSprite_, -200.0f, 0.0f);

			// 右侧，加法混合
			resources_.setSpriteState("hater.full", BlendMode::Add, color);

			renderer_.drawSprite(*fullSprite_, 200.0f, 0.0f);
			renderer_.drawSprite(*fullSprite_, 200.0f, 0.0f);

			renderer_.endRender();
			//TODO 未来做性能分析处理
		}
	}
	void FairySTG::UpdateFrame() {

	}
}
