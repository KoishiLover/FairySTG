#include"animation.h"
#include"texture.h"
#include<stdexcept>

namespace fairy {
	Animation::Animation(
		const Texture& texture,
		SDL_FRect firstFrame,
		std::uint32_t columns,
		std::uint32_t rows,
		std::uint32_t interval
	)
		:RenderResource(RenderResourceType::Animation),
		interval_(interval)
	{
		if (columns == 0 || rows == 0 || interval == 0)
			throw std::invalid_argument("Animation: zero columns, rows, or interval");

		const auto [x, y, w, h] = firstFrame;

		const double right = x + static_cast<double>(w) * columns;
		const double bottom = y + static_cast<double>(h) * rows;

		if (!(x >= 0 && y >= 0 && w > 0 && h > 0 && right <= texture.width() && bottom <= texture.height()))
			throw std::invalid_argument("Animation: invalid frame grid");

		const auto count = static_cast<std::uint64_t>(columns) * rows;

		if (count > frames_.max_size())
			throw std::length_error("Animation: too many frames");

		frames_.reserve(static_cast<std::size_t>(count));

		for (std::uint32_t row = 0; row < rows; ++row) {
			for (std::uint32_t column = 0; column < columns; ++column) {
				frames_.emplace_back(texture, x + w * column, y + h * row, w, h);
			}
		}
	}

	const Sprite& Animation::frame(std::uint64_t aniTimer) const noexcept{
		const auto index = (aniTimer / interval_) % frames_.size();

		return frames_[index];
	}

	void Animation::setState(BlendMode mode, Color color) noexcept {
		for (auto& sprite : frames_) {
			sprite.setState(mode, color);
		}
	}
}