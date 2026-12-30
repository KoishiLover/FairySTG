#include "fairy_stg.h"
#include "../../game/demo_game.h"
#include "../core/config/config_system.h"
#include "../core/log/log_system.h"
#include <SDL3/SDL_filesystem.h>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

namespace {
	// 此时日志器还未初始化，先保留警告，等输出目标确定后再记录。
	std::string_view loadStartupConfig(fairy::ConfigSystem& configs) {
		const char* basePath = SDL_GetBasePath();
		if (!basePath)
			return "无法定位程序目录，使用引擎内置配置";

		const std::string_view utf8(basePath);
		const std::filesystem::path directory{ std::u8string(utf8.begin(), utf8.end()) };
		const auto project = directory / "engine.toml";
		const auto user = directory / "user.toml";

		if (configs.load(project, user))
			return {};

		// 用户文件损坏时只读项目配置，保留原文件供用户修复。
		std::error_code ec;
		if ((std::filesystem::exists(user, ec) || ec) && configs.load(project, {}))
			return "无法加载 user.toml，使用 engine.toml 的项目默认配置";

		return "无法加载 engine.toml，使用引擎内置配置";
	}

	bool initLogger(fairy::LogSystem& logger, const fairy::LogConfig& log) {
		logger.setMinLevel(log.minLevel);
		logger.setMaxHistory(log.maxHistory);
		if (log.consoleEnabled.has_value())
			logger.setConsoleEnabled(*log.consoleEnabled);

		return logger.setFileEnabled(log.fileEnabled) && logger.init();
	}

	void applyStartupConfig(fairy::FairySTG& stg, const fairy::EngineConfig& config) {
		stg.SetResolution(config.render.canvasWidth, config.render.canvasHeight);
		stg.SetVSync(config.render.vsync);
		stg.SetFPS(config.time.targetFps);

		// 未指定窗口尺寸时，Platform::init() 会使用上面设置的逻辑画布尺寸。
		const auto& window = config.window;
		if (window.width && window.height)
			stg.SetWindowSize(*window.width, *window.height);
		stg.SetWindowed(window.windowed);
		stg.SetResizable(window.resizable);
	}
}

int main(int, char**)
{
	fairy::ConfigSystem configs;
	const auto warning = loadStartupConfig(configs);
	const auto& config = configs.config();

	// 日志器先于引擎单例构造，保证引擎析构期间仍能记录日志。
	auto& logger = fairy::defaultLogger();
	if (!initLogger(logger, config.log)) {
		std::cerr << "Failed to initialize FairySTG logging.\n";
		return -1;
	}

	if (!warning.empty())
		logger.warn("[Config] {}", warning);

	logger.info("Starting FairySTG");
	auto& stg = fairy::FairySTG::instance();
	applyStartupConfig(stg, config);

	if (!stg.init()) {
		logger.fatal("FairySTG initialization failed");
		return -1;
	}

	logger.info("[Config] 逻辑画布 {} x {}，垂直同步 {}，目标帧率 {}",
		config.render.canvasWidth, config.render.canvasHeight, config.render.vsync, config.time.targetFps);
	DemoGame game;
	const int result = stg.run(game);
	logger.info("FairySTG main loop exited with code {}", result);
	return result;
}
