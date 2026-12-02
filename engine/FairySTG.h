#ifndef FAIRYSTG_H
#define FAIRYSTG_H
#include"platform/platform.h"
namespace fairy {
	class FairySTG {
	public:
		FairySTG() = default;
		~FairySTG() = default;
		int run(); 
		bool init();
	private:
		Platform platform_;
		bool running_ = true;
	};
}

#endif