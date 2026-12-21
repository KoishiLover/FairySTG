#include"input_system.h"
#include<algorithm>
#include<SDL3/SDL_keyboard.h>
#include<cassert>
namespace fairy {
	void InputSystem::update() noexcept{
		previous_ = current_;
		const bool* state = SDL_GetKeyboardState(nullptr);
		std::copy_n(state, KEY_COUNT, current_.begin());
	}

	bool InputSystem::getKeyState(KeyCode key) const noexcept {
		const auto code = static_cast<std::size_t>(key);
		assert(code < KEY_COUNT && "Invalid KeyCode!");
		return code < KEY_COUNT && current_[code];
	}

	bool InputSystem::getKeyDown(KeyCode key) const noexcept {
		const auto code = static_cast<std::size_t>(key);
		assert(code < KEY_COUNT && "Invalid KeyCode!");
		return code < KEY_COUNT && !previous_[code] && current_[code];
	}

	bool InputSystem::getKeyUp(KeyCode key) const noexcept {
		const auto code = static_cast<std::size_t>(key);
		assert(code < KEY_COUNT && "Invalid KeyCode!");
		return code < KEY_COUNT && previous_[code] && !current_[code];
	}
}
