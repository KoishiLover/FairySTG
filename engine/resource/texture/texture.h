#pragma once
#ifndef TEXTURE_H
#define TEXTURE_H

#include<string>


struct SDL_GPUDevice; 
struct SDL_GPUTexture;

namespace fairy {

	class Texture {
	public:
		Texture() = default;
		Texture(Texture&& other) noexcept;
		Texture& operator=(Texture&& other) noexcept;
		~Texture();

		Texture(const Texture&) = delete;
		Texture& operator=(const Texture&) = delete;

		bool loadFromFile(SDL_GPUDevice* device, const std::string& path);

		int width() const noexcept { return width_; } 
		int height() const noexcept { return height_; }

		SDL_GPUTexture* handle() const noexcept { return texture_; }

		void reset() noexcept;

	private:
		SDL_GPUDevice* device_ = nullptr;
		SDL_GPUTexture* texture_ = nullptr;

		int width_ = 0;
		int height_ = 0;
	};
}

#endif