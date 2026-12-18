#pragma once
//@author AshiyaYuki 芦屋雪

#include"vec2.h"
#include<cmath>
#include<cassert>
namespace fairy::math {
	struct OBB {
		Vec2 center{};
		Vec2 halfSize{};
		Rotation2D rotation{ 0.0 };

		[[nodiscard]] constexpr Vec2 toLocal(Vec2 point) const noexcept {
			return rotation.applyInverse(point - center);
		}

		[[nodiscard]] bool contains(Vec2 point) const noexcept {
			const Vec2 p = toLocal(point);

			return std::abs(p.x) <= halfSize.x
				&& std::abs(p.y) <= halfSize.y;
		}

		[[nodiscard]] double projectionRadius(Vec2 axis) const noexcept {
			const Vec2 localAxis = rotation.applyInverse(axis);

			return halfSize.x * std::abs(localAxis.x) + halfSize.y * std::abs(localAxis.y);
		}
	};

	struct Circle {
		Vec2 center{};
		double radius = 0.0;
	};

	struct AABB {
		Vec2 center{};
		Vec2 halfSize{};
	};

	struct Ellipse {
		Vec2 center{};
		Vec2 semiAxes{};
		Rotation2D rotation{ 0.0 };

		[[nodiscard]] constexpr Vec2 toLocal(Vec2 point) const noexcept {
			return rotation.applyInverse(point - center);
		}

		// 方向向量只做逆旋转和缩放，平移只作用于点。
		[[nodiscard]] constexpr Vec2 vectorToUnitCircle(Vec2 v) const noexcept {
			assert(semiAxes.x > 0.0 && semiAxes.y > 0.0);
			const Vec2 local = rotation.applyInverse(v);
			return { local.x / semiAxes.x, local.y / semiAxes.y };
		}

		[[nodiscard]] constexpr Vec2 toUnitCircle(Vec2 point) const noexcept {
			return vectorToUnitCircle(point - center);
		}

		[[nodiscard]] constexpr bool contains(Vec2 point) const noexcept {
			if (semiAxes.x <= 0 || semiAxes.y <= 0) {
				return false;
			}
			return lengthSquared(toUnitCircle(point)) <= 1.0;
		}
	};
}
