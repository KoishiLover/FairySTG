#pragma once

#include <cstdint>

namespace fairy {
	/// 按严重程度递增排列，供日志等级过滤使用。
	enum class LogLevel : std::uint8_t {
		Trace,
		Debug,
		Info,
		Warn,
		Error,
		Fatal
	};
}
