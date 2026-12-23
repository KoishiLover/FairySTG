#ifndef PLATFORM_H
#define PLATFORM_H
#include<string>

struct SDL_Window;

namespace fairy {
	class Platform {
	public:
		Platform();

		~Platform();

		/// 未预设窗口尺寸时采用传入的备用尺寸。
		bool init(int fallbackWidth, int fallbackHeight);

		bool handleEvents();

		bool setTitle(const std::string& title);

		bool setWindowed(bool windowed);

		bool setWindowSize(const int width ,const int height);

		bool setResizable(bool resizable);

		inline SDL_Window* getWindow() { return window_; }

	private:
		SDL_Window* window_;
		
		int width_;
		
		int height_;
		
		std::string title_;

		bool windowed_ = true;

		bool resizable_ = false;
	};
}

#endif
