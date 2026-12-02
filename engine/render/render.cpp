#include"render.h"
#include<SDL3/SDL_gpu.h>
#include<string>
#include<format>
namespace fairy {
	Renderer::Renderer() :
		device_(nullptr) {}
	
	Renderer::~Renderer() {
		SDL_ReleaseWindowFromGPUDevice(device_,window_);
		SDL_DestroyGPUDevice(device_);
	}

	bool Renderer::init(SDL_Window* window) {
		std::string_view log = std::format("开始初始化渲染器 Renderer");

		window_ = window;
		if (!window_) {
			log = std::format("Window窗口无效");
			return false;
		}
		//创建GPU Device
		SDL_GPUDevice* device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXIL,false,"direct3d12");
		if (!device) {
			log = std::format("创建SDL_GPUDevice时出错 : {}", SDL_GetError());
			//TODO 写入日志
			return false;
		}
		log = std::format("创建SDL_GPUDevice完成");
		//TODO 日志

		//将GPU Device 与 窗口关联起来
		if (!SDL_ClaimWindowForGPUDevice(device, window)) {
			log = std::format("将GPU Device与窗口关联时出错 : {}", SDL_GetError());
			SDL_DestroyGPUDevice(device);
			return false;
		}
		log = std::format("将GPU Device 与窗口关联完成");


		device_ = device;
		log = std::format("渲染器Renderer 初始化完成");
		return true;
	}

	void Renderer::renderFrame() {
		SDL_GPUCommandBuffer* buffer = SDL_AcquireGPUCommandBuffer(device_);
		SDL_GPUTexture* texture = NULL;
		if (!SDL_WaitAndAcquireGPUSwapchainTexture(buffer, window_, &texture, NULL, NULL)) {
			std::string_view log = std::format("{}", SDL_GetError());
			// TODO log
			return;
		}

		SDL_GPUColorTargetInfo target{};
		target.load_op = SDL_GPU_LOADOP_CLEAR;
		target.clear_color = { 0.1f,0.2f,0.4f,1.0f };
		target.texture = texture;
		target.store_op = SDL_GPU_STOREOP_STORE;

		SDL_GPURenderPass* renderPass = SDL_BeginGPURenderPass(buffer,&target,1,NULL);

		SDL_EndGPURenderPass(renderPass);
		SDL_SubmitGPUCommandBuffer(buffer);
	}
}