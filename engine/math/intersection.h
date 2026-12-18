#pragma once

#include"geometry.h"
#include<cassert>
#include<algorithm>
#include<limits>
#include<tuple>
namespace fairy::math {
	namespace detail {
		[[nodiscard]] inline bool overlapOnAxis(const OBB& a, const OBB& b, Vec2 axis) noexcept {
			const Vec2 delta = b.center - a.center;

			const double centerDistance = std::abs(dot(delta, axis));

			const double reach = (a.projectionRadius(axis) + b.projectionRadius(axis));

			return centerDistance <= reach;
		}

		[[nodiscard]] inline Vec2 closestPointOnEllipse(Vec2 p, Vec2 semiAxes)noexcept {
			const double a = semiAxes.x;
			const double b = semiAxes.y;

			assert(a > 0.0 && b > 0.0);

			//点位于椭圆内部或边界
			if (lengthSquared({ p.x / a, p.y / b }) <= 1.0) {
				return p;
			}

			const double ax = a * p.x;
			const double by = b * p.y;

			double lo = 0.0;
			double hi = std::abs(ax) + std::abs(by);

			for (int i = 0;i < 64; ++i) {
				const double t = lo + (hi - lo) * 0.5;

				if (t == lo || t == hi)
					break;

				const Vec2 u{ ax / (a * a + t),by / (b * b + t) };

				if (lengthSquared(u) > 1.0)
					lo = t;
				else
					hi = t;
			}

			return {
				a * ax / (a * a + hi),b * by / (b * b + hi)
			};
		}

		// 变换后的椭圆边界为 center + u*cos(t) + v*sin(t)，u 和 v 未必垂直。
		[[nodiscard]] inline bool ellipseIntersectsUnitCircle(
			Vec2 center, Vec2 u, Vec2 v, double tolerance) noexcept {
			// M = [u v]。M * M^T 的特征向量是主轴，特征值是半轴长度的平方。
			const double xx = u.x * u.x + v.x * v.x;
			const double yy = u.y * u.y + v.y * v.y;
			const double xy = u.x * u.y + v.x * v.y;
			const double halfDiff = (xx - yy) * 0.5;
			const double gap = std::hypot(halfDiff, xy);
			const double major = std::sqrt((xx + yy) * 0.5 + gap);

			const double radius = 1.0 + tolerance;
			if (gap == 0.0) {
				// 两个特征值相同，变换后的形状也是圆。
				const double reach = major + radius;
				return lengthSquared(center) <= reach * reach;
			}

			// 用半轴乘积 |det(M)| 求短半轴，避免两个接近的数相减。
			const double minor = std::abs(cross(u, v)) / major;
			// 两个表达式都沿长轴，选不易发生相消的那个。
			const Vec2 axis = normalized(halfDiff >= 0.0
				? Vec2{ gap + halfDiff, xy }
				: Vec2{ xy, gap - halfDiff });

			// 在主轴坐标系中先检查外接矩形，排除后就不必求最近点。
			const Vec2 p{ -dot(center, axis), -dot(center, perpCCW(axis)) };
			if (std::abs(p.x) > major + radius || std::abs(p.y) > minor + radius)
				return false;

			// 极扁的椭圆若因舍入丢失短轴，就按长轴线段处理。
			const Vec2 closest = minor > 0.0
				? closestPointOnEllipse(p, { major, minor })
				: Vec2{ std::clamp(p.x, -major, major), 0.0 };
			return distanceSquared(p, closest) <= radius * radius;
		}

		[[nodiscard]] constexpr bool segmentIntersectsUnitCircle(Vec2 a, Vec2 b) noexcept{
			const Vec2 ab = b - a;
			const double lenSq = lengthSquared(ab);

			//线段退化为一点
			if (lenSq == 0.0)
				return lengthSquared(a) <= 1.0;

			//求投影参数
			const double t = std::clamp(-dot(a, ab) / lenSq, 0.0, 1.0);

			//求线段上到原点最近的点
			const Vec2 closest = a + ab * t;
			return  lengthSquared(closest) <= 1.0;
		}
	}

	[[nodiscard]] constexpr bool intersects(const Circle& a, const Circle& b)noexcept {
		assert(a.radius >= 0.0 && b.radius >= 0.0);

		const double radiusSum = a.radius + b.radius;

		return distanceSquared(a.center, b.center) <= radiusSum*radiusSum;
	}

	[[nodiscard]] constexpr bool intersects(const AABB& a, const AABB& b)noexcept {
		assert(a.halfSize.x >= 0.0 && a.halfSize.y >= 0.0);
		assert(b.halfSize.x >= 0.0 && b.halfSize.y >= 0.0);

		const Vec2 delta = b.center - a.center;
		const Vec2 reach = a.halfSize + b.halfSize;

		return -reach.x <= delta.x && delta.x <= reach.x
			&& -reach.y <= delta.y && delta.y <= reach.y;
	}

	[[nodiscard]] constexpr bool intersects(const AABB& box, const Circle& circle)noexcept {
		assert(box.halfSize.x >= 0 && box.halfSize.y >= 0);
		assert(circle.radius >= 0);

		const Vec2 min = box.center - box.halfSize;
		const Vec2 max = box.center + box.halfSize;

		const Vec2 closest{
			std::clamp(circle.center.x , min.x ,max.x),
			std::clamp(circle.center.y ,min.y , max.y)
		};

		return  distanceSquared(circle.center, closest) <= circle.radius * circle.radius;
	}

	[[nodiscard]] constexpr bool intersects(const Circle& circle, const AABB& box) noexcept {
		return intersects(box, circle);
	}

	[[nodiscard]] constexpr bool intersects(const OBB& box, const Circle& circle) noexcept {
		const AABB localBox = { {}, box.halfSize };

		const Circle localCircle = {
			box.toLocal(circle.center),
			circle.radius
		};

		return intersects(localBox, localCircle);
	}

	[[nodiscard]] constexpr bool intersects(const Circle& circle, const OBB& box) noexcept {
		return intersects(box, circle);
	}

	[[nodiscard]] inline bool intersects(const OBB& a, const OBB& b) noexcept {
		assert(a.halfSize.x >= 0.0 && a.halfSize.y >= 0.0);
		assert(b.halfSize.x >= 0.0 && b.halfSize.y >= 0.0);

		const Vec2 ax = a.rotation.apply({ 1.0,0.0 });
		const Vec2 bx = b.rotation.apply({ 1.0,0.0 });

		return detail::overlapOnAxis(a, b, ax)
			&& detail::overlapOnAxis(a, b, perpCCW(ax))
			&& detail::overlapOnAxis(a, b, bx)
			&& detail::overlapOnAxis(a, b, perpCCW(bx));
	}

	[[nodiscard]] inline bool intersects(const AABB& a, const OBB& b)noexcept {
		return intersects(OBB{ a.center, a.halfSize }, b);
	}

	[[nodiscard]] inline bool intersects(const OBB& a, const AABB& b)noexcept {
		return intersects(b,a);
	}

	[[nodiscard]] inline bool intersects(const Ellipse& ellipse, const Circle& circle) noexcept {
		const Vec2 axes = ellipse.semiAxes;

		if (axes.x <= 0.0 || axes.y <= 0.0)
			return false;

		//转化到椭圆的坐标系
		const Circle local{
			ellipse.toLocal(circle.center),
			circle.radius
		};
		// 外接矩形快速排除
		if (!intersects(AABB{ {},axes }, local))
			return false;

		//计算最近点
		const Vec2 closest = detail::closestPointOnEllipse(local.center, axes);

		return distanceSquared(local.center, closest) <= local.radius * local.radius;
	}

	[[nodiscard]] inline bool intersects(const Circle& circle, const Ellipse& ellipse) noexcept {
		return intersects(ellipse, circle);
	}

	[[nodiscard]] inline bool intersects(
		const Ellipse& ellipse, const OBB& box) noexcept {

		assert(box.halfSize.x >= 0.0 && box.halfSize.y >= 0.0);

		if (ellipse.semiAxes.x <= 0.0 || ellipse.semiAxes.y <= 0.0)
			return false;

		// 椭圆中心位于矩形内部
		if (box.contains(ellipse.center))
			return true;

		// 获取旋转后的半宽、半高向量
		const Vec2 x = box.rotation.apply({ box.halfSize.x, 0.0 });
		const Vec2 y = box.rotation.apply({ 0.0, box.halfSize.y });

		// 将四个顶点转换到单位圆坐标系
		const Vec2 p0 = ellipse.toUnitCircle(box.center - x - y);
		const Vec2 p1 = ellipse.toUnitCircle(box.center + x - y);
		const Vec2 p2 = ellipse.toUnitCircle(box.center + x + y);
		const Vec2 p3 = ellipse.toUnitCircle(box.center - x + y);

		// 检测四条边
		return detail::segmentIntersectsUnitCircle(p0, p1)
			|| detail::segmentIntersectsUnitCircle(p1, p2)
			|| detail::segmentIntersectsUnitCircle(p2, p3)
			|| detail::segmentIntersectsUnitCircle(p3, p0);
	}
	[[nodiscard]] inline bool intersects(
		const OBB& box, const Ellipse& ellipse) noexcept {
		return intersects(ellipse, box);
	}

	[[nodiscard]] inline bool intersects(
		const Ellipse& ellipse, const AABB& box) noexcept {
		return intersects(ellipse, OBB{ box.center, box.halfSize });
	}

	[[nodiscard]] inline bool intersects(
		const AABB& box, const Ellipse& ellipse) noexcept {
		return intersects(ellipse, box);
	}

	[[nodiscard]] inline bool intersects(const Ellipse& a, const Ellipse& b) noexcept {
		const double minA = std::min(a.semiAxes.x, a.semiAxes.y);
		const double minB = std::min(b.semiAxes.x, b.semiAxes.y);
		if (minA <= 0.0 || minB <= 0.0)
			return false;

		// 外接圆和最终距离判断都要给相切时的浮点舍入留出余量。
		const double reach = std::max(a.semiAxes.x, a.semiAxes.y)
			+ std::max(b.semiAxes.x, b.semiAxes.y);
		const double scale = std::max({ reach, std::abs(a.center.x), std::abs(a.center.y),
			std::abs(b.center.x), std::abs(b.center.y) });
		const double tolerance = 8.0 * std::numeric_limits<double>::epsilon() * scale;
		if (distanceSquared(a.center, b.center) > (reach + tolerance) * (reach + tolerance))
			return false;

		// 选短半轴较大的椭圆做单位圆，减小缩放误差。相等时按中心排序，保证交换参数后结果一致。
		const bool useB = std::tie(minA, a.center.x, a.center.y) < std::tie(minB, b.center.x, b.center.y);
		const Ellipse& unit = useB ? b : a;
		const Ellipse& other = useB ? a : b;
		const Vec2 center = unit.toUnitCircle(other.center);
		if (lengthSquared(center) <= 1.0)
			return true;

		const Vec2 u = unit.vectorToUnitCircle(other.rotation.apply({ other.semiAxes.x, 0.0 }));
		const Vec2 v = unit.vectorToUnitCircle(other.rotation.apply({ 0.0, other.semiAxes.y }));
		return detail::ellipseIntersectsUnitCircle(center, u, v, tolerance / std::max(minA, minB));
	}
}
