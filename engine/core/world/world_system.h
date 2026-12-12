#pragma once

#include<array>
#include<optional>

namespace fairy {
	struct World {
		float originalX;
		float originalY;
	};

	class WorldSystem {
	public:
		bool SetWorld(int id);
		bool AddWorld(int id, World world = {});
		const World& CurrentWorld() const noexcept;
	private:
		World defaultWorld_ = {};
		std::array<std::optional<World>, 8> worlds_{};
		int currentID_ = -1;
	};
}