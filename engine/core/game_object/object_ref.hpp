#pragma once

#include"game_object.h" 

namespace fairy {
	class ObjectRef {

		using GameObjectID = ObjectID<GameObject>;

	public:
		ObjectRef() = default;

		explicit ObjectRef(GameObject* obj) noexcept :
			object_(obj), id_(obj ? obj->id : GameObjectID{}) {}

		[[nodiscard]] GameObject* object() const noexcept {
			return isValid()? object_ : nullptr ;
		}

		[[nodiscard]] GameObjectID id() const noexcept {
			return id_;
		}

		[[nodiscard]] bool isValid() const noexcept {
			return object_ && object_->id == id_ && object_->status != ObjectStatus::Free;
		}

		[[nodiscard]] GameObject* operator->() const noexcept {
			return object();
		}

		explicit operator bool() const noexcept {
			return isValid();
		}

	private:

		GameObject* object_ = nullptr;

		GameObjectID id_ = GameObjectID{};
	};

	
}