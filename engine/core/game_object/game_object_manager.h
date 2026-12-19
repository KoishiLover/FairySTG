#pragma once

#include "game_object.h"
#include "object_class.h"
#include"../container/intrusive_list.hpp"
#include<cstddef> 
#include<array>
#include<set>
#include<memory_resource>
#include<compare>
#include<optional>
#include <vector>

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
		GameObjectManager();
		~GameObjectManager();

		/// @brief 在 onInit 中可直接设置自身的 group 和 layer，激活后请使用 setGroup 和 setLayer。
		/// @note 初始化时句柄有效，状态仍为 Free。允许嵌套创建对象，请勿在回调中启动整批更新或回收。
		[[nodiscard]] GameObjectID create(const ObjectClass* objectClass = nullptr);

		[[nodiscard]] GameObject* get(GameObjectID id) noexcept;

		[[nodiscard]] const GameObject* get(GameObjectID id) const noexcept;

		[[nodiscard]] bool isValid(GameObjectID id) const noexcept;

		[[nodiscard]] std::size_t size() const noexcept;

		bool kill(GameObjectID id);
		bool revive(GameObjectID id) noexcept;
		bool del(GameObjectID id);

		/// @brief 立即回收全部对象，使旧句柄失效，不触发 onKill 或 onDelete。
		/// @note 请在对象回调和管理器遍历结束后调用。
		void clear() noexcept;

		void update();
		void updateMotion();
		void lateUpdate();

		/// @brief 按 (x, y) 检查启用 bound 的对象，压线保留，出界调用 del()。
		/// @note 在 lateUpdate() 后、updateLast() 前调用。未设置边界时跳过检查。
		/// @note 检查期间新增的对象和边界更改从下一轮检查起生效。
		void boundCheck();

		void updateLast();

		void render();

		// 保留图层顺序和可见性检查。没有自定义 onRender 时，由调用方提供默认绘制方式。
		template<class DefaultRender>
		void render(DefaultRender&& defaultRender) {
			for (auto* obj : renderList_) {
				if (obj->hide || obj->status == ObjectStatus::Delete)
					continue;

				if (obj->objectClass && obj->objectClass->onRender)
					obj->dispatchOnRender();
				else
					defaultRender(*obj);
			}
		}

		/// @brief 设置对象坐标系下的回收边界。四条边必须有限，且左小于右、下小于上。
		/// @return 设置失败时返回 false，保留原有边界。
		bool setBound(double left, double right, double bottom, double top) noexcept;

		bool setGroup(GameObjectID id, int group) noexcept;
		bool setLayer(GameObjectID id, double layer)noexcept;

		/// @brief 检测两组对象的碰撞，只向 groupA 分发 onTrigger。同组按方向配对，跳过自身。
		/// @note 本轮缓存对象和形状，回调后的状态、碰撞开关和组号会影响后续配对。
		/// @note 回调期间请勿递归调用 collisionCheck，也不要调用 clear 或 updateLast 回收对象。
		void collisionCheck(int groupA, int groupB);
	private:
		struct CollisionEntry;

		std::vector<CollisionEntry> collisionCaches_;

		struct Bounds {
			double left;
			double right;
			double bottom;
			double top;

			bool contains(double x, double y) const noexcept {
				return x >= left && x <= right && y >= bottom && y <= top;
			}
		};

		std::optional<Bounds> bounds_;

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
