#pragma once

#include "texture/texture.h"
#include "texture/sprite.h"
#include "sound/sound.h"
#include "sound/music.h"
#include "texture/animation.h"

#include<string>
#include<unordered_map>
#include<cstdint>

namespace fairy {

	class ResourceManager {
	public:
		// 同名纹理复用第一次成功加载的资源。
		bool loadTexture(SDL_GPUDevice* device, const std::string& name, const std::string& path);
		
		// 同名精灵保留原有纹理和裁剪区域。
		bool loadSprite(const std::string& textureName, const std::string& name);
		bool loadSprite(const std::string& textureName, const std::string& name, float x, float y, float w, float h);

		Sprite* findSprite(const std::string& name);

		const Sprite* findSprite(const std::string& name) const;

		bool setSpriteState(const std::string& name, BlendMode mode = BlendMode::Alpha, Color color = {}) noexcept;

		bool loadAnimation(
			const std::string& textureName,
			const std::string& name,
			SDL_FRect firstFrame,
			std::uint32_t columns,
			std::uint32_t rows,
			std::uint32_t interval
		);

		Animation* findAnimation(const std::string& name);

		const Animation* findAnimation(const std::string& name)const;

		bool setAnimationState(
			const std::string& name,
			BlendMode mode = BlendMode::Alpha,
			Color color = {}
		)noexcept;

		// 同名音效复用首次加载成功的轨道，混音器须比音效存活更久。
		bool loadSound(MIX_Mixer* mixer, const std::string& name, const std::string& path);
		Sound* findSound(const std::string& name);
		const Sound* findSound(const std::string& name) const;

		/// 同名音乐复用首次成功加载的轨道及循环区间。循环时间以秒计，均为 0 时不指定轨道循环区间。
		bool loadMusic(MIX_Mixer* mixer, const std::string& name, const std::string& path,
		               double loopStart = 0.0, double loopEnd = 0.0, bool predecode = false);
		Music* findMusic(const std::string& name);
		const Music* findMusic(const std::string& name) const;

	private:
		std::unordered_map<std::string, Texture> textures_;
		
		std::unordered_map<std::string, Sprite> sprites_;

		std::unordered_map<std::string, Animation> animations_;

		std::unordered_map<std::string, Sound> sounds_;
		std::unordered_map<std::string, Music> musicTracks_;
	};
}
