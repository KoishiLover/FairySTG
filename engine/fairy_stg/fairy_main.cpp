#include "fairy_stg.h"
#include "window_config.h"
#include "../core/log/log_system.h"
#include <iostream>

int main(int, char**)
{
	// 先构造日志器，保证引擎析构期间仍能记录日志。
	auto& logger = fairy::defaultLogger();
	if (!logger.init()) {
		std::cerr << "Failed to initialize FairySTG logging.\n";
		return -1;
	}

	logger.info("Starting FairySTG");
	auto& stg = fairy::FairySTG::instance();
	fairy::applyWindowConfig(stg, logger);

	if (!stg.init()) {
		logger.fatal("FairySTG initialization failed");
		return -1;
	}

	const int result = stg.run();
	logger.info("FairySTG main loop exited with code {}", result);
	return result;
}
