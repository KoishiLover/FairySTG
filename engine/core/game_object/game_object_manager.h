#pragma once

#include "game_object.h"
#include"../container/intrusive_list.hpp"
#include<cstddef> 

namespace fairy {
	using GameObjectID = ObjectID<GameObject>;
	using UpdateList = IntrusiveList<GameObject, &GameObject::update_prev, &GameObject::update_next>;
	using GroupList = IntrusiveList<GameObject, &GameObject::group_prev, &GameObject::group_next>;

	class GameObjectManager {

	static constexpr std::size_t MAX_GAMEOBJECTS = 32768;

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



	private:
		ObjectPool<GameObject, MAX_GAMEOBJECTS> pool_;

		UpdateList updateList_;

		[[nodiscard]] GameObject* freeObject(GameObject& obj) noexcept;
	};
}