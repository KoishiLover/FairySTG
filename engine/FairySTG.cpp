#include"FairySTG.h"

namespace fairy {
	bool FairySTG::init() {
		if (!platform_.init()) {
			return false;
		}
		if (!renderer_.init(platform_.getWindow())) {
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
			
			renderer_.renderFrame();
		}
		return 0;
	}
}