#ifndef FAIRYSTG_H
#define FAIRYSTG_H
#include"platform/platform.h"
#include"render/render.h"

namespace fairy {
	class FairySTG {
	public:
		FairySTG() = default;
		~FairySTG() = default;
		int run(); 
		bool init();
	private:
		Platform platform_;
		Renderer renderer_;
		bool running_ = true;

		void RenderFrame(); 
		//void UpdateFrame();
	};
}

#endif