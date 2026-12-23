#include "window_config.h"
#include "fairy_stg.h"
#include "../core/log/log_system.h"
#include <SDL3/SDL_filesystem.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

namespace fairy {
	void applyWindowConfig(FairySTG& stg, LogSystem& logger) {
		const char* basePath = SDL_GetBasePath();
		if (!basePath) {
			logger.warn("Cannot locate window.cfg, using the logical canvas size");
			return;
		}

		// SDL 返回 UTF-8 路径，Windows 上也按 UTF-8 构造文件系统路径。
		const std::string_view base(basePath);
		const std::filesystem::path directory{ std::u8string(base.begin(), base.end()) };
		std::ifstream file(directory / "window.cfg");
		if (!file) {
			logger.warn("Cannot open {}window.cfg, using the logical canvas size", base);
			return;
		}

		int width = 0, height = 0;
		bool windowed = true, resizable = false;
		std::string line;
		int lineNumber = 0;
		while (std::getline(file, line)) {
			++lineNumber;
			if (lineNumber == 1 && line.starts_with("\xEF\xBB\xBF"))
				line.erase(0, 3); // UTF-8 BOM
			std::istringstream row(line.substr(0, line.find('#')));
			std::string key;
			if (!(row >> key))
				continue;

			row >> std::boolalpha;
			if (key == "size")
				row >> width >> height;
			else if (key == "windowed")
				row >> windowed;
			else if (key == "resizable")
				row >> resizable;
			else
				row.setstate(std::ios::failbit);

			std::string extra;
			if (!row || (row >> extra)) {
				logger.warn("Invalid window.cfg line {}, using the logical canvas size", lineNumber);
				return;
			}
		}

		if (file.bad() || width <= 0 || height <= 0) {
			logger.warn("Expected a positive size in window.cfg, using the logical canvas size");
			return;
		}

		// 完整读取并校验后再应用，避免只更新一部分窗口设置。
		stg.SetWindowSize(width, height);
		stg.SetWindowed(windowed);
		stg.SetResizable(resizable);
		logger.info("Window configuration: {}x{}, windowed={}, resizable={}", width, height, windowed, resizable);
	}
}
