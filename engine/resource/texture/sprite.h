#pragma once

#include"../../core/color/color.h"
#include"../render_resource.h"
#include<SDL3/SDL_rect.h>


namespace fairy {

	class Texture; 

	struct SpriteState {
		BlendMode blendMode = BlendMode::Alpha;
		Color color{};
	};

	class Sprite final : public RenderResource {
	public:
		Sprite(const Texture& tex, float x, float y, float w, float h) noexcept;

		explicit Sprite(const Texture& tex) noexcept;

		const Texture& texture() const noexcept { return texture_; }
		const SDL_FRect& rect() const noexcept { return srcRect_; }

		void setState(BlendMode mode, Color color = {}) noexcept {
			state_ = SpriteState{ mode , color };
		}

		const SpriteState& getState() const noexcept {
			return state_;
		}

	private:
		const Texture& texture_;
		SDL_FRect srcRect_;
		SpriteState state_{};
	};
}	