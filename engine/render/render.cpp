#include"render.h"
#include"shader/triangleVS.h"
#include"shader/trianglePS.h"
#include<SDL3/SDL_gpu.h>
#include<SDL3/SDL_log.h>
#include<SDL3/SDL_surface.h>
#include<string>
#include<format>
#include<cstddef>
#include<cstring>
#include<iterator>
namespace fairy {
	struct Vertex {
		float x, y;
		float r, g, b;
		float u, v;
	};
	constexpr float aspectRatio = 960.0f / 540.0f;
	constexpr float halfHeight = 0.5f;
	constexpr float halfWidth = halfHeight / aspectRatio;
	constexpr Vertex vertices[] = {
		{-halfWidth,  halfHeight, 1.0f,  0.73f, 0.0f,  0.0f, 0.0f},
		{ halfWidth,  halfHeight, 0.5f,  1.0f,  0.0f,  1.0f, 0.0f},
		{ halfWidth, -halfHeight, 0.28f, 0.66f, 1.0f,  1.0f, 1.0f},
		{-halfWidth, -halfHeight, 0.63f, 0.63f, 0.72f, 0.0f, 1.0f}
	};
	constexpr Uint16 indices[] = {
		0,1,2,
		0,2,3
	};
	Renderer::~Renderer() {
		if (device_) {
			if (vertexBuffer_) {
				SDL_ReleaseGPUBuffer(device_, vertexBuffer_);
			}
			if (indexBuffer_) {
				SDL_ReleaseGPUBuffer(device_, indexBuffer_);
			}
			if (pipeline_) {
				SDL_ReleaseGPUGraphicsPipeline(device_, pipeline_);
			}
			if (texture_) {
				SDL_ReleaseGPUTexture(device_, texture_);
			}
			if (sampler_) {
				SDL_ReleaseGPUSampler(device_, sampler_);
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
		//==========================//
		SDL_Surface* surface = SDL_LoadPNG("D:\\TakumaYaya\\Workspace\\visual-studio\\STG_Engine\\assets\\test\\hater.png");
		if (!surface) {
			SDL_LogError(
				SDL_LOG_CATEGORY_RENDER,
				"加载图片失败：%s",
				SDL_GetError()
			);
			return false;
		}
		SDL_Log("图片加载成功~ 宽度:%d, 高度:%d, Pitch:%d, 格式:%s",
			surface->w,surface->h,surface->pitch,SDL_GetPixelFormatName(surface->format));
		SDL_Surface* rgbaSurface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
		SDL_DestroySurface(surface);
		if (!rgbaSurface) {
			SDL_LogError(SDL_LOG_CATEGORY_RENDER, "转换格式失败:%s", SDL_GetError());
			return false;
		}
		SDL_Log("图片转化成功~ 宽度:%d, 高度:%d, Pitch:%d, 格式:%s", 
			rgbaSurface->w, rgbaSurface->h, rgbaSurface->pitch, SDL_GetPixelFormatName(rgbaSurface->format));

		SDL_GPUTextureCreateInfo textureInfo{};
		textureInfo.type = SDL_GPU_TEXTURETYPE_2D;
		textureInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
		textureInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
		textureInfo.width = static_cast<Uint32>(rgbaSurface->w);
		textureInfo.height = static_cast<Uint32>(rgbaSurface->h);
		textureInfo.layer_count_or_depth = 1;
		textureInfo.num_levels = 1;
		textureInfo.sample_count = SDL_GPU_SAMPLECOUNT_1;

		texture_ = SDL_CreateGPUTexture(device_, &textureInfo);
		if (!texture_) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU,"创建GPU纹理失败：%s",SDL_GetError());
			SDL_DestroySurface(rgbaSurface);
			return false;
		}
		SDL_Log("GPU纹理创建成功！");
		//===========================//
		SDL_GPUBufferCreateInfo vertexInfo{};
		vertexInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
		vertexInfo.size = sizeof(vertices);
		vertexBuffer_ = SDL_CreateGPUBuffer(device_, &vertexInfo);
		if (!vertexBuffer_) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "创建顶点缓冲区失败:%s", SDL_GetError());
			SDL_DestroySurface(rgbaSurface);
			return false;
		}

		//创建索引缓冲区
		SDL_GPUBufferCreateInfo indexInfo{};
		indexInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
		indexInfo.size = sizeof(indices);
		indexBuffer_ = SDL_CreateGPUBuffer(device_, &indexInfo);
		if (!indexBuffer_) {
			SDL_LogError(
				SDL_LOG_CATEGORY_GPU,
				"创建索引缓冲区失败：%s",
				SDL_GetError()
			);
			SDL_DestroySurface(rgbaSurface);
			return false;
		}

		const Uint32 textureSize = static_cast<Uint32>(rgbaSurface->pitch) * static_cast<Uint32>(rgbaSurface->h);

		SDL_GPUTransferBufferCreateInfo transBufferInfo{};
		transBufferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
		transBufferInfo.size = textureSize + sizeof(vertices)+sizeof(indices);
		SDL_GPUTransferBuffer* transBuffer = SDL_CreateGPUTransferBuffer(device_, &transBufferInfo);
		if (!transBuffer) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU,
				"创建传输缓冲区失败：%s", SDL_GetError());
			SDL_DestroySurface(rgbaSurface);
			return false;
		}

		void* data = SDL_MapGPUTransferBuffer(device_, transBuffer, false);
		if (!data) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU,
				"映射传输缓冲区失败：%s", SDL_GetError());
			SDL_DestroySurface(rgbaSurface);
			SDL_ReleaseGPUTransferBuffer(device_, transBuffer);
			return false;
		}
		auto* bytes = static_cast<Uint8*>(data);
		std::memcpy(bytes, rgbaSurface->pixels, textureSize);
		std::memcpy(bytes+textureSize, vertices, sizeof(vertices));
		std::memcpy(bytes+textureSize+sizeof(vertices), indices, sizeof(indices));
		
		SDL_UnmapGPUTransferBuffer(device_, transBuffer);

		const Uint32 pixelPerRow = static_cast<Uint32>(rgbaSurface->pitch) / 4;
		SDL_DestroySurface(rgbaSurface);

		SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(device_);
		if (!cmd) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU,
				"获取上传命令缓冲区失败：%s", SDL_GetError());
			SDL_ReleaseGPUTransferBuffer(device_, transBuffer);
			return false;
		}

		SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(cmd);

		SDL_GPUTransferBufferLocation source{};
		source.transfer_buffer = transBuffer;
		source.offset = textureSize;
		SDL_GPUBufferRegion destination{};
		destination.buffer = vertexBuffer_;
		destination.offset = 0;
		destination.size = sizeof(vertices);

		SDL_UploadToGPUBuffer(copyPass,&source,&destination,false);
		
		source.offset = textureSize+sizeof(vertices);
		destination.offset = 0;
		destination.buffer = indexBuffer_;
		destination.size = sizeof(indices);
		SDL_UploadToGPUBuffer(copyPass, &source, &destination, false);

		SDL_GPUTextureTransferInfo textureSource{};
		textureSource.transfer_buffer = transBuffer;
		textureSource.offset = 0;
		textureSource.pixels_per_row = pixelPerRow;
		textureSource.rows_per_layer = textureInfo.height;

		SDL_GPUTextureRegion textureDestination{};
		textureDestination.texture = texture_;
		textureDestination.mip_level = 0;
		textureDestination.layer = 0;
		textureDestination.x = 0;
		textureDestination.y = 0;
		textureDestination.z = 0;
		textureDestination.w = textureInfo.width;
		textureDestination.h = textureInfo.height;
		textureDestination.d = 1;
		SDL_UploadToGPUTexture(copyPass, &textureSource, &textureDestination, false);

		SDL_EndGPUCopyPass(copyPass);

		bool ok = SDL_SubmitGPUCommandBuffer(cmd);
		if (!ok) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU,"提交上传命令失败：%s", SDL_GetError());
		}
		SDL_ReleaseGPUTransferBuffer(device_, transBuffer);
		//TODO std::format("渲染器Renderer 初始化完成");
		if (!ok) { return false; }

		//=============================//
		SDL_GPUSamplerCreateInfo samplerInfo{};
		samplerInfo.min_filter = SDL_GPU_FILTER_LINEAR;
		samplerInfo.mag_filter = SDL_GPU_FILTER_LINEAR;
		samplerInfo.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
		samplerInfo.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
		samplerInfo.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
		samplerInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
		sampler_ = SDL_CreateGPUSampler(device_, &samplerInfo);
		if (!sampler_) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU,"创建采样器失败：%s",SDL_GetError());
			return false;
		}
		SDL_Log("采样器创建成功!");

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
		psInfo.num_samplers = 1;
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

		SDL_GPUVertexBufferDescription layout{};
		layout.slot = 0;
		layout.pitch = sizeof(Vertex);
		layout.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

		SDL_GPUVertexAttribute attributes[3]{};
		attributes[0].location = 0;
		attributes[0].buffer_slot = layout.slot;
		attributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
		attributes[0].offset = offsetof(Vertex, x);
		attributes[1].location = 1;
		attributes[1].buffer_slot = layout.slot;
		attributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
		attributes[1].offset = offsetof(Vertex, r);
		attributes[2].location = 2;
		attributes[2].buffer_slot = layout.slot;
		attributes[2].offset = offsetof(Vertex, u);
		attributes[2].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;

		pInfo.vertex_input_state.vertex_buffer_descriptions = &layout;
		pInfo.vertex_input_state.num_vertex_buffers = 1;
		pInfo.vertex_input_state.vertex_attributes = attributes;
		pInfo.vertex_input_state.num_vertex_attributes = static_cast<Uint32>(std::size(attributes));

		pipeline_ = SDL_CreateGPUGraphicsPipeline(device_, &pInfo);
		SDL_ReleaseGPUShader(device_, vs);
		SDL_ReleaseGPUShader(device_, ps);
		


		return pipeline_ !=nullptr;
	}

	void Renderer::drawTriangle() {
		SDL_BindGPUGraphicsPipeline(renderPass_, pipeline_);

		SDL_GPUBufferBinding vertexBinding{};
		vertexBinding.buffer = vertexBuffer_;
		vertexBinding.offset = 0;
		SDL_BindGPUVertexBuffers(renderPass_, 0, &vertexBinding, 1);

		SDL_GPUBufferBinding indexBinding{};
		indexBinding.buffer = indexBuffer_;
		indexBinding.offset = 0;
		SDL_BindGPUIndexBuffer(renderPass_,&indexBinding, SDL_GPU_INDEXELEMENTSIZE_16BIT);

		SDL_GPUTextureSamplerBinding textureBinding{};
		textureBinding.sampler = sampler_;
		textureBinding.texture = texture_;
		SDL_BindGPUFragmentSamplers(renderPass_, 0, &textureBinding, 1);

		SDL_DrawGPUIndexedPrimitives(renderPass_, static_cast<Uint32>(std::size(indices)), 1, 0, 0,0);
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
