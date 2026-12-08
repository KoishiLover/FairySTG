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
struct SDL_GPUTexture;
struct SDL_GPUSampler;

namespace fairy {	
	class Renderer {
	public:
		Renderer() = default;
		~Renderer();
		bool init(SDL_Window* window); 
		bool beginRender(); 
		void endRender();
		void drawTriangle(); //test?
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
		SDL_GPUTexture* texture_ = nullptr;
		SDL_GPUSampler* sampler_ = nullptr;
		//一些内部调用的方法
		bool createDevice(SDL_Window* window);
		bool createSampler();
		bool createSpritePipeline(); 
		bool createGeometry();
	};
}

#endif 
