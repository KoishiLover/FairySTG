#pragma once
#ifndef RENDER_H
#define RENDER_H

#include <cstdint>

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

		//@desc 绘制纹理
		void drawSprite(const Sprite& sprite, float x, float y, float rot =0.0f, float scaleX = 1.0f, float scaleY = 1.0f);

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

		SDL_GPUGraphicsPipeline* pipeline_ = nullptr;

		GeometryBuffer spriteGeometry_;

		SDL_GPUSampler* sampler_ = nullptr;

		const WorldSystem& worlds_;

		//@desc 创建GPU设备
		bool createDevice(SDL_Window* window);

		//@desc 创建采样器
		bool createSampler();

		//@desc 创建Sprite用渲染管线
		bool createSpritePipeline();

		//@desc 
		bool createGeometry();
		
	};
}

#endif
