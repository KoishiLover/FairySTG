#pragma once

#include "texture/texture.h"
#include "texture/sprite.h"

#include<string>
#include<unordered_map>

namespace fairy {

	class ResourceManager {
	public:
		// 同名纹理复用第一次成功加载的资源。
		bool loadTexture(SDL_GPUDevice* device, const std::string& name, const std::string& path);
		
		// 同名精灵保留原有纹理和裁剪区域。
		bool loadSprite(const std::string& textureName, const std::string& name);
		bool loadSprite(const std::string& textureName, const std::string& name, float x, float y, float w, float h);

		Sprite* findSprite(const std::string& name);

		void setSpriteState(const std::string& name, BlendMode mode = BlendMode::Alpha, Color color = {}) noexcept;

	private:
		std::unordered_map<std::string, Texture> textures_;
		
		std::unordered_map<std::string, Sprite> sprites_;
	};
}
