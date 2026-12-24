#pragma once
#include "config.h"
#include <filesystem>

namespace fairy {
	/// @brief 管理项目默认配置和用户配置。由调用方将配置应用到引擎各模块。
	class ConfigSystem {
	public:

		ConfigSystem() = default;
		~ConfigSystem() = default;

		/// @brief 在内置默认值的基础上，依次加载项目配置和用户配置。
		/// @param defaultPath 项目默认配置文件路径。
		/// @param userPath 用户配置文件路径，后续 save() 写入此处，不能与项目配置指向同一文件。
		/// 传入空路径时只读取项目配置，并禁用本次加载后的保存。
		/// @return 加载并校验成功时返回 true。用户文件不存在时沿用项目默认配置。
		/// @note 加载失败时保留原有配置和保存路径。
		[[nodiscard]] bool load(
			const std::filesystem::path& defaultPath,
			const std::filesystem::path& userPath
		);

		/// @brief 仅将相对项目默认值有变化的字段写入用户配置文件。
		/// @return 保存成功时返回 true，未设置路径、无法表示差异或写入失败时返回 false。
		[[nodiscard]] bool save() const;

		/// @brief 将内存中的当前配置恢复为项目默认值，保留用户配置文件及其路径。
		void reset() noexcept;

		/// @brief 获取当前配置的只读引用。
		/// @return 引用指向本对象持有的配置。需要独立编辑时应先复制一份。
		[[nodiscard]] const EngineConfig& config() const noexcept {
			return config_;
		}

		/// @brief 校验并替换内存中的当前配置，持久化需另行调用 save()。
		/// @param config 待应用的完整配置。
		/// @return 更新成功时返回 true，校验失败时返回 false 并保留原配置。
		[[nodiscard]] bool setConfig(const EngineConfig& config);

	private:
		EngineConfig defaultConfig_; ///< 应用用户设置前的项目配置，供 reset() 使用。
		EngineConfig config_;        ///< 当前配置，初始值由 EngineConfig 提供。

		std::filesystem::path userConfigPath_; ///< 最近一次成功加载时指定的用户文件路径。

		/// @brief 检查配置值的合法性，不修改配置或访问文件。
		/// @param config 待检查的配置。
		/// @return 窗口与画布尺寸、目标帧率和日志等级均有效时返回 true。
		/// @note 允许省略窗口尺寸。目标帧率为 0 表示不限帧，日志保留数为 0 表示不限份数。
		[[nodiscard]] static bool validate(const EngineConfig& config);
	};
}
