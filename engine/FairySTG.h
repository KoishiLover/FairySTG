#ifndef FAIRYSTG_H
#define FAIRYSTG_H
#include"platform/platform.h"
#include"render/render.h"
#include "resource/resource_manager.h"
#include"world/worldSystem.h"

namespace fairy {
	class FairySTG {
	public:
		FairySTG() = default;
		~FairySTG() = default;
		int run(); 
		bool init();
	private:
		Platform platform_;

		WorldSystem worldSystem_;

		Renderer renderer_{worldSystem_};

		ResourceManager resources_;
		const Sprite* fullSprite_ = nullptr;
		const Sprite* rightHalfSprite_ = nullptr;

		bool running_ = true;

		void RenderFrame(); 
		//void UpdateFrame();
	};
}

#endif
