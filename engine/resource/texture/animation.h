#pragma once

#include"sprite.h"
#include<cstdint>
#include<cstddef>
#include<vector>

namespace fairy {
	class Animation final : public RenderResource {
	public:
		Animation(
			const Texture& texture,
			SDL_FRect firstFrame,
			std::uint32_t columns,
			std::uint32_t rows,
			std::uint32_t interval
		);

		[[nodiscard]]
		const Sprite& frame(std::uint64_t aniTimer) const noexcept;

		[[nodiscard]]
		std::size_t frameCount() const noexcept {
			return frames_.size();
		}

		void setState(BlendMode mode, Color color = {})noexcept;

	private:
		std::vector<Sprite> frames_;
		std::uint32_t interval_;
	};
}