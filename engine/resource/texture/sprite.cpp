#include"sprite.h"
#include"texture.h"

namespace fairy {
	Sprite::Sprite(const Texture& tex, float x, float y, float w, float h) noexcept :
		RenderResource(RenderResourceType::Sprite),
		texture_(tex),
		srcRect_{ .x = x,.y = y, .w = w, .h = h } {
	}

	Sprite::Sprite(const Texture& tex) noexcept :Sprite(
		tex, 0.0f, 0.0f, static_cast<float>(tex.width()), static_cast<float>(tex.height())) {
	}
}