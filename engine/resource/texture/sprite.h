#pragma once

#include<SDL3/SDL_rect.h>

namespace fairy {
	class Texture; 

	class Sprite {
	public:
		explicit Sprite(const Texture& tex) noexcept;
		Sprite(const Texture& tex, float x, float y, float w, float h) noexcept;

		const Texture& texture() const noexcept { return texture_; }
		const SDL_FRect& rect() const noexcept { return srcRect_; }

	private:
		const Texture& texture_;
		SDL_FRect srcRect_;
	};
}