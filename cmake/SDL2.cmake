# SDL2 for the MINO_SDL2 shell. Creates `mino_sdl`: SDL2 plus the SDL3 API
# subset in platform/sdl2/ that the standalone shell sources are written to.
#
# Found in this order: an SDL2 CMake package, pkg-config `sdl2`, or the cache
# variables SDL2_INCLUDE_DIR (the directory holding SDL.h) and SDL2_LIBRARY.
add_library(mino_sdl INTERFACE)
target_include_directories(mino_sdl INTERFACE
    "${PROJECT_SOURCE_DIR}/platform/sdl2/include" "${PROJECT_SOURCE_DIR}/platform/sdl2")
target_compile_definitions(mino_sdl INTERFACE MINO_SDL2)

set(SDL2_INCLUDE_DIR "" CACHE PATH "Directory containing SDL.h (only if no SDL2 package is found)")
set(SDL2_LIBRARY "" CACHE FILEPATH "SDL2 library (only if no SDL2 package is found)")

if(SDL2_INCLUDE_DIR AND SDL2_LIBRARY)
    target_include_directories(mino_sdl INTERFACE "${SDL2_INCLUDE_DIR}")
    target_link_libraries(mino_sdl INTERFACE "${SDL2_LIBRARY}")
    set(_mino_sdl2_source "${SDL2_LIBRARY}")
else()
    find_package(SDL2 CONFIG QUIET)
    if(TARGET SDL2::SDL2)
        target_link_libraries(mino_sdl INTERFACE SDL2::SDL2)
        set(_mino_sdl2_source "SDL2 package ${SDL2_VERSION}")
    else()
        find_package(PkgConfig QUIET)
        if(PKG_CONFIG_FOUND)
            pkg_check_modules(MINO_SDL2_PC IMPORTED_TARGET sdl2>=2.24)
        endif()
        if(TARGET PkgConfig::MINO_SDL2_PC)
            target_link_libraries(mino_sdl INTERFACE PkgConfig::MINO_SDL2_PC)
            set(_mino_sdl2_source "pkg-config sdl2 ${MINO_SDL2_PC_VERSION}")
        else()
            message(FATAL_ERROR "MINO_SDL2: SDL2 not found. Install SDL2 development files or set "
                "SDL2_INCLUDE_DIR and SDL2_LIBRARY.")
        endif()
    endif()
endif()
message(STATUS "OpenMinotaur SDL2 shell: ${_mino_sdl2_source}")

# Optional check targets elsewhere still name SDL3::SDL3; resolve them here.
if(NOT TARGET SDL3::SDL3)
    add_library(SDL3::SDL3 ALIAS mino_sdl)
endif()
