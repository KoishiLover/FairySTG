#include"game_object.h"
#include"object_class.h"

namespace fairy {

	void GameObject::updateMotion() {
		vx += ax;
		vy += ay;

		rot += omega;

		x += vx;
		y += vy;
	}

	void GameObject::updateLast() {
		last_xy = true;
		last_x = x;
		last_y = y;
		++timer;
		++ani_timer;
	}

	void GameObject::dispatchOnUpdate() {
		if (objectClass && objectClass->onUpdate) {
			objectClass->onUpdate(*this);
		}
	}

	void GameObject::dispatchOnLateUpdate() {
		if (objectClass && objectClass->onLateUpdate) {
			objectClass->onLateUpdate(*this);
		}
	}

	void GameObject::dispatchOnKill() {
		if (objectClass && objectClass->onKill) {
			objectClass->onKill(*this);
		}
	}

	void GameObject::dispatchOnDelete() {
		if (objectClass && objectClass->onDelete) {
			objectClass->onDelete(*this);
		}
	}

	void GameObject::dispatchOnRender() {
		if (objectClass && objectClass->onRender) {
			objectClass->onRender(*this);
		}
	}

	void GameObject::dispatchOnInit() {
		if (objectClass && objectClass->onInit) {
			objectClass->onInit(*this);
		}
	}

	void GameObject::dispatchOnTrigger(GameObject& other) {
		if (objectClass && objectClass->onTrigger) {
			objectClass->onTrigger(*this, other);
		}
	}

	void GameObject::reset() {

		update_prev = update_next = nullptr;

		group_prev = group_next = nullptr;

		status = ObjectStatus::Free;

		x = y = 0.0;

		last_x = last_y = 0.0;

		vx = vy = 0.0;

		ax = ay = 0.0;

		rot = omega = 0.0;

		vscale = hscale = 1.0;

		timer = ani_timer = 0;

		layer = 0.0; group = 0;

		a = b = r = 0.0;

		img = nullptr;

		hide = colli = rect = ignore_time_stop = 0;

		last_xy = resolve_move = 0;

		navi = bound = 1;

	}
}