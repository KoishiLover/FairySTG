#include"texture.h"
#include "../../core/log/log_system.h"
#include<memory>
#include<SDL3/SDL_gpu.h>
#include<SDL3/SDL_surface.h>
#include <SDL3/SDL_error.h>
#include<utility>
#include<cstring>
namespace fairy {
	namespace {
		using SurfacePtr = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
	}
	Texture::Texture(Texture&& other) noexcept :
		device_(std::exchange(other.device_, nullptr)),
		texture_(std::exchange(other.texture_, nullptr)),
		width_(std::exchange(other.width_, 0)),
		height_(std::exchange(other.height_, 0))
	{

	}

	Texture& Texture::operator=(Texture&& other) noexcept {
		if (this == &other) {
			return *this;
		}

		reset();

		device_ = std::exchange(other.device_, nullptr);
		texture_ = std::exchange(other.texture_, nullptr);
		width_ = std::exchange(other.width_, 0);
		height_ = std::exchange(other.height_, 0);

		return *this;
	}

	Texture::~Texture() {
		reset();
	}

	bool Texture::loadFromFile(SDL_GPUDevice* device, const std::string& path) {
		if (!device) {
			defaultLogger().error("[Texture] GPU 设备无效");
			return false;
		}

		SurfacePtr surface(
			SDL_LoadPNG(path.c_str()),
			SDL_DestroySurface
		);
		if (!surface) {
			defaultLogger().error("[Texture] 加载图片 {} 失败，{}", path, SDL_GetError());
			return false;
		}

		SurfacePtr rgbaSurface(
			SDL_ConvertSurface(surface.get(), SDL_PIXELFORMAT_RGBA32),
			SDL_DestroySurface
		);
		if (!rgbaSurface) {
			defaultLogger().error("[Texture] 转换图片格式失败，{}", SDL_GetError());
			return false;
		}
		surface.reset();

		const SDL_GPUTextureCreateInfo textureInfo{
			.type = SDL_GPU_TEXTURETYPE_2D,
			.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
			.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
			.width = static_cast<Uint32>(rgbaSurface->w),
			.height = static_cast<Uint32>(rgbaSurface->h),
			.layer_count_or_depth = 1,
			.num_levels = 1,
			.sample_count = SDL_GPU_SAMPLECOUNT_1
		};
		auto textureDeleter = [device](SDL_GPUTexture* texture) {
			SDL_ReleaseGPUTexture(device, texture);
			};
		std::unique_ptr<SDL_GPUTexture, decltype(textureDeleter)> texture(
			SDL_CreateGPUTexture(device, &textureInfo),
			textureDeleter
		);
		if (!texture) {
			defaultLogger().error("[Texture] 创建纹理失败，{}", SDL_GetError());
			return false;
		}

		const Uint64 textureSize = static_cast<Uint64>(rgbaSurface->pitch) * static_cast<Uint64>(rgbaSurface->h);
		if (textureSize > SDL_MAX_UINT32) {
			defaultLogger().error("[Texture] 纹理数据过大");
			return false;
		}
		const SDL_GPUTransferBufferCreateInfo transferInfo{
			.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
			.size = static_cast<Uint32>(textureSize),
		};
		auto transferDeleter = [device](SDL_GPUTransferBuffer* buffer) {
			SDL_ReleaseGPUTransferBuffer(device, buffer);
			};
		std::unique_ptr<SDL_GPUTransferBuffer, decltype(transferDeleter)> transferBuffer(
			SDL_CreateGPUTransferBuffer(device, &transferInfo),
			transferDeleter
		);
		if (!transferBuffer) {
			defaultLogger().error("[Texture] 创建传输缓冲区失败，{}", SDL_GetError());
			return false;
		}

		void* data = SDL_MapGPUTransferBuffer(device, transferBuffer.get(), false);
		if (!data) {
			defaultLogger().error("[Texture] 映射传输缓冲区失败，{}", SDL_GetError());
			return false;
		}

		memcpy(data, rgbaSurface->pixels, static_cast<size_t>(textureSize));

		SDL_UnmapGPUTransferBuffer(device, transferBuffer.get());

		const Uint32 pixelsPerRow = static_cast<Uint32>(rgbaSurface->pitch) / 4;

		rgbaSurface.reset();

		auto* cmdBuffer = SDL_AcquireGPUCommandBuffer(device);
		if (!cmdBuffer) {
			defaultLogger().error("[Texture] 获取命令缓冲区失败，{}", SDL_GetError());
			return false;
		}

		auto* copyPass = SDL_BeginGPUCopyPass(cmdBuffer);

		const SDL_GPUTextureTransferInfo src{
			.transfer_buffer = transferBuffer.get(),
			.offset = 0,
			.pixels_per_row = pixelsPerRow,
			.rows_per_layer = textureInfo.height
		};
		const SDL_GPUTextureRegion dst{
			.texture = texture.get(),
			.mip_level = 0,
			.layer = 0,
			.x = 0,.y = 0,.z = 0,
			.w = textureInfo.width , .h = textureInfo.height,
			.d = 1
		};

		SDL_UploadToGPUTexture(copyPass, &src, &dst, false);

		SDL_EndGPUCopyPass(copyPass);
		if (!SDL_SubmitGPUCommandBuffer(cmdBuffer)) {
			defaultLogger().error("[Texture] 提交命令失败，{}", SDL_GetError());
			return false;
		}

		reset();

		device_ = device;
		texture_ = texture.release();

		width_ = static_cast<int>(textureInfo.width);
		height_ = static_cast<int>(textureInfo.height);

		return true;
	}

	void Texture::reset() noexcept {
		if (texture_) {
			SDL_ReleaseGPUTexture(device_, texture_);
		}

		device_ = nullptr;
		texture_ = nullptr;
		width_ = 0;
		height_ = 0;
	}
}
