#include "resource_manager.h"

#include <utility>

namespace fairy {
	bool ResourceManager::loadTexture(SDL_GPUDevice* device, const std::string& name, const std::string& path) {
		if (textures_.contains(name)) {
			return true;
		}

		Texture texture;
		if (!texture.loadFromFile(device, path)) {
			return false;
		}
		textures_.try_emplace(name, std::move(texture));
		return true;
	}

	bool ResourceManager::loadSprite(const std::string& textureName, const std::string& name) {
		const auto texture = textures_.find(textureName);
		if (texture == textures_.end()) {
			return sprites_.contains(name);
		}
		sprites_.try_emplace(name, texture->second);
		return true;
	}

	bool ResourceManager::loadSprite(const std::string& textureName, const std::string& name,
	                                float x, float y, float w, float h) {
		if (sprites_.contains(name)) {
			return true;
		}

		const auto texture = textures_.find(textureName);
		if (texture == textures_.end()) {
			return false;
		}
		sprites_.try_emplace(name, texture->second, x, y, w, h);
		return true;
	}

	Sprite* ResourceManager::findSprite(const std::string& name) {
		const auto sprite = sprites_.find(name);
		return sprite == sprites_.end() ? nullptr : &sprite->second;
	}

	void ResourceManager::setSpriteState(const std::string& name, BlendMode mode, Color color) noexcept {
		auto* sprite = findSprite(name);
		if (!sprite) {
			return;
		}
		sprite->setState(mode, color);

	}
}
