#pragma once

#include "../log/log_level.h"
#include <cstddef>
#include <optional>

namespace fairy {
	/// 合并配置后，宽高应同时为正整数或同时省略。省略时使用逻辑画布尺寸。
	struct WindowConfig {
		std::optional<int> width;
		std::optional<int> height;
		bool windowed = true;    ///< 是否以窗口模式启动。
		bool resizable = false;  ///< 是否允许拖动窗口边框调整大小。
	};

	/// <summary>
	/// 渲染配置数据
	/// </summary>
	struct RenderConfig {
		int canvasWidth = 960;  //逻辑分辨率宽度
		int canvasHeight = 540; //逻辑分辨率高度
		bool vsync = false;    //是否启用垂直同步
	};

	/// <summary>
	/// 时间配置数据
	/// </summary>
	struct TimeConfig {
		int targetFps = 60;        //目标帧率
	};

	/// <summary>
	/// 日志配置数据
	/// </summary>
	struct LogConfig {
		LogLevel minLevel = LogLevel::Trace;  ///< 最低输出等级。
		std::size_t maxHistory = 10;          ///< 含本次日志的保留总数，0 表示不限制。
		bool fileEnabled = true;              ///< 是否输出到文件。
		std::optional<bool> consoleEnabled;   ///< 未指定时沿用 Debug 或 Release 的默认设置。
	};

	struct EngineConfig {
		WindowConfig window;
		RenderConfig render;
		TimeConfig time;
		LogConfig log;
	};
}
