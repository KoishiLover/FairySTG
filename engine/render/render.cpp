#include"render.h"
#include"shader/triangleVS.h"
#include"shader/trianglePS.h"
#include<SDL3/SDL_gpu.h>
#include<SDL3/SDL_log.h>
#include<string>
#include<format>
namespace fairy {
	Renderer::~Renderer() {
		if (device_) {
			if (pipeline_) {
				SDL_ReleaseGPUGraphicsPipeline(device_, pipeline_);
			}
			SDL_ReleaseWindowFromGPUDevice(device_, window_);
			SDL_DestroyGPUDevice(device_);
		}
	}

	bool Renderer::init(SDL_Window* window) {
	
		//TODO std::format("开始初始化渲染器 Renderer");
		window_ = window;
		if (!window_) {
			//TODO std::format("Window窗口无效");
			SDL_LogError(SDL_LOG_CATEGORY_RENDER, "初始化渲染器失败：窗口指针为空");
			return false;
		}

		SDL_GPUDevice* device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXIL,false,"direct3d12");
		if (!device) {
			//TODO std::format("创建SDL_GPUDevice时出错 : {}", SDL_GetError());
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "创建 GPU 设备失败：%s", SDL_GetError());
			return false;
		}
		//TODO std::format("创建SDL_GPUDevice完成");


		//将GPU Device 与 窗口关联起来
		if (!SDL_ClaimWindowForGPUDevice(device, window)) {
			//TODO std::format("将GPU Device与窗口关联时出错 : {}", SDL_GetError());
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "将窗口关联到 GPU 设备失败：%s", SDL_GetError());
			SDL_DestroyGPUDevice(device);
			return false;
		}
		//TODO std::format("将GPU Device 与窗口关联完成");

		device_ = device;
		if (!createTrianglePipeline()) {
			return false;
		}
		//TODO std::format("渲染器Renderer 初始化完成");
		return true;
	}

	bool Renderer::createTrianglePipeline() {
		SDL_GPUShaderCreateInfo vsInfo{};
		vsInfo.code = triangleVS; 
		vsInfo.code_size = sizeof(triangleVS);
		vsInfo.entrypoint = "VSMain";
		vsInfo.format = SDL_GPU_SHADERFORMAT_DXIL;
		vsInfo.stage = SDL_GPU_SHADERSTAGE_VERTEX;
		SDL_GPUShader* vs = SDL_CreateGPUShader(device_,&vsInfo);
		if (!vs) {
			//todo : log
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "创建顶点着色器 VSMain 失败：%s", SDL_GetError());
			return false;
		}
		SDL_GPUShaderCreateInfo psInfo{};
		psInfo.code = trianglePS;
		psInfo.code_size = sizeof(trianglePS);
		psInfo.entrypoint = "PSMain";
		psInfo.format = SDL_GPU_SHADERFORMAT_DXIL;
		psInfo.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
		SDL_GPUShader* ps = SDL_CreateGPUShader(device_, &psInfo);
		if (!ps) {
			//todo : log
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "创建像素着色器 PSMain 失败：%s", SDL_GetError());
			SDL_ReleaseGPUShader(device_,vs);
			return false;
		}

		SDL_GPUGraphicsPipelineCreateInfo pInfo{};
		//着色器
		pInfo.vertex_shader = vs;
		pInfo.fragment_shader = ps;
		//图元类型:三角形
		pInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
		//渲染目标
		SDL_GPUColorTargetDescription colorTarget{};
		colorTarget.format = SDL_GetGPUSwapchainTextureFormat(device_, window_);
		pInfo.target_info.color_target_descriptions = &colorTarget;
		pInfo.target_info.num_color_targets = 1;

		pipeline_ = SDL_CreateGPUGraphicsPipeline(device_, &pInfo);
		SDL_ReleaseGPUShader(device_, vs);
		SDL_ReleaseGPUShader(device_, ps);

		return true;
	}

	void Renderer::drawTriangle() {
		SDL_BindGPUGraphicsPipeline(renderPass_, pipeline_);
		SDL_DrawGPUPrimitives(renderPass_, 3, 1, 0, 0);
	}

	bool Renderer::beginRender() {
		commandBuffer_ = SDL_AcquireGPUCommandBuffer(device_);
		if (!commandBuffer_) {
			return false;
		}
		SDL_GPUTexture* tex = NULL; 
		if (!SDL_WaitAndAcquireGPUSwapchainTexture(commandBuffer_, window_, &tex, NULL, NULL)) {
			return false;
		}
		SDL_GPUColorTargetInfo target{};
		target.load_op = SDL_GPU_LOADOP_CLEAR; 
		target.clear_color = { 0.0f ,0.0f ,0.0f ,1.0f };
		target.texture = tex;
		target.store_op = SDL_GPU_STOREOP_STORE;
		renderPass_ = SDL_BeginGPURenderPass(commandBuffer_, &target, 1, NULL);
		return true;
	}
	
	void Renderer::endRender() {
		SDL_EndGPURenderPass(renderPass_); 
		SDL_SubmitGPUCommandBuffer(commandBuffer_);
	}

	
}
