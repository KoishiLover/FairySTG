#pragma once
#ifndef RENDER_H
#define RENDER_H

struct SDL_Window;
struct SDL_GPUDevice;

namespace fairy {
	class Renderer {
	public:
		Renderer();
		~Renderer();
		bool init(SDL_Window* window); 
		void renderFrame();
	private:
		SDL_GPUDevice* device_;
		SDL_Window* window_;
	};
}

#endif 