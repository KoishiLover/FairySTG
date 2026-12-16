#include"game_object_manager.h"
#include<cassert>
#include<new>
#include<cmath>
#include<utility>
namespace fairy {
	GameObjectID GameObjectManager::create(const ObjectClass* objClass) {
		GameObjectID id{};
		if (!pool_.alloc(id)) {
			return id;
		}
		
		auto obj = pool_.get(id);

		obj->reset();
		obj->id = id;
		obj->objectClass = objClass;
		obj->status = ObjectStatus::Active;

		bool inserted = false;

		try {
			inserted = renderList_.insert(obj).second;
		}
		catch (const std::bad_alloc&) {

		}

		if (!inserted) {
			obj->status = ObjectStatus::Free;
			[[maybe_unused]] const bool freed = pool_.free(id);
			assert(freed);
			return {};
		}

		updateList_.append(*obj);
		groupLists_[obj->group].append(*obj);

		return id;
	}

	GameObject* GameObjectManager::get(GameObjectID id) noexcept{
		return pool_.get(id);
	}

	const GameObject* GameObjectManager::get(GameObjectID id) const noexcept {
		return pool_.get(id);
	}

	bool GameObjectManager::isValid(GameObjectID id) const noexcept {
		return pool_.isValid(id);
	}

	std::size_t GameObjectManager::size() const noexcept {
		return pool_.size();
	}

	bool GameObjectManager::kill(GameObjectID id) {
		auto* obj = get(id);

		if (!obj || obj->status != ObjectStatus::Active) {
			return false;
		}

		obj->status = ObjectStatus::Dead;
		obj->dispatchOnKill();

		return true;
	}

	bool GameObjectManager::revive(GameObjectID id) noexcept {
		auto* obj = get(id);

		if (!obj || obj->status != ObjectStatus::Dead) {
			return false;
		}

		obj->status = ObjectStatus::Active;

		return true;
	}

	bool GameObjectManager::del(GameObjectID id) {
		auto* obj = get(id);

		if (!obj || (obj->status != ObjectStatus::Active && obj->status != ObjectStatus::Dead)) {
			return false;
		}

		obj->status = ObjectStatus::Delete;
		obj->dispatchOnDelete();

		return true;
	}

	// 回调结束后再读取后继，让本阶段新追加的对象也能参与本轮遍历。
	void GameObjectManager::update() {
		for (auto* obj = updateList_.first(); obj; obj = obj->update_next) {
			if (obj->status != ObjectStatus::Delete) {
				obj->dispatchOnUpdate();
			}
		}
	}

	void GameObjectManager::updateMotion() {
		for (auto* obj = updateList_.first(); obj; obj = obj->update_next) {
			if (obj->status != ObjectStatus::Delete) {
				obj->updateMotion();
			}
		}
	}

	void GameObjectManager::lateUpdate() {
		for (auto* obj = updateList_.first(); obj; obj = obj->update_next) {
			if (obj->status != ObjectStatus::Delete) {
				obj->dispatchOnLateUpdate();
			}
		}
	}

	GameObject* GameObjectManager::freeObject(GameObject& obj) noexcept {
		[[maybe_unused]] const auto removed = renderList_.erase(&obj);
		assert(removed == 1);

		auto* next = updateList_.remove(obj);
		groupLists_[obj.group].remove(obj);

		obj.status = ObjectStatus::Free;

		[[maybe_unused]] const bool success = pool_.free(obj.id);
		assert(success);

		return next;
	}

	void GameObjectManager::updateLast() {
		auto* obj = updateList_.first();

		while (obj) {
			if (obj->status == ObjectStatus::Delete) {
				obj = freeObject(*obj);
				continue;
			}
			obj->updateLast();
			obj = obj->update_next;
		}
	}

	bool GameObjectManager::setGroup(GameObjectID id, int group) noexcept {
		if (group < 0 || group >= MAX_OBJECTGROUPS) {
			return false;
		}

		auto* obj = get(id);

		if (!obj || obj->status == ObjectStatus::Delete) {
			return false;
		}

		if (obj->group == group) {
			return true;
		}

		groupLists_[obj->group].remove(*obj);
		groupLists_[group].append(*obj);
		obj->group = group;

		return true;
	}

	bool GameObjectManager::setLayer(GameObjectID id, double layer) noexcept {
		auto* obj = get(id);

		if (!obj || obj->status == ObjectStatus::Delete || !std::isfinite(layer)) {
			return false;
		}

		if (layer == obj->layer) {
			return true;
		}

		auto node = renderList_.extract(obj);

		if (node.empty()) {
			return false;
		}

		obj->layer = layer;

		const auto result = renderList_.insert(std::move(node));

		assert(result.inserted);

		return result.inserted;
	}

	void GameObjectManager::render() {
		for (auto* obj : renderList_) {
			if (obj->hide || obj->status == ObjectStatus::Delete) {
				continue;
			}

			obj->dispatchOnRender();
		}
	}
}
