#include"log_system.h"
#include<algorithm>
#include<exception>
#include<filesystem>
#include<iostream>
#include<system_error>
#include<chrono>
#include<format>
#include<sstream>
#include<vector>

namespace fairy {

	namespace {
		namespace fs = std::filesystem;
		using LogTime = std::chrono::local_time<std::chrono::milliseconds>;

		auto localTimeNow() {
			using namespace std::chrono;
			const auto now = floor<milliseconds>(system_clock::now());
			return current_zone()->to_local(now);
		}

		std::string logFileName(LogTime time) {
			return std::format("{:%F_%H-%M-%S}.log", time);
		}

		bool isLogFileName(const fs::path& name) {
			if (name.extension() != ".log")
				return false;

			// 解析后重新生成文件名，排除 latest.log、无效日期和格式不符的文件。
			const auto utf8 = name.u8string();
			std::istringstream input(std::string(utf8.begin(), utf8.end()));
			LogTime time;
			input >> std::chrono::parse("%F_%H-%M-%S.log", time);
			return input && name == logFileName(time);
		}

		std::size_t trimLogHistory(const fs::path& current, std::size_t maxHistory) {
			const auto directory = current.parent_path();
			if (maxHistory == 0 || !fs::is_directory(fs::symlink_status(directory)))
				return 0;

			std::vector<fs::path> history;
			for (const auto& entry : fs::directory_iterator(directory)) {
				const auto& path = entry.path();
				if (path != current && fs::is_regular_file(entry.symlink_status()) && isLogFileName(path.filename()))
					history.push_back(path);
			}

			// 本次日志单独占一个名额，即使系统时钟回拨也要保留。
			if (history.size() < maxHistory)
				return 0;

			// 文件名中的年月日和时间均按固定宽度补零，字典序就是启动时间顺序。
			std::sort(history.begin(), history.end());
			const auto removeCount = history.size() - (maxHistory - 1);
			std::size_t failed = 0;
			for (std::size_t i = 0; i < removeCount; ++i) {
				// 被占用的文件留到下次启动再试，不能用更新的日志补删。
				std::error_code ec;
				fs::remove(history[i], ec);
				if (ec)
					++failed;
			}
			return failed;
		}

		std::string_view levelName(LogLevel level) noexcept{
			switch (level) {
			case LogLevel::Trace: return "TRACE";
			case LogLevel::Debug: return "DEBUG";
			case LogLevel::Info:  return "INFO";
			case LogLevel::Warn:  return "WARN";
			case LogLevel::Error: return "ERROR";
			case LogLevel::Fatal: return "FATAL";
			}
			return "UNKNOWN";
		}
	}

	bool LogSystem::init() {
		// 首次初始化时确定文件名，延迟开启文件输出时仍沿用启动时间。
		if (fileName_.empty())
			fileName_ = logFileName(localTimeNow());

		if (fileEnabled_ && !openFile())
			return false;

		initialized_ = true;
		return true;
	}

	bool LogSystem::setFileEnabled(bool enabled) {
		if (initialized_ && enabled && !openFile())
			return false;

		fileEnabled_ = enabled;
		return true;
	}

	bool LogSystem::openFile() {
		if (file_.is_open()) {
			return file_.good();
		}

		const fs::path directory = "logs";
		std::error_code ec;
		fs::create_directories(directory, ec);

		if (ec) {
			if (consoleEnabled_)
				std::cerr << ec.message() << '\n';
			return false;
		}

		const fs::path path = directory / fileName_;

		file_.open(path, std::ios::app);

		if (!file_) {
			if (consoleEnabled_)
				std::cerr << "打开日志文件失败 " << path << '\n';
			return false;
		}

		// 只在首次成功打开文件后清理，历史日志的访问错误不阻止引擎启动。
		try {
			const auto failed = trimLogHistory(path, maxHistory_);
			if (failed && consoleEnabled_)
				std::cerr << "未能删除 " << failed << " 份过期日志\n";
		} catch (const std::exception& e) {
			if (consoleEnabled_)
				std::cerr << "清理历史日志失败 " << e.what() << '\n';
		}

		return true;
	}

	bool LogSystem::write(LogLevel level, std::string_view message) {
		if (!initialized_)
			return false;

		if (!shouldLog(level))
			return true;

		const auto line = std::format("[{:%F %T}] [{}] {}\n", localTimeNow(), levelName(level), message);

		if (consoleEnabled_)
			std::clog << line << std::flush;
		if (fileEnabled_)
			file_ << line << std::flush;

		return (!consoleEnabled_ || std::clog.good()) && (!fileEnabled_ || file_.good());
	}

	LogSystem& defaultLogger() {
		static LogSystem logger;
		return logger;
	}
}
