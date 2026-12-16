#pragma once

#include "game_object.h"
#include"../container/intrusive_list.hpp"
#include<cstddef> 
#include<array>
#include<set>
#include<memory_resource>
#include<compare>

namespace fairy {
	using GameObjectID = ObjectID<GameObject>;
	using UpdateList = IntrusiveList<GameObject, &GameObject::update_prev, &GameObject::update_next>;
	using GroupList = IntrusiveList<GameObject, &GameObject::group_prev, &GameObject::group_next>;

	struct LayerCompare {
		bool operator()(const GameObject* lhs, const GameObject* rhs)const noexcept {
			const auto order = std::weak_order(lhs->layer, rhs->layer);

			if (order != 0) {
				return order < 0;
			}

			return lhs->id.value < rhs->id.value;
		}
	};

	class GameObjectManager {

	static constexpr std::size_t MAX_GAMEOBJECTS = 32768;
	static constexpr std::uint8_t MAX_OBJECTGROUPS = 16;
	public:
		[[nodiscard]] GameObjectID create(const ObjectClass* objectClass = nullptr);

		[[nodiscard]] GameObject* get(GameObjectID id) noexcept;

		[[nodiscard]] const GameObject* get(GameObjectID id) const noexcept;

		[[nodiscard]] bool isValid(GameObjectID id) const noexcept;

		[[nodiscard]] std::size_t size() const noexcept;

		bool kill(GameObjectID id);
		bool revive(GameObjectID id) noexcept;
		bool del(GameObjectID id);

		void update();
		void updateMotion();
		void lateUpdate();
		void updateLast();

		void render();

		bool setGroup(GameObjectID id, int group) noexcept;
		bool setLayer(GameObjectID id, double layer)noexcept;

	private:
		ObjectPool<GameObject, MAX_GAMEOBJECTS> pool_;

		UpdateList updateList_;

		std::array<GroupList, MAX_OBJECTGROUPS> groupLists_{};

		std::pmr::unsynchronized_pool_resource memory_;

		std::pmr::set<GameObject*, LayerCompare> renderList_{&memory_};

		[[nodiscard]] GameObject* freeObject(GameObject& obj) noexcept;

		const GameObject* firstGroup(int group) const noexcept {
			if (group < 0 || group >= MAX_OBJECTGROUPS) {
				return nullptr;
			}
			return groupLists_[group].first();
		}
	};
}