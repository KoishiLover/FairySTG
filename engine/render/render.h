#pragma once
#ifndef RENDER_H
#define RENDER_H

#include <cstdint>
#include<array>
#include<cstddef>
#include"../core/color/color.h"

struct SDL_Window;
struct SDL_GPUDevice;
struct SDL_GPUCommandBuffer;
struct SDL_GPURenderPass;
struct SDL_GPUGraphicsPipeline;
struct SDL_GPUBuffer;
struct SDL_GPUSampler;

namespace fairy {
	class Texture;
	class Sprite;
	class WorldSystem;

	class Renderer {
	public:
		explicit Renderer(const WorldSystem& worlds);

		~Renderer();

		bool init(SDL_Window* window); 

		bool beginRender(); 

		void endRender();

		SDL_GPUDevice* device() const noexcept { return device_; }

		void drawSprite(const Sprite& sprite, float x, float y, float rot =0.0f, float scaleX = 1.0f, float scaleY = 1.0f);

		bool setResolution(int width, int height);

		bool setVSync(bool vsync);

		void setClearColor(Color color)noexcept;

		float canvasWidth()const noexcept { return canvasWidth_; }

		float canvasHeight() const noexcept { return canvasHeight_; }


	private:
		struct GeometryBuffer {
			SDL_GPUBuffer* vertexBuffer = nullptr;
			SDL_GPUBuffer* indexBuffer = nullptr;
			std::uint32_t indexCount = 0;
		};

		SDL_GPUDevice* device_ = nullptr;

		SDL_Window* window_ = nullptr;

		SDL_GPUCommandBuffer* commandBuffer_ = nullptr;

		SDL_GPURenderPass* renderPass_ = nullptr;

		std::array<SDL_GPUGraphicsPipeline*, static_cast<std::size_t>(BlendMode::Count)> spritePipelines_{};

		GeometryBuffer spriteGeometry_;

		SDL_GPUSampler* sampler_ = nullptr;

		const WorldSystem& worlds_;

		Color clearColor_{ 255,0,0,0 };

		float canvasWidth_ = 960.0f;

		float canvasHeight_ = 540.0f;

		bool vsync_ = false;

		//@brief 创建GPU设备
		bool createDevice(SDL_Window* window);

		//@brief 创建采样器
		bool createSampler();

		//@brief 创建Sprite用渲染管线
		bool createSpritePipeline();

		//@brief 
		bool createGeometry();
		
	};
}

#endif
