#pragma once

#include<cstddef>
#include<fstream>
#include<string>
#include<string_view>
#include<format>
#include<utility>

namespace fairy {

	enum class LogLevel {
		Trace,
		Debug,
		Info,
		Warn,
		Error,
		Fatal
	};

	class LogSystem {
	public:
		LogSystem() = default;

		LogSystem(const LogSystem&) = delete;
		LogSystem& operator=(const LogSystem&) = delete;

		LogSystem(LogSystem&&) = delete;
		LogSystem& operator= (LogSystem&&) = delete;

		[[nodiscard]] bool init();

		[[nodiscard]] bool write(LogLevel level, std::string_view message);

		void setConsoleEnabled(bool enabled) noexcept {
			consoleEnabled_ = enabled;
		}

		/// 初始化前只保存设置。运行时启用失败则保留原设置，禁用时保留已打开的文件流。
		[[nodiscard]] bool setFileEnabled(bool enabled);

		/// 首次打开日志文件前设置保留总数，包含本次日志。0 表示不限制。
		void setMaxHistory(std::size_t count) noexcept {
			maxHistory_ = count;
		}

		void setMinLevel(LogLevel level) noexcept {
			minLevel_ = level;
		}

		/// 判断是否有启用的输出目标且等级达标，可在计算高开销参数前调用。
		[[nodiscard]] bool shouldLog(LogLevel level) const noexcept {
			return (consoleEnabled_ || fileEnabled_) && level >= minLevel_;
		}

		/// 供 noexcept 的引擎接口调用，格式化或写入失败时返回 false。
		template<typename... Args>
		[[nodiscard]] bool log(LogLevel level, std::format_string<Args...> fmt, Args&&... args) noexcept {
			if (!initialized_)
				return false;

			if (!shouldLog(level))
				return true;

			try {
				return write(level, std::format(fmt, std::forward<Args>(args)...));
			} catch (...) {
				return false;
			}
		}

		template<typename... Args>
		void trace(std::format_string<Args...> fmt, Args&&... args) noexcept {
			static_cast<void>(log(LogLevel::Trace, fmt, std::forward<Args>(args)...));
		}

		template<typename... Args>
		void debug(std::format_string<Args...> fmt, Args&&... args) noexcept {
			static_cast<void>(log(LogLevel::Debug, fmt, std::forward<Args>(args)...));
		}

		template<typename... Args>
		void info(std::format_string<Args...> fmt, Args&&... args) noexcept {
			static_cast<void>(log(LogLevel::Info, fmt, std::forward<Args>(args)...));
		}

		template<typename... Args>
		void warn(std::format_string<Args...> fmt, Args&&... args) noexcept {
			static_cast<void>(log(LogLevel::Warn, fmt, std::forward<Args>(args)...));
		}

		template<typename... Args>
		void error(std::format_string<Args...> fmt, Args&&... args) noexcept {
			static_cast<void>(log(LogLevel::Error, fmt, std::forward<Args>(args)...));
		}

		/// 记录严重错误，是否终止程序由调用者决定。
		template<typename... Args>
		void fatal(std::format_string<Args...> fmt, Args&&... args) noexcept {
			static_cast<void>(log(LogLevel::Fatal, fmt, std::forward<Args>(args)...));
		}

	private:
		[[nodiscard]] bool openFile();

		std::string fileName_;
		std::ofstream file_;
		std::size_t maxHistory_ = 10;
		LogLevel minLevel_ = LogLevel::Trace;
		bool initialized_ = false;
		bool fileEnabled_ = true;
#ifdef NDEBUG
		bool consoleEnabled_ = false;
#else
		bool consoleEnabled_ = true;
#endif
	};

	[[nodiscard]] LogSystem& defaultLogger();
}
