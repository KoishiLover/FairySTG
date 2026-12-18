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

		// 先占好更新顺序，确保 onInit 中新建的子对象排在当前对象之后。
		updateList_.append(*obj);

		auto rollback = [&]() noexcept {
			updateList_.remove(*obj);
			[[maybe_unused]] const bool freed = pool_.free(id);
			assert(freed);
		};

		// 初始化期间保持 Free，回调可以直接设置 group 和 layer。
		try {
			obj->dispatchOnInit();
		}
		catch (...) {
			rollback();
			throw;
		}

		if (obj->group < 0 || obj->group >= MAX_OBJECTGROUPS || !std::isfinite(obj->layer)) {
			rollback();
			return {};
		}

		bool inserted = false;

		try {
			inserted = renderList_.insert(obj).second;
		}
		catch (const std::bad_alloc&) {
			// 与插入失败共用下方的回滚逻辑。
		}

		if (!inserted) {
			rollback();
			return {};
		}

		groupLists_[obj->group].append(*obj);
		obj->status = ObjectStatus::Active;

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

	bool GameObjectManager::setBound(double left, double right, double bottom, double top) noexcept {
		if (!std::isfinite(left) || !std::isfinite(right) ||
			!std::isfinite(bottom) || !std::isfinite(top) ||
			left >= right || bottom >= top) {
			return false;
		}

		bounds_ = Bounds{ left, right, bottom, top };
		return true;
	}

	void GameObjectManager::boundCheck() {
		if (!bounds_) {
			return;
		}

		// onDelete 中修改的边界和新创建的对象从下一轮检查起生效。
		const auto bounds = *bounds_;
		const auto* last = updateList_.last();
		for (auto* obj = updateList_.first(); obj; obj = obj->update_next) {
			if (obj->bound && obj->status != ObjectStatus::Delete && !bounds.contains(obj->x, obj->y)) {
				del(obj->id);
			}

			if (obj == last) {
				break;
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

	void GameObjectManager::clear() noexcept {
		auto* obj = updateList_.first();
		while (obj) {
			obj = freeObject(*obj);
		}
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

		if (obj->status == ObjectStatus::Free) {
			obj->group = group;
			return true;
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

		if (obj->status == ObjectStatus::Free) {
			obj->layer = layer;
			return true;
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
