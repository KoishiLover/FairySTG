#include"platform.h"
#include<SDL3/SDL.h>
namespace fairy {
	Platform::Platform() :
		window_(nullptr),
		width_(960),
		height_(540),
		title_("FairySTG") {
	}

	bool Platform::init() {
		//TODO : 初始化SDL时失败
		if (!SDL_Init(SDL_INIT_VIDEO)) {
			return false;
		}
		//TODO:创建窗口时失败
		if (window_ = SDL_CreateWindow(title_.c_str(), width_, height_,0); !window_) {
			return false;
		}
		return true;
	}
	Platform::~Platform() {
		if (window_) {
			SDL_DestroyWindow(window_);
		}
		SDL_Quit();
	}
	bool Platform::handleEvents() {
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_EVENT_QUIT) {
				return false;
			}
		}
		return true;
	}
}