#pragma once

namespace fairy {

	struct GameObject;

	struct ObjectClass {
		using Callback = void(*)(GameObject& self);
		using TriggerCallback = void(*)(GameObject& self, GameObject& other);

		Callback onInit = nullptr;
		Callback onUpdate = nullptr;     //更新运动前调用
		Callback onLateUpdate = nullptr; //更新运动后调用
		Callback onRender = nullptr;
		Callback onKill = nullptr;
		Callback onDelete = nullptr;
		TriggerCallback onTrigger = nullptr;
	};
}
