#pragma once

#include<cstdint>

namespace fairy {
	enum class RenderResourceType : std::uint8_t {
		Sprite,
		Animation
	};

	class RenderResource {
	public:
		[[nodiscard]] constexpr RenderResourceType type() const noexcept {
			return type_;
		}

	protected:
		explicit constexpr RenderResource(RenderResourceType type) noexcept :type_(type) {}

		RenderResource(const RenderResource&) = default;

		~RenderResource() = default;

	private:
		const RenderResourceType type_;
	};
}