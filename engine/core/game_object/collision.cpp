#include "game_object_manager.h"
#include "object_class.h"
#include "../../math/intersection.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace fairy {
	namespace {
		enum class ColliderType : std::uint8_t {
			Circle,
			Ellipse,
			OBB
		};

		struct CollisionData {
			ColliderType type = ColliderType::Circle;
			math::Circle boundingCircle{};
			math::Vec2 halfSize{};
			math::Rotation2D rotation{ 0.0 };

			[[nodiscard]] math::OBB asOBB() const noexcept {
				return { boundingCircle.center, halfSize, rotation };
			}

			[[nodiscard]] math::Ellipse asEllipse() const noexcept {
				return { boundingCircle.center, halfSize, rotation };
			}
		};

		[[nodiscard]] constexpr ColliderType colliderType(const GameObject& obj) noexcept {
			if (obj.rect)
				return ColliderType::OBB;

			return obj.a == obj.b ? ColliderType::Circle : ColliderType::Ellipse;
		}

		[[nodiscard]] constexpr bool canCollide(const GameObject& obj) noexcept {
			return obj.colli
				&& (obj.status == ObjectStatus::Dead || obj.status == ObjectStatus::Active);
		}

		[[nodiscard]] CollisionData makeCollisionData(const GameObject& obj) noexcept {
			const auto type = colliderType(obj);
			const math::Vec2 halfSize{ obj.a, obj.b };

			// 外接圆半径
			const double radius = type == ColliderType::OBB
				? math::length(halfSize) : std::max(obj.a, obj.b);

			const double angle = type == ColliderType::Circle ? 0.0 : math::toRadians(obj.rot);

			return {
				.type = type,
				.boundingCircle = { .center = { obj.x, obj.y }, .radius = radius },
				.halfSize = halfSize,
				.rotation = math::Rotation2D{ angle }
			};
		}

		[[nodiscard]] bool intersectsExact(const CollisionData& a, const CollisionData& b) noexcept {
			const auto testB = [&b](const auto& shapeA) noexcept {
				switch (b.type) {
				case ColliderType::Circle:
					return math::intersects(shapeA, b.boundingCircle);
				case ColliderType::Ellipse:
					return math::intersects(shapeA, b.asEllipse());
				case ColliderType::OBB:
					return math::intersects(shapeA, b.asOBB());
				}
				return false;
			};

			switch (a.type) {
			case ColliderType::Circle:
				return testB(a.boundingCircle);
			case ColliderType::Ellipse:
				return testB(a.asEllipse());
			case ColliderType::OBB:
				return testB(a.asOBB());
			}

			return false;
		}

		[[nodiscard]] bool mayOverlap(const math::Circle& a, const math::Circle& b) noexcept {
			const double reach = a.radius + b.radius;

			// 粗检测为舍入误差留出余量，避免漏掉刚好相切的对象。
			const double scale = std::max({
				reach,
				std::abs(a.center.x),
				std::abs(a.center.y),
				std::abs(b.center.x),
				std::abs(b.center.y)
			});

			const double tolerance = 8.0 * std::numeric_limits<double>::epsilon() * scale;

			const double limit = reach + tolerance;

			return math::distanceSquared(a.center, b.center) <= limit * limit;
		}

		[[nodiscard]] bool intersects(const CollisionData& a, const CollisionData& b) noexcept {
			if (a.type == ColliderType::Circle && b.type == ColliderType::Circle)
				return math::intersects(a.boundingCircle, b.boundingCircle);

			if (a.type == ColliderType::Ellipse && b.type == ColliderType::Ellipse) {
				return math::intersects(a.asEllipse(), b.asEllipse());
			}

			return mayOverlap(a.boundingCircle, b.boundingCircle) && intersectsExact(a, b);
		}
	}

	struct GameObjectManager::CollisionEntry {
		GameObjectID id;
		CollisionData data;
	};

	GameObjectManager::GameObjectManager() {
		collisionCaches_.reserve(MAX_GAMEOBJECTS);
	}

	GameObjectManager::~GameObjectManager() = default;

	void GameObjectManager::collisionCheck(int groupA, int groupB) {
		collisionCaches_.clear();

		const auto* firstA = firstGroup(groupA);
		const auto* firstB = firstGroup(groupB);

		if (!firstA || !firstB)
			return;

		const auto collect = [this](const GameObject* obj) {
			for (; obj; obj = obj->group_next) {
				if (canCollide(*obj)) {
					collisionCaches_.push_back({ obj->id, makeCollisionData(*obj) });
				}
			}
		};

		collect(firstA);

		const auto countA = collisionCaches_.size();

		if (countA == 0)
			return;

		if (groupA != groupB)
			collect(firstB);

		const std::size_t beginB = groupA == groupB ? 0 : countA;
		for (std::size_t i = 0; i < countA; ++i) {
			const auto& entryA = collisionCaches_[i];
			auto* a = get(entryA.id);

			if (!a || !canCollide(*a) || a->group != groupA || !a->objectClass || !a->objectClass->onTrigger)
				continue;

			for (std::size_t j = beginB; j < collisionCaches_.size(); ++j) {
				if (i == j)
					continue;

				const auto& entryB = collisionCaches_[j];
				auto* b = get(entryB.id);

				if (!b || !canCollide(*b) || b->group != groupB)
					continue;

				if (!intersects(entryA.data, entryB.data))
					continue;

				a->dispatchOnTrigger(*b);

				if (!canCollide(*a) || a->group != groupA)
					break;
			}
		}
	}
}
