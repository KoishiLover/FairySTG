#pragma once

#include<cmath>
#include<numbers>
/*
* @author AshiyaYuki 芦屋雪
*/
namespace fairy::math {

	struct Vec2 {
		double x = 0.0;
		double y = 0.0;
	};

	[[nodiscard]] constexpr Vec2 operator+ (Vec2 a, Vec2 b) noexcept{
		return { a.x + b.x , a.y + b.y };
	}

	[[nodiscard]] constexpr Vec2 operator- (Vec2 a, Vec2 b) noexcept {
		return { a.x - b.x , a.y - b.y };
	}

	[[nodiscard]] constexpr Vec2 operator* (Vec2 v, double scale) noexcept {
		return { v.x * scale , v.y * scale };
	}

	[[nodiscard]] constexpr Vec2 operator* (double scale, Vec2 v) noexcept {
		return v * scale;
	}


	[[nodiscard]] constexpr double dot(Vec2 a, Vec2 b) noexcept {
		return a.x * b.x + a.y * b.y;
	}



	[[nodiscard]] constexpr Vec2 perpCCW(Vec2 v) noexcept {
		return { -v.y , v.x };
	}

	[[nodiscard]] constexpr Vec2 perpCW(Vec2 v) noexcept {
		return { v.y, -v.x };
	}

	class Rotation2D {
	public:
		explicit Rotation2D(double radians) noexcept :
			axisX_{ std::cos(radians),std::sin(radians) }
		{

		}

		[[nodiscard]] constexpr Vec2 apply(Vec2 v) const noexcept {
			return axisX_ * v.x + perpCCW(axisX_)*v.y;
		}

		[[nodiscard]] constexpr Vec2 applyInverse(Vec2 v) const noexcept {
			return {
				dot(axisX_,v),
				dot(perpCCW(axisX_),v)
			};
		}

	private:
		Vec2 axisX_;
	};

	[[nodiscard]] constexpr double cross(Vec2 a, Vec2 b) noexcept {
		return a.x * b.y - a.y * b.x;
	}

	[[nodiscard]] constexpr double lengthSquared(Vec2 v)noexcept {
		return dot(v, v);
	}

	[[nodiscard]] constexpr double distanceSquared(Vec2 a, Vec2 b) noexcept {
		return lengthSquared(b - a);
	}

	[[nodiscard]] inline double length(Vec2 v) noexcept {
		return std::hypot(v.x, v.y);
	}

	[[nodiscard]] inline double distance(Vec2 a , Vec2 b) noexcept {
		return length(b-a);
	}

	[[nodiscard]] inline Vec2 rotate(Vec2 v, double radians) noexcept {
		return Rotation2D{ radians }.apply(v);
	}

	[[nodiscard]] inline Vec2 normalized(Vec2 v) noexcept {
		const double scale = std::fmax(std::abs(v.x), std::abs(v.y));

		if (scale == 0.0) {
			return {};
		}

		const Vec2 u = { v.x / scale , v.y / scale };

		return u * (1.0 / std::sqrt(lengthSquared(u)));
	}

	[[nodiscard]] constexpr double toRadians(double degrees) noexcept {
		return degrees * (std::numbers::pi / 180.0);
	}

	[[nodiscard]] constexpr double toDegrees(double radians) noexcept {
		return radians * (180.0 / std::numbers::pi);
	}

}
