add_executable (FairySTG   
	"platform/platform.h"
	"main.cpp"
	 "platform/platform.cpp"  "FairySTG.h" "FairySTG.cpp")

if (CMAKE_VERSION VERSION_GREATER 3.24)
  set_property(TARGET FairySTG PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(FairySTG PRIVATE SDL3::SDL3-static)
