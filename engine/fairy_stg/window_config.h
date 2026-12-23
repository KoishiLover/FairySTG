#pragma once

namespace fairy {
	class FairySTG;
	class LogSystem;

	/// 在创建窗口前读取程序目录中的 window.cfg，配置无效时保留引擎默认值。
	void applyWindowConfig(FairySTG& stg, LogSystem& logger);
}
