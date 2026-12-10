add_executable (FairySTG   
	"platform/platform.h"
	"main.cpp"
	"platform/platform.cpp"  "FairySTG.h" "FairySTG.cpp" "render/render.h" "render/render.cpp" "render/texture.h" "render/texture.cpp")

if (CMAKE_VERSION VERSION_GREATER 3.24)
  set_property(TARGET FairySTG PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(FairySTG PRIVATE SDL3::SDL3-static)

if(MSVC)
	target_compile_options(FairySTG PRIVATE /utf-8)
endif()