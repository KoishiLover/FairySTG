#ifndef PLATFORM_H
#define PLATFORM_H
#include<string>

struct SDL_Window;

namespace fairy {
	class Platform {
	public:
		Platform();
		~Platform();
		bool init();
		bool handleEvents();
		inline SDL_Window* getWindow() { return window_; }
	private:
		SDL_Window* window_;
		int width_;
		int height_;
		std::string title_;
	};
}

#endif