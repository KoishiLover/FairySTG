#pragma once
#include "key_code.h"
#include <array>
#include <cstddef>

namespace fairy {

	class InputSystem {
	public:
		void update() noexcept;

		[[nodiscard]] bool getKeyState(KeyCode key) const noexcept;

		[[nodiscard]] bool getKeyDown(KeyCode key) const noexcept;

		[[nodiscard]] bool getKeyUp(KeyCode key) const noexcept;

	private:
		static constexpr std::size_t KEY_COUNT = static_cast<std::size_t>(KeyCode::Count);

		std::array<bool, KEY_COUNT> current_{};
		std::array<bool, KEY_COUNT> previous_{};
	};
}
