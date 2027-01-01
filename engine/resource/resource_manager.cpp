#include "resource_manager.h"
#include<stdexcept>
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

	const Sprite* ResourceManager::findSprite(const std::string& name)const {
		const auto it = sprites_.find(name);
		return it == sprites_.end() ? nullptr : &it->second;
	}

	bool ResourceManager::setSpriteState(const std::string& name, BlendMode mode, Color color) noexcept {
		auto* sprite = findSprite(name);
		if (!sprite) {
			return false;
		}
		sprite->setState(mode, color);
		return true;

	}

	bool ResourceManager::loadSound(MIX_Mixer* mixer, const std::string& name, const std::string& path) {
		// Sound 不可移动，直接在容器节点中构造。
		auto [it, inserted] = sounds_.try_emplace(name);
		if (!inserted) {
			return true;
		}

		if (!it->second.loadFromFile(mixer, path)) {
			sounds_.erase(it);
			return false;
		}
		return true;
	}

	Sound* ResourceManager::findSound(const std::string& name) {
		const auto sound = sounds_.find(name);
		return sound == sounds_.end() ? nullptr : &sound->second;
	}

	const Sound* ResourceManager::findSound(const std::string& name) const {
		const auto sound = sounds_.find(name);
		return sound == sounds_.end() ? nullptr : &sound->second;
	}

	bool ResourceManager::loadMusic(MIX_Mixer* mixer, const std::string& name, const std::string& path,
	                                double loopStart, double loopEnd, bool predecode) {
		auto [it, inserted] = musicTracks_.try_emplace(name);
		if (!inserted) {
			return true;
		}

		if (!it->second.loadMusic(mixer, path, loopStart, loopEnd, predecode)) {
			musicTracks_.erase(it);
			return false;
		}
		return true;
	}

	Music* ResourceManager::findMusic(const std::string& name) {
		const auto music = musicTracks_.find(name);
		return music == musicTracks_.end() ? nullptr : &music->second;
	}

	const Music* ResourceManager::findMusic(const std::string& name) const {
		const auto music = musicTracks_.find(name);
		return music == musicTracks_.end() ? nullptr : &music->second;
	}

	bool ResourceManager::loadAnimation(
		const std::string& textureName,
		const std::string& name,
		SDL_FRect firstFrame,
		std::uint32_t columns,
		std::uint32_t rows,
		std::uint32_t interval
	) {
		if (animations_.contains(name))
			return true;

		const auto it = textures_.find(textureName);

		if (it == textures_.end())
			return false;

		try {
			animations_.try_emplace(name, it->second, firstFrame, columns, rows, interval);
		}
		catch (const std::invalid_argument& ) {
			return false;
		}
		catch (const std::length_error&) {
			return false;
		}
		return true;
	}

	Animation* ResourceManager::findAnimation(const std::string& name) {
		const auto it = animations_.find(name);
		return it == animations_.end() ? nullptr : &it->second;
	}
	const Animation* ResourceManager::findAnimation(const std::string& name) const {
		const auto it = animations_.find(name);
		return it == animations_.end() ? nullptr : &it->second;
	}

	bool ResourceManager::setAnimationState(
		const std::string& name,
		BlendMode mode ,
		Color color
	) noexcept {
		auto* animation = findAnimation(name);

		if (!animation)
			return false;

		animation->setState(mode, color);

		return true;
	}
}
