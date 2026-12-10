#include"FairySTG.h"

namespace fairy {
	bool FairySTG::init() {
		if (!platform_.init()) {
			return false;
		}

		if (!renderer_.init(platform_.getWindow())) {
			return false;
		}

		if (!testTexture_.loadFromFile(renderer_.device(), "D:\\TakumaYaya\\Workspace\\visual-studio\\STG_Engine\\assets\\test\\hater.png")) {
			return false;
		}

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

			renderer_.drawSprite(testTexture_);
	
			renderer_.endRender();
			//TODO 未来做性能分析处理
		}
	}
}