#include "../core/world/world_system.h"
#include"render.h"
#include "../core/log/log_system.h"
#include"../resource/texture/texture.h"
#include"../resource/texture/sprite.h"
#include "sprite_vs.h"
#include "sprite_ps.h"
#include<SDL3/SDL_gpu.h>
#include <SDL3/SDL_error.h>
#include<SDL3/SDL_surface.h>
#include<string>
#include<format>
#include<cstddef>
#include<cstring>
#include<iterator>
#include<span>
#include<cmath>
#include<numbers>
#include<algorithm>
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
				defaultLogger().error("[Renderer] 创建着色器 {} 失败，{}", entryPoint, SDL_GetError());
				return nullptr;
			}
			return shader;
		}

		constexpr SDL_GPUColorTargetBlendState makeBlendState(BlendMode mode) noexcept {
			SDL_GPUColorTargetBlendState state{};
			
			state.enable_blend = true;
			
			//rgb 混合
			state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
			state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
			state.color_blend_op = SDL_GPU_BLENDOP_ADD;

			//alpha混合
			state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
			state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
			state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

			switch (mode) {
			case BlendMode::Alpha :
				break;
			case BlendMode::Add:
				state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
				break;
			case BlendMode::Sub:
				state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
				state.color_blend_op = SDL_GPU_BLENDOP_REVERSE_SUBTRACT;
				break;
			case BlendMode::Mul:
				state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_DST_COLOR;
				state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
				break;
			}

			return state;
		}

		struct Vertex {
			float x, y;
			float r, g, b;
			float u, v;
		};

		constexpr SDL_GPUVertexBufferDescription spriteVertexLayout{
			.slot = 0,
			.pitch = sizeof(Vertex),
			.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX
		};

		constexpr SDL_GPUVertexAttribute spriteAttributes[] = {
			{
				.location = 0,
				.buffer_slot = spriteVertexLayout.slot,
				.format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
				.offset = offsetof(Vertex, x)
			},
			{
				.location = 1,
				.buffer_slot = spriteVertexLayout.slot,
				.format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
				.offset = offsetof(Vertex, r)
			},
			{
				.location = 2,
				.buffer_slot = spriteVertexLayout.slot,
				.format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
				.offset = offsetof(Vertex, u)
			}
		};

		constexpr SDL_GPUVertexInputState spriteVertexInputState{
			.vertex_buffer_descriptions = &spriteVertexLayout,
			.num_vertex_buffers = 1,
			.vertex_attributes = spriteAttributes,
			.num_vertex_attributes = static_cast<Uint32>(std::size(spriteAttributes))
		};

		SDL_GPUViewport calculateViewport(Uint32 pw, Uint32 ph, float cw, float ch) noexcept {
			float scaleX = pw / cw;
			float scaleY = ph / ch;
			float scale = std::min(scaleX, scaleY);
			float w = cw * scale;
			float h = ch * scale;
			SDL_GPUViewport viewport = {
				.x = (pw - w) * 0.5f,
				.y = (ph - h) * 0.5f,
				.w = w,
				.h = h,
				.min_depth = 0.0f,
				.max_depth = 1.0f
			};
			return viewport;
		}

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
			
			for (auto pipeline : spritePipelines_) {
				if (pipeline) {
					SDL_ReleaseGPUGraphicsPipeline(device_, pipeline);
				}
			}

			if (sampler_) {
				SDL_ReleaseGPUSampler(device_, sampler_);
			}
			SDL_ReleaseWindowFromGPUDevice(device_, window_);
			SDL_DestroyGPUDevice(device_);
		}
	}

	bool Renderer::init(SDL_Window* window) {
		defaultLogger().info("[Renderer] 开始创建渲染器");

		if (!createDevice(window)) {
			return false;
		}

		if (!setVSync(vsync_)) {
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
			defaultLogger().error("[Renderer] 创建渲染器失败，窗口指针为空");
			return false;
		}
		SDL_GPUDevice* device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXIL, false, "direct3d12");
		if (!device) {
			defaultLogger().error("[Renderer] 创建 GPU 设备失败，{}", SDL_GetError());
			return false;
		}
		defaultLogger().info("[Renderer] 创建 GPU 设备成功");
		if (!SDL_ClaimWindowForGPUDevice(device, window)) {
			defaultLogger().error("[Renderer] 将 GPU 设备关联到窗口失败，{}", SDL_GetError());
			SDL_DestroyGPUDevice(device);
			return false;
		}
		window_ = window;
		device_ = device;
		defaultLogger().info("[Renderer] 设备与窗口关联成功");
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
			defaultLogger().error("[Renderer] 创建采样器失败，{}", SDL_GetError());
			return false;
		}
		defaultLogger().info("[Renderer] 采样器创建成功");
		return true;
	}

	bool Renderer::createSpritePipeline() {
		SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{};
		//Shader
		SDL_GPUShader* vs = createShader(device_, spriteVS, "VSMain", SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
		if (!vs) {
			return false;
		}
		SDL_GPUShader* ps = createShader(device_, spritePS, "PSMain", SDL_GPU_SHADERSTAGE_FRAGMENT, 1,	1);
		if (!ps) {
			SDL_ReleaseGPUShader(device_,vs);
			return false;
		}
		pipelineInfo.vertex_shader = vs;
		pipelineInfo.fragment_shader = ps;

		//图元拓扑
		pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

		//顶点输入
		pipelineInfo.vertex_input_state = spriteVertexInputState;
		
		//渲染目标
		SDL_GPUColorTargetDescription colorTarget{
			.format = SDL_GetGPUSwapchainTextureFormat(device_,window_),
		};
		pipelineInfo.target_info.color_target_descriptions = &colorTarget;
		pipelineInfo.target_info.num_color_targets = 1;

		bool success = true;
		for (std::size_t i = 0; i < spritePipelines_.size(); ++i) {
			colorTarget.blend_state = makeBlendState(static_cast<BlendMode>(i));
			spritePipelines_[i] = SDL_CreateGPUGraphicsPipeline(device_, &pipelineInfo);

			if (!spritePipelines_[i]) {
				defaultLogger().error("[Renderer] 创建渲染管线失败，混合模式 {}，{}", i, SDL_GetError());
				success = false;
				break;
			}
		}

		SDL_ReleaseGPUShader(device_, vs);
		SDL_ReleaseGPUShader(device_, ps);

		return success;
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
			defaultLogger().error("[Renderer] 创建顶点缓冲区失败，{}", SDL_GetError());
			return false;
		}
		
		constexpr SDL_GPUBufferCreateInfo indexInfo{
			.usage = SDL_GPU_BUFFERUSAGE_INDEX,
			.size = indexSize
		};
		spriteGeometry_.indexBuffer = SDL_CreateGPUBuffer(device_, &indexInfo);
		if (!spriteGeometry_.indexBuffer) {
			defaultLogger().error("[Renderer] 创建索引缓冲区失败，{}", SDL_GetError());
			return false;
		}

		constexpr SDL_GPUTransferBufferCreateInfo transferInfo{
			.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
			.size = vertexSize + indexSize
		};

		auto* transferBuffer = SDL_CreateGPUTransferBuffer(device_, &transferInfo);
		if (!transferBuffer) {
			defaultLogger().error("[Renderer] 创建传输缓冲区失败，{}", SDL_GetError());
			return false;
		}

		void* data = SDL_MapGPUTransferBuffer(device_, transferBuffer, false);
		if (!data) {
			defaultLogger().error("[Renderer] 映射传输缓冲区失败，{}", SDL_GetError());
			SDL_ReleaseGPUTransferBuffer(device_, transferBuffer);
			return false;
		}

		auto* bytes = static_cast<Uint8*>(data);
		std::memcpy(bytes, spriteVertices, vertexSize);
		std::memcpy(bytes + vertexSize, spriteIndices, indexSize);

		SDL_UnmapGPUTransferBuffer(device_, transferBuffer);

		auto* cmdBuffer = SDL_AcquireGPUCommandBuffer(device_);
		if (!cmdBuffer) {
			defaultLogger().error("[Renderer] 获取上传命令缓冲区失败，{}", SDL_GetError());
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
			defaultLogger().error("[Renderer] 提交上传命令失败，{}", SDL_GetError());
		} else {
			spriteGeometry_.indexCount = static_cast<Uint32>(std::size(spriteIndices));
		}

		SDL_ReleaseGPUTransferBuffer(device_, transferBuffer);

		return ok;
	}

	bool Renderer::beginRender() {
		commandBuffer_ = SDL_AcquireGPUCommandBuffer(device_);
		if (!commandBuffer_) {
			defaultLogger().error("[Renderer] 获取命令缓冲区失败，{}", SDL_GetError());
			return false;
		}

		SDL_GPUTexture* tex = nullptr;
		Uint32 pixelWidth = 0;
		Uint32 pixelHeight = 0;
		const bool acquired = SDL_WaitAndAcquireGPUSwapchainTexture(
			commandBuffer_, window_, &tex, &pixelWidth, &pixelHeight
		);
		if (!acquired || !tex) {
			// 窗口最小化时可能暂时没有可用纹理。
			if (!acquired) {
				defaultLogger().error("[Renderer] 获取交换链纹理失败，{}", SDL_GetError());
			}
			if (!SDL_CancelGPUCommandBuffer(commandBuffer_)) {
				defaultLogger().error("[Renderer] 取消命令缓冲区失败，{}", SDL_GetError());
			}
			commandBuffer_ = nullptr;
			return false;
		}

		SDL_GPUColorTargetInfo target{};
		target.load_op = SDL_GPU_LOADOP_CLEAR;
		target.clear_color = { clearColor_.r/255.0f ,clearColor_.g/255.0f ,clearColor_.b/255.0f ,clearColor_.a/255.0f };
		target.texture = tex;
		target.store_op = SDL_GPU_STOREOP_STORE;
		renderPass_ = SDL_BeginGPURenderPass(commandBuffer_, &target, 1, nullptr);
		if (!renderPass_) {
			defaultLogger().error("[Renderer] 开始渲染通道失败，{}", SDL_GetError());
			// 已获取交换链纹理，即使没有绘制也必须提交命令缓冲区。
			endRender();
			return false;
		}

		const auto viewport = calculateViewport(pixelWidth, pixelHeight, canvasWidth_, canvasHeight_);
		SDL_SetGPUViewport(renderPass_, &viewport);

		return true;
	}
	
	void Renderer::endRender() {
		if (!commandBuffer_) {
			return;
		}
		if (renderPass_) {
			SDL_EndGPURenderPass(renderPass_);
			renderPass_ = nullptr;
		}
		if (!SDL_SubmitGPUCommandBuffer(commandBuffer_)) {
			defaultLogger().error("[Renderer] 提交命令缓冲区失败，{}", SDL_GetError());
		}
		commandBuffer_ = nullptr;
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

		const auto& state = sprite.getState();
		const auto index = static_cast<std::size_t>(state.blendMode);
		
		if (index >= spritePipelines_.size() || !spritePipelines_[index]) {
			return;
		}

		SDL_BindGPUGraphicsPipeline(renderPass_, spritePipelines_[index]);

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
			2.0f * centerX /canvasWidth_ - 1.0f,
			2.0f * centerY / canvasHeight_ -1.0f,
			rect.w *scaleX ,
			rect.h *scaleY ,

			std::cos(rad),
			std::sin(rad),
			2.0f / canvasWidth_, 
			2.0f / canvasHeight_,

			rect.x / texW ,
			rect.y / texH ,
			rect.w / texW ,
			rect.h / texH ,
			
		};

		SDL_PushGPUVertexUniformData(commandBuffer_, 0, spriteParams, sizeof(spriteParams));

		const auto& color = state.color;
		const float tintColor[4] = {
			color.r / 255.0f,
			color.g / 255.0f,
			color.b / 255.0f,
			color.a / 255.0f
		};
		SDL_PushGPUFragmentUniformData(commandBuffer_, 0, tintColor, sizeof(tintColor));

		SDL_DrawGPUIndexedPrimitives(renderPass_, spriteGeometry_.indexCount, 1, 0, 0, 0);
	}
	
	bool Renderer::setResolution(int width , int height) {
		if (width <= 0 || height <= 0) {
			defaultLogger().error("[Renderer] SetResolution 要求宽度和高度都为正整数");
			return false;
		}
		canvasWidth_ = static_cast<float>(width);
		canvasHeight_ = static_cast<float>(height);
		return true;
	}

	void Renderer::setClearColor(Color color) noexcept{
		clearColor_ = color;
	}

	bool Renderer::setVSync(bool vsync) {
		if (!device_) {
			vsync_ = vsync;
			return true;
		}

		if (commandBuffer_) {
			defaultLogger().error("[Renderer] 请在两帧之间切换垂直同步");
			return false;
		}

		const auto mode = vsync ? SDL_GPU_PRESENTMODE_VSYNC : SDL_GPU_PRESENTMODE_IMMEDIATE;
		if (!SDL_WindowSupportsGPUPresentMode(device_, window_, mode)) {
			defaultLogger().error("[Renderer] 当前窗口不支持{}模式", vsync ? "垂直同步" : "立即呈现");
			return false;
		}

		if (!SDL_SetGPUSwapchainParameters(device_, window_, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode)) {
			defaultLogger().error("[Renderer] 设置垂直同步失败，{}", SDL_GetError());
			return false;
		}

		vsync_ = vsync;
		return true;
	}
}
