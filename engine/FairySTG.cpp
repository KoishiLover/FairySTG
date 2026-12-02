#include"FairySTG.h"

namespace fairy {
	bool FairySTG::init() {
		if (!platform_.init()) {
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
		}
		return 0;
	}
}