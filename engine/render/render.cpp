#include"../world/worldSystem.h"
#include"render.h"
#include"../resource/texture/texture.h"
#include"../resource/texture/sprite.h"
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
#include<span>
#include<cmath>
#include<numbers>
namespace fairy {
	namespace {
		SDL_GPUShader* createShader(
			SDL_GPUDevice* device,
			std::span<const Uint8>code,
			const char* entryPoint,
			SDL_GPUShaderStage stage,
			Uint32 numSamplers = 0,
			Uint32 numUniformBuffers = 0
		) 
		{
			SDL_GPUShaderCreateInfo info{};
			info.code = code.data();
			info.code_size = code.size_bytes();
			info.entrypoint = entryPoint;
			info.stage = stage; 
			info.format = SDL_GPU_SHADERFORMAT_DXIL;
			info.num_samplers = numSamplers;
			info.num_uniform_buffers = numUniformBuffers;
			auto* shader = SDL_CreateGPUShader(device, &info);
			if (!shader) {
				SDL_LogError(SDL_LOG_CATEGORY_GPU, "创建着色器: %s  失败:%s", entryPoint, SDL_GetError());
				return nullptr;
			}
			return shader;
		}

		struct Vertex {
			float x, y;
			float r, g, b;
			float u, v;
		};

		constexpr float canvasWidth = 960.0f;
		constexpr float canvasHeight = 540.0f;

		constexpr Vertex spriteVertices[] = {
			{ -0.5f,  0.5f, 1.0f,  0.73f, 0.0f, 0.0f, 0.0f }, // 左上
			{  0.5f,  0.5f, 0.5f,  1.0f,  0.0f, 1.0f, 0.0f }, // 右上
			{  0.5f, -0.5f, 0.28f, 0.66f, 1.0f, 1.0f, 1.0f }, // 右下
			{ -0.5f, -0.5f, 0.63f, 0.0f,  0.72f, 0.0f, 1.0f }  // 左下
		};
		constexpr Uint16 spriteIndices[] = {
			0,1,2,
			0,2,3
		};

	};

		Renderer::Renderer(const WorldSystem& worlds) : worlds_(worlds) {

	}

	Renderer::~Renderer() {
		if (device_) {
			if (spriteGeometry_.vertexBuffer) {
				SDL_ReleaseGPUBuffer(device_, spriteGeometry_.vertexBuffer);
			}
			if (spriteGeometry_.indexBuffer) {
				SDL_ReleaseGPUBuffer(device_, spriteGeometry_.indexBuffer);
			}
			if (pipeline_) {
				SDL_ReleaseGPUGraphicsPipeline(device_, pipeline_);
			}

			if (sampler_) {
				SDL_ReleaseGPUSampler(device_, sampler_);
			}
			SDL_ReleaseWindowFromGPUDevice(device_, window_);
			SDL_DestroyGPUDevice(device_);
		}
	}

	bool Renderer::init(SDL_Window* window) {
		SDL_Log("开始创建渲染器");

		if (!createDevice(window)) {
			return false;
		}

		if (!createSpritePipeline()) {
			return false;
		}

		if (!createGeometry()) {
			return false;
		}

		if (!createSampler()) {
			return false;
		}
		
		return true;
	}

	bool Renderer::createDevice(SDL_Window* window) {
		if (!window) {
			SDL_LogError(SDL_LOG_CATEGORY_RENDER, "渲染器创建失败:窗口指针为空!");
			return false;
		}
		SDL_GPUDevice* device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXIL, false, "direct3d12");
		if (!device) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "渲染器创建失败,创建设备时出错:%s", SDL_GetError());
			return false;
		}
		SDL_Log("创建GPU设备成功");
		if (!SDL_ClaimWindowForGPUDevice(device, window)) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "渲染器创建失败,将设备关联到窗口时出错:%s", SDL_GetError());
			SDL_DestroyGPUDevice(device);
			return false;
		}
		window_ = window;
		device_ = device;
		SDL_Log("设备与窗口关联成功");
		return true;
	}

	bool Renderer::createSampler() {
		SDL_GPUSamplerCreateInfo samplerInfo{};
		samplerInfo.min_filter = SDL_GPU_FILTER_LINEAR;
		samplerInfo.mag_filter = SDL_GPU_FILTER_LINEAR;
		samplerInfo.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
		samplerInfo.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
		samplerInfo.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
		samplerInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
		sampler_ = SDL_CreateGPUSampler(device_, &samplerInfo);
		if (!sampler_) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "创建采样器失败:%s", SDL_GetError());
			return false;
		}
		SDL_Log("采样器创建成功!");
		return true;
	}

	bool Renderer::createSpritePipeline() {
		SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{};
		//Shader
		SDL_GPUShader* vs = createShader(device_, triangleVS, "VSMain", SDL_GPU_SHADERSTAGE_VERTEX,0,1);
		if (!vs) {
			return false;
		}
		SDL_GPUShader* ps = createShader(device_, trianglePS, "PSMain", SDL_GPU_SHADERSTAGE_FRAGMENT, 1);
		if (!ps) {
			SDL_ReleaseGPUShader(device_,vs);
			return false;
		}
		pipelineInfo.vertex_shader = vs;
		pipelineInfo.fragment_shader = ps;

		//图元拓扑
		pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

		//顶点输入
		constexpr SDL_GPUVertexBufferDescription layout{
			.slot = 0,
			.pitch = sizeof(Vertex),
			.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX
		};
		constexpr SDL_GPUVertexAttribute attributes[] = {
			{	//Position
				.location = 0,
				.buffer_slot = layout.slot,
				.format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
				.offset = offsetof(Vertex,x)
			},
			{	//Color
				.location = 1,
				.buffer_slot = layout.slot,
				.format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
				.offset = offsetof(Vertex,r),
			},
			{	//UV
				.location = 2,
				.buffer_slot = layout.slot,
				.format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
				.offset = offsetof(Vertex,u)
			}
		};
		pipelineInfo.vertex_input_state.vertex_buffer_descriptions = &layout;
		pipelineInfo.vertex_input_state.num_vertex_buffers = 1;
		pipelineInfo.vertex_input_state.vertex_attributes = attributes;
		pipelineInfo.vertex_input_state.num_vertex_attributes = static_cast<Uint32>(std::size(attributes));
		
		//渲染目标
		const SDL_GPUColorTargetDescription colorTarget{.format= SDL_GetGPUSwapchainTextureFormat(device_,window_)};
		pipelineInfo.target_info.color_target_descriptions = &colorTarget;
		pipelineInfo.target_info.num_color_targets = 1;

		pipeline_ = SDL_CreateGPUGraphicsPipeline(device_, &pipelineInfo);
		if (!pipeline_) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "创建精灵渲染管线时失败:%s", SDL_GetError());
		}

		SDL_ReleaseGPUShader(device_, vs);
		SDL_ReleaseGPUShader(device_, ps);

		return pipeline_ != nullptr;
	}

	bool Renderer::createGeometry() {
		constexpr Uint32 vertexSize = sizeof(spriteVertices);
		constexpr Uint32 indexSize = sizeof(spriteIndices);

		constexpr SDL_GPUBufferCreateInfo vertexInfo{
			.usage = SDL_GPU_BUFFERUSAGE_VERTEX,
			.size = vertexSize
		};
		spriteGeometry_.vertexBuffer = SDL_CreateGPUBuffer(device_, &vertexInfo);
		if (!spriteGeometry_.vertexBuffer) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "创建顶点缓冲区失败:%s", SDL_GetError());
			return false;
		}
		
		constexpr SDL_GPUBufferCreateInfo indexInfo{
			.usage = SDL_GPU_BUFFERUSAGE_INDEX,
			.size = indexSize
		};
		spriteGeometry_.indexBuffer = SDL_CreateGPUBuffer(device_, &indexInfo);
		if (!spriteGeometry_.indexBuffer) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "创建索引缓冲区失败:%s", SDL_GetError());
			return false;
		}

		constexpr SDL_GPUTransferBufferCreateInfo transferInfo{
			.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
			.size = vertexSize + indexSize
		};

		auto* transferBuffer = SDL_CreateGPUTransferBuffer(device_, &transferInfo);
		if (!transferBuffer) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "创建传输缓冲区失败:%s", SDL_GetError());
			return false;
		}

		void* data = SDL_MapGPUTransferBuffer(device_, transferBuffer, false);
		if (!data) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "映射传输缓冲区时失败:%s", SDL_GetError());
			SDL_ReleaseGPUTransferBuffer(device_, transferBuffer);
			return false;
		}

		auto* bytes = static_cast<Uint8*>(data);
		std::memcpy(bytes, spriteVertices, vertexSize);
		std::memcpy(bytes + vertexSize, spriteIndices, indexSize);

		SDL_UnmapGPUTransferBuffer(device_, transferBuffer);

		auto* cmdBuffer = SDL_AcquireGPUCommandBuffer(device_);
		if (!cmdBuffer) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "获取上传命令缓冲区失败:%s", SDL_GetError());
			SDL_ReleaseGPUTransferBuffer(device_, transferBuffer);
			return false;
		}

		auto* copyPass = SDL_BeginGPUCopyPass(cmdBuffer);

		SDL_GPUTransferBufferLocation source = {
			.transfer_buffer = transferBuffer ,
			.offset = 0
		};
		SDL_GPUBufferRegion destination = {
			.buffer = spriteGeometry_.vertexBuffer,
			.offset = 0 ,
			.size = vertexSize
		};
		SDL_UploadToGPUBuffer(copyPass, &source, &destination, false);

		source.offset = vertexSize;
		destination.buffer = spriteGeometry_.indexBuffer;
		destination.offset = 0;
		destination.size = indexSize;
		SDL_UploadToGPUBuffer(copyPass, &source, &destination, false);

		SDL_EndGPUCopyPass(copyPass);
		
		const bool ok = SDL_SubmitGPUCommandBuffer(cmdBuffer);
		if (!ok) {
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "提交上传命令时失败:%s", SDL_GetError());
		} else {
			spriteGeometry_.indexCount = static_cast<Uint32>(std::size(spriteIndices));
		}

		SDL_ReleaseGPUTransferBuffer(device_, transferBuffer);

		return ok;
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

	void Renderer::drawSprite(
		const Sprite& sprite, 
		float x, 
		float y,
		float rot ,
		float scaleX,
		float scaleY
	) 
	{
		const auto& texture = sprite.texture();
		auto* handle = texture.handle();
		if (!handle) {
			return;
		}

		SDL_BindGPUGraphicsPipeline(renderPass_, pipeline_);

		const SDL_GPUBufferBinding vertexBinding{
			.buffer = spriteGeometry_.vertexBuffer,
			.offset = 0
		};

		SDL_BindGPUVertexBuffers(renderPass_, 0, &vertexBinding, 1);

		const SDL_GPUBufferBinding indexBinding{
			.buffer = spriteGeometry_.indexBuffer,
			.offset = 0
		};

		SDL_BindGPUIndexBuffer(renderPass_, &indexBinding, SDL_GPU_INDEXELEMENTSIZE_16BIT);

		const SDL_GPUTextureSamplerBinding texBinding{
			.texture = handle,
			.sampler = sampler_
		};

		SDL_BindGPUFragmentSamplers(renderPass_, 0, &texBinding, 1);

		// convert coordinate

		const World& world = worlds_.CurrentWorld();

		const float centerX = world.originalX + x;
		const float centerY = world.originalY + y;

		const float rad = rot * std::numbers::pi_v<float> / 180.0f;

		const auto& rect = sprite.rect();
		const float texW = static_cast<float>(texture.width());
		const float texH = static_cast<float>(texture.height());

		const float spriteParams[12] = {
			2.0f * centerX /canvasWidth - 1.0f,
			2.0f * centerY / canvasHeight -1.0f,
			rect.w *scaleX ,
			rect.h *scaleY ,

			std::cos(rad),
			std::sin(rad),
			2.0f / canvasWidth, 
			2.0f / canvasHeight,

			rect.x / texW ,
			rect.y / texH ,
			rect.w / texW ,
			rect.h / texH ,
			
		};

		SDL_PushGPUVertexUniformData(commandBuffer_, 0, spriteParams, sizeof(spriteParams));

		SDL_DrawGPUIndexedPrimitives(renderPass_, spriteGeometry_.indexCount, 1, 0, 0, 0);
	}
	
}
