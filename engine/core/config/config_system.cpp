#include "config_system.h"
#include <toml++/toml.hpp>
#include <concepts>
#include <iostream>
#include <string_view>
#include <fstream>
#include <utility>
#include <cstdint>

namespace fairy {
	bool ConfigSystem::validate(const EngineConfig& config) {
		const auto& window = config.window;

		if (window.width.has_value() != window.height.has_value())
			return false;

		if (window.width && (*window.width <= 0 || *window.height <= 0))
			return false;

		if (config.render.canvasWidth <= 0 || config.render.canvasHeight <= 0)
			return false;

		if (config.time.targetFps < 0)
			return false;

		return config.log.minLevel <= LogLevel::Fatal;
	}

	bool ConfigSystem::setConfig(const EngineConfig& cfg) {
		if (!validate(cfg))
			return false;

		config_ = cfg;

		return true;
	}

	void ConfigSystem::reset() noexcept {
		config_ = defaultConfig_;
	}

	namespace {

		template<std::integral T>
		bool readField(toml::node_view<const toml::node> node, T& out) {
			if (!node)
				return true;

			if constexpr (std::same_as<T, bool>) {
				if (!node.is_boolean())
					return false;
			}
			else {
				if (!node.is_integer())
					return false;
			}

			const auto value = node.value<T>();

			if (!value)
				return false;

			out = *value;

			return true;
		}

		// 缺失的字段沿用上一层配置，显式的 false 和 0 也要读取。
		template<std::integral T>
		bool readField(toml::node_view<const toml::node> node, std::optional<T>& out) {
			if (!node)
				return true;

			T value{};
			if (!readField(node, value))
				return false;

			out = value;
			return true;
		}

		bool readWindow(toml::node_view<const toml::node> node, WindowConfig& window) {
			if (!node)
				return true;
			if (!node.is_table())
				return false;

			return readField(node["width"], window.width)
				&& readField(node["height"], window.height)
				&& readField(node["windowed"], window.windowed)
				&& readField(node["resizable"], window.resizable);
		}

		bool readLogLevel(toml::node_view<const toml::node> node, LogLevel& out) {
			if (!node)
				return true;

			const auto name = node.value_exact<std::string_view>();
			if (!name)
				return false;

			if (*name == "trace")
				out = LogLevel::Trace;
			else if (*name == "debug")
				out = LogLevel::Debug;
			else if (*name == "info")
				out = LogLevel::Info;
			else if (*name == "warn")
				out = LogLevel::Warn;
			else if (*name == "error")
				out = LogLevel::Error;
			else if (*name == "fatal")
				out = LogLevel::Fatal;
			else
				return false;

			return true;
		}

		bool readLog(toml::node_view<const toml::node> node, LogConfig& log) {
			if (!node)
				return true;
			if (!node.is_table())
				return false;

			return readLogLevel(node["min_level"], log.minLevel)
				&& readField(node["max_history"], log.maxHistory)
				&& readField(node["file_enabled"], log.fileEnabled)
				&& readField(node["console_enabled"], log.consoleEnabled);
		}

		bool applyTable(const toml::table& table, EngineConfig& config) {
			const auto time = table["time"];
			const auto render = table["render"];

			if (time && !time.is_table())
				return false;

			if (render && !render.is_table())
				return false;

			return readWindow(table["window"], config.window)
				&& readLog(table["log"], config.log)
				&& readField(time["target_fps"], config.time.targetFps)
				&& readField(render["canvas_width"], config.render.canvasWidth)
				&& readField(render["canvas_height"], config.render.canvasHeight)
				&& readField(render["vsync"], config.render.vsync);
		}

		bool writeTable(const std::filesystem::path& path, const toml::table& root) {
			namespace fs = std::filesystem;
			std::error_code ec;

			if (path.has_parent_path()) {
				fs::create_directories(path.parent_path(), ec);

				if (ec)
					return false;
			}

			auto tmp = path;
			tmp += ".tmp";

			if (fs::exists(tmp, ec) || ec)
				return false;

			std::ofstream file(tmp, std::ios::binary);

			if (!file)
				return false;

			file << root;
			file.close();

			if (file) {
				fs::rename(tmp, path, ec);

				if (!ec)
					return true;
			}

			fs::remove(tmp, ec);
			return false;
		}
	}

	bool ConfigSystem::load(
		const std::filesystem::path& defaultPath,
		const std::filesystem::path& userPath)
	{
		try {
			EngineConfig defaults{};

			const auto project = toml::parse_file(defaultPath.u8string());

			if (!applyTable(project, defaults) || !validate(defaults))
				return false;

			EngineConfig current = defaults;

			if (!userPath.empty() && std::filesystem::exists(userPath)) {
				// 避免 save() 用差异配置覆盖项目默认文件。
				if (std::filesystem::equivalent(defaultPath, userPath))
					return false;

				const auto user = toml::parse_file(userPath.u8string());

				if (!applyTable(user, current) || !validate(current))
					return false;
			}

			userConfigPath_ = userPath.empty() ? userPath : std::filesystem::absolute(userPath);
			defaultConfig_ = defaults;
			config_ = current;

			return true;

		}
		catch (const toml::parse_error& e) {
			std::cerr << e << '\n';
			return false;
		}
		catch (const std::filesystem::filesystem_error& e) {
			std::cerr << e.what() << '\n';
			return false;
		}
	}

	bool ConfigSystem::save() const {
		if (userConfigPath_.empty())
			return false;

		const auto& c = config_;
		const auto& d = defaultConfig_;

		if (!std::in_range<std::int64_t>(c.log.maxHistory))
			return false;

		// 省略字段表示继承，无法用省略表示清空项目中已指定的值。
		if ((!c.window.width && d.window.width) ||
			(!c.window.height && d.window.height) ||
			(!c.log.consoleEnabled && d.log.consoleEnabled))
			return false;

		toml::table root;
		toml::table window;
		toml::table render;
		toml::table time;
		toml::table log;

		if (c.time.targetFps != d.time.targetFps)
			time.insert("target_fps", c.time.targetFps);

		if (c.render.canvasHeight != d.render.canvasHeight)
			render.insert("canvas_height", c.render.canvasHeight);

		if (c.render.canvasWidth != d.render.canvasWidth)
			render.insert("canvas_width", c.render.canvasWidth);

		if (c.render.vsync != d.render.vsync)
			render.insert("vsync", c.render.vsync);

		if (c.window.width && c.window.width != d.window.width)
			window.insert("width", *c.window.width);

		if (c.window.height && c.window.height != d.window.height)
			window.insert("height", *c.window.height);

		if (c.window.windowed != d.window.windowed)
			window.insert("windowed", c.window.windowed);

		if (c.window.resizable != d.window.resizable)
			window.insert("resizable", c.window.resizable);

		constexpr std::string_view names[] = {
			"trace",
			"debug",
			"info",
			"warn",
			"error",
			"fatal"
		};

		if (c.log.minLevel != d.log.minLevel) {
			const auto index = static_cast<std::size_t>(c.log.minLevel);

			log.insert("min_level", names[index]);
		}

		if (c.log.maxHistory != d.log.maxHistory)
			log.insert("max_history",
				static_cast<std::int64_t>(c.log.maxHistory));

		if (c.log.fileEnabled != d.log.fileEnabled)
			log.insert("file_enabled", c.log.fileEnabled);

		if (c.log.consoleEnabled &&
			c.log.consoleEnabled != d.log.consoleEnabled)
		{
			log.insert("console_enabled", *c.log.consoleEnabled);
		}

		if (!window.empty())
			root.insert("window", std::move(window));

		if (!render.empty())
			root.insert("render", std::move(render));

		if (!time.empty())
			root.insert("time", std::move(time));

		if (!log.empty())
			root.insert("log", std::move(log));

		return writeTable(userConfigPath_, root);
	}
}
