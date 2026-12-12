#pragma once
#include<cstdint>
#include<algorithm>
namespace fairy {
	struct Color {
		float a = 255.0f;
		float r = 255.0f;
		float g = 255.0f;
		float b = 255.0f;

		constexpr Color() noexcept = default;

		constexpr Color(float alpha, float red, float green, float blue) :
			a(std::clamp(alpha,0.0f, 255.0f)),
			r(std::clamp(red,0.0f, 255.0f)),
			g(std::clamp(green, 0.0f, 255.0f)),
			b(std::clamp(blue, 0.0f, 255.0f))
		{
		}

	};

	enum class BlendMode {
		Alpha,
		Add,
		Sub,
		Mul,
		Count
	};

		
}