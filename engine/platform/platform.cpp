#include"platform.h"
#include "../core/log/log_system.h"
#include<SDL3/SDL.h>
namespace fairy {
	Platform::Platform() :
		window_(nullptr),
		width_(0),
		height_(0),
		title_("FairySTG") {
	}

	bool Platform::init(int fallbackWidth, int fallbackHeight) {
		if (width_ == 0 && !setWindowSize(fallbackWidth, fallbackHeight)) {
			return false;
		}
		
		if (!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO)) {
			defaultLogger().error("[Platform] 初始化 SDL 失败，{}", SDL_GetError());
			return false;
		}
		
		SDL_WindowFlags flags = 0;
		if (!windowed_) {
			flags |= SDL_WINDOW_FULLSCREEN;
		}
		
		if (resizable_) {
			flags |= SDL_WINDOW_RESIZABLE;
		}

		if (window_ = SDL_CreateWindow(title_.c_str(), width_, height_,flags); !window_) {
			defaultLogger().error("[Platform] 创建窗口失败，{}", SDL_GetError());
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
			switch (event.type) {
			case SDL_EVENT_QUIT:
				return false;
				
			case SDL_EVENT_WINDOW_RESIZED:
				defaultLogger().info("[Platform] 窗口尺寸 {} x {}", event.window.data1, event.window.data2);
				break;

			case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
				defaultLogger().info("[Platform] 像素尺寸 {} x {}", event.window.data1, event.window.data2);
				break;
			}
		}

		return true;
	}

	bool Platform::setTitle(const std::string& title) {
		if (window_ && !SDL_SetWindowTitle(window_, title.c_str())) {
			defaultLogger().error("[Platform] 设置窗口标题失败，{}", SDL_GetError());
			return false;
		}
		title_ = title;
		return true;
	}

	bool Platform::setWindowSize(int w, int h) {
		if (w <= 0 || h <= 0) {
			defaultLogger().error("[Platform] SetWindowSize 要求宽度和高度都大于 0");
			return false;
		}
		if (window_ && !SDL_SetWindowSize(window_, w, h)) {
			defaultLogger().error("[Platform] SetWindowSize 失败，{}", SDL_GetError());
			return false;
		}
		width_ = w;
		height_ = h;
		return true;
	}

	bool Platform::setWindowed(bool windowed) {
		if (window_ && !SDL_SetWindowFullscreen(window_, !windowed)) {
			defaultLogger().error("[Platform] SetWindowed 失败，{}", SDL_GetError());
			return false;
		}
		windowed_ = windowed;
		return true;
	}

	bool Platform::setResizable(bool resizable) {
		if (window_ && !SDL_SetWindowResizable(window_, resizable)) {
			defaultLogger().error("[Platform] SetResizable 失败，{}", SDL_GetError());
			return false;
		}
		resizable_ = resizable;
		return true;
	}
}
