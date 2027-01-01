add_executable (FairySTG   
	"platform/platform.h"
	"fairy_stg/fairy_main.cpp"
	"fairy_stg/IGame.h"
	"../game/demo_game.h"
	"fairy_stg/fairy_stg.h"
	"fairy_stg/fairy_stg.cpp"
	"platform/platform.cpp"
    "render/render.h" "render/render.cpp"
    "resource/texture/texture.h" "resource/texture/texture.cpp"
    "core/world/world_system.h" "core/world/world_system.cpp"
    "resource/texture/sprite.h" "resource/texture/sprite.cpp"
    "resource/resource_manager.cpp" "resource/resource_manager.h"
    "core/color/color.h"
    "fairy_stg/fairy_stg_api.cpp"
    "core/time_system/time_system.h" "core/time_system/time_system.cpp"
    "core/game_object/game_object.h" "core/game_object/object_class.h"
    "core/game_object/game_object.cpp" "core/container/object_pool.hpp"
    "core/game_object/game_object_manager.h" "core/game_object/game_object_manager.cpp"
    "math/vec2.h" "math/geometry.h" "math/intersection.h" "core/game_object/collision.cpp"
    "core/input/key_code.h" "core/input/input_system.h" "core/input/input_system.cpp"
    "audio/audio_system.cpp" "audio/audio_system.h" "resource/sound/sound.h" "resource/sound/sound.cpp" "resource/sound/music.h" "resource/sound/music.cpp"
    "core/log/log_level.h" "core/log/log_system.h" "core/log/log_system.cpp"
    "core/config/config.h" "core/config/config_system.h" "core/config/config_system.cpp"
    "core/game_object/object_ref.hpp"
 "resource/render_resource.h" "resource/texture/animation.h" "resource/texture/animation.cpp")

# Refresh project defaults on every build without touching the player's user.toml.
add_custom_target(FairySTGConfig
    COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:FairySTG>"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${PROJECT_SOURCE_DIR}/config/engine.toml" "$<TARGET_FILE_DIR:FairySTG>/engine.toml"
    VERBATIM)
add_dependencies(FairySTG FairySTGConfig)

if (CMAKE_VERSION VERSION_GREATER 3.24)
  set_property(TARGET FairySTG PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(FairySTG PRIVATE
    SDL3_mixer::SDL3_mixer-static
    SDL3::SDL3-static
    tomlplusplus::tomlplusplus
)

# DXC is bundled with the Windows SDK, but may be absent from PATH.
if(WIN32)
    cmake_host_system_information(RESULT kits_root QUERY WINDOWS_REGISTRY
        "HKLM/SOFTWARE/Microsoft/Windows Kits/Installed Roots" VALUE KitsRoot10)
    if(kits_root)
        file(TO_CMAKE_PATH "${kits_root}" kits_root)
        file(GLOB sdk_bins "${kits_root}/bin/10.*/x64")
        list(SORT sdk_bins COMPARE NATURAL ORDER DESCENDING)
    endif()
endif()
find_program(DXC_EXECUTABLE NAMES dxc HINTS ${sdk_bins} REQUIRED)

set(shader_dir "${CMAKE_CURRENT_SOURCE_DIR}/render/shader")
set(generated_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_include_directories(FairySTG PRIVATE "${generated_dir}")

function(compile_sprite_shader name profile entry symbol)
    set(source "${shader_dir}/sprite/${name}.hlsl")
    set(header "${generated_dir}/${name}.h")
    add_custom_command(
        OUTPUT "${header}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${generated_dir}"
        COMMAND "${DXC_EXECUTABLE}" -T "${profile}" -E "${entry}"
                -Fh "${header}" -Vn "${symbol}" "${source}"
        MAIN_DEPENDENCY "${source}"
        DEPENDS "${shader_dir}/common/sprite_common.hlsli"
        COMMENT "Compiling ${name}.hlsl"
        VERBATIM
    )
    target_sources(FairySTG PRIVATE "${header}")
endfunction()

compile_sprite_shader(sprite_vs vs_6_0 VSMain spriteVS)
compile_sprite_shader(sprite_ps ps_6_0 PSMain spritePS)

if(MSVC)
	target_compile_options(FairySTG PRIVATE /utf-8 /W4)
endif()
