#pragma once

#include <cstdint>
#include"../container/object_pool.hpp"

namespace fairy {

	enum class ObjectStatus :uint8_t {
		Free,
		Active,
		Dead,
		Delete,
	};

	struct ObjectClass;

	class Sprite;

	struct GameObject {

		ObjectID<GameObject> id{};

		ObjectStatus status = ObjectStatus::Free;

		GameObject* update_next = nullptr;     
		GameObject* update_prev = nullptr;     

		GameObject* group_next = nullptr;
		GameObject* group_prev = nullptr;

		const ObjectClass* objectClass = nullptr;

		double x = 0.0;
		double y = 0.0;

		double last_x = 0.0;
		double last_y = 0.0;

		double vx = 0.0;
		double vy = 0.0;

		double ax = 0.0;
		double ay = 0.0;

		double rot = 0.0;
		double omega = 0.0;

		double vscale = 1.0;
		double hscale = 1.0;

		std::uint64_t timer = 0;
		std::uint64_t ani_timer = 0;

		double layer = 0.0;

		int group = 0;                    //[private]

		//矩形碰撞盒参数
		double a = 0.0;
		double b = 0.0;

		//圆形碰撞半径
		double r = 0.0;

		const Sprite* img = nullptr;

		std::uint8_t hide : 1 = 0;
		std::uint8_t colli : 1 = 0;
		std::uint8_t navi : 1 = 1;
		std::uint8_t bound : 1 = 1;
		std::uint8_t rect : 1 = 0;
		std::uint8_t ignore_time_stop : 1 = 0;
		std::uint8_t last_xy : 1 = 0;
		std::uint8_t resolve_move : 1 = 0;

		void reset();

		void updateMotion();

		void updateLast();

		void dispatchOnUpdate();
		
		void dispatchOnLateUpdate();

		void dispatchOnKill();

		void dispatchOnDelete();

		void dispatchOnRender();

		void dispatchOnInit();

		void dispatchOnTrigger(GameObject& other);
	};

}
