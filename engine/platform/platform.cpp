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
		
		if (!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO)) {
			SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "初始化SDL系统失败：%s", SDL_GetError());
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
			SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "创建窗口失败：%s", SDL_GetError());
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
				SDL_Log("窗口尺寸: %d x %d",event.window.data1,event.window.data2);
				break;

			case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
				SDL_Log("像素尺寸: %d x %d",event.window.data1,event.window.data2);
				break;
			}
		}

		return true;
	}

	bool Platform::setTitle(const std::string& title) {
		if (window_ && !SDL_SetWindowTitle(window_, title.c_str())) {
			SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "设置窗口标题失败:%s", SDL_GetError());
			return false;
		}
		title_ = title;
		return true;
	}

	bool Platform::setWindowSize(int w, int h) {
		if (w <= 0 || h <= 0) {
			SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "调用函数 SetWindowSize 时出错,宽度和高度必须大于0");
			return false;
		}
		if (window_ && !SDL_SetWindowSize(window_, w, h)) {
			SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "调用函数 SetWindowSize 时出错:%s", SDL_GetError());
			return false;
		}
		width_ = w;
		height_ = h;
		return true;
	}

	bool Platform::setWindowed(bool windowed) {
		if (window_ && !SDL_SetWindowFullscreen(window_, !windowed)) {
			SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "调用函数 SetWindowed 时出错:%s", SDL_GetError());
			return false;
		}
		windowed_ = windowed;
		return true;
	}

	bool Platform::setResizable(bool resizable) {
		if (window_ && !SDL_SetWindowResizable(window_, resizable)) {
			SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "调用函数 SetResizable 时出错:%s", SDL_GetError());
			return false;
		}
		resizable_ = resizable;
		return true;
	}
}
