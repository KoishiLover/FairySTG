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

add_subdirectory(external/SDL EXCLUDE_FROM_ALL)
add_subdirectory(engine)