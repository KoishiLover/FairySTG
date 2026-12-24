cmake_minimum_required(VERSION 3.24) 

project(FairySTG 
	VERSION 0.1.0 
	LANGUAGES C CXX 
)

# ====================
# C++ config 
# ====================

set(CMAKE_CXX_STANDARD 20) 
set(CMAKE_CXX_STANDARD_REQUIRED on)
set(CMAKE_CXX_EXTENSIONS off)

set(SDL_SHARED OFF CACHE BOOL "Build SDL3 Shared Library")
set(SDL_STATIC ON CACHE BOOL "Build SDL3 Static Library")

foreach(dependency IN ITEMS SDL SDL_mixer tomlplusplus)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/${dependency}/CMakeLists.txt")
        message(FATAL_ERROR "Missing submodule external/${dependency}. Run git submodule update --init from the FairySTG root.")
    endif()
endforeach()

add_subdirectory(external/SDL EXCLUDE_FROM_ALL)

# Keep BUILD_SHARED_LIBS local to SDL3_mixer. Use its built-in decoders only.
function(fairystg_add_sdl_mixer)
    set(BUILD_SHARED_LIBS OFF)
    set(SDLMIXER_VENDORED OFF)
    set(SDLMIXER_WAVE ON)
    set(SDLMIXER_VORBIS_STB ON)
    set(SDLMIXER_VORBIS_VORBISFILE OFF)
    set(SDLMIXER_VORBIS_TREMOR OFF)
    set(SDLMIXER_MP3_MPG123 OFF)
    set(SDLMIXER_FLAC_LIBFLAC OFF)
    set(SDLMIXER_GME OFF)
    set(SDLMIXER_MOD OFF)
    set(SDLMIXER_MIDI OFF)
    set(SDLMIXER_OPUS OFF)
    set(SDLMIXER_WAVPACK OFF)
    add_subdirectory(external/SDL_mixer EXCLUDE_FROM_ALL)
endfunction()

fairystg_add_sdl_mixer()
add_subdirectory(external/tomlplusplus EXCLUDE_FROM_ALL)
add_subdirectory(engine)
