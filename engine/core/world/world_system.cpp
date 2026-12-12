#include "world_system.h"

namespace fairy {
	bool WorldSystem::AddWorld(int id, World world) {
		if (id < 0 || id >= static_cast<int>(worlds_.size())) {
			return false;
		}

		worlds_[id] = world;
		return true;
	}

	bool WorldSystem::SetWorld(int id) {
		if (id != -1) {
			if (id < 0 || id >= static_cast<int>(worlds_.size()) || !worlds_[id]) {
				return false;
			}
		}

		currentID_ = id;
		return true;
	}

	const World& WorldSystem::CurrentWorld() const noexcept {
		if (currentID_ == -1) {
			return defaultWorld_;
		}
		return *worlds_[currentID_];
	}
}
