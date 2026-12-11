#include"sprite.h"
#include"texture.h"

namespace fairy {
	Sprite::Sprite(const Texture& tex) noexcept :texture_(tex) {
		srcRect_ = {
			.x = 0.0f,
			.y = 0.0f,
			.w = float(tex.width()),
			.h = float(tex.height())
		};
	}

	Sprite::Sprite(const Texture& tex, float x, float y, float w, float h) noexcept : texture_(tex){
		srcRect_ = {
			.x = x ,
			.y = y ,
			.w = w ,
			.h = h
		};
	}
}