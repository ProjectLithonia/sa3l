cmake_minimum_required(VERSION 3.22.1)
project(sa3android C CXX)

get_filename_component(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../.." ABSOLUTE)
set(DEPS_DIR "${REPO_ROOT}/android/deps")

# ---- SDL2 (shared library) ----
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_HIDAPI ON CACHE BOOL "" FORCE)
add_subdirectory("${DEPS_DIR}/SDL2" "${CMAKE_BINARY_DIR}/deps/SDL2")

# ---- libogg (static) ----
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(INSTALL_DOCS OFF CACHE BOOL "" FORCE)
set(INSTALL_PKG_CONFIG_MODULE OFF CACHE BOOL "" FORCE)
set(INSTALL_CMAKE_PACKAGE_MODULE OFF CACHE BOOL "" FORCE)
add_subdirectory("${DEPS_DIR}/libogg" "${CMAKE_BINARY_DIR}/deps/libogg")

# ---- libvorbis + libvorbisenc (static) ----
set(OGG_INCLUDE_DIR "${DEPS_DIR}/libogg/include" "${CMAKE_BINARY_DIR}/deps/libogg/include" CACHE STRING "" FORCE)
set(OGG_LIBRARY ogg CACHE STRING "" FORCE)
add_subdirectory("${DEPS_DIR}/libvorbis" "${CMAKE_BINARY_DIR}/deps/libvorbis")

# ---- libpng (static) ----
set(PNG_SHARED OFF CACHE BOOL "" FORCE)
set(PNG_STATIC ON CACHE BOOL "" FORCE)
set(PNG_TESTS OFF CACHE BOOL "" FORCE)
set(PNG_EXECUTABLES OFF CACHE BOOL "" FORCE)
set(PNG_TOOLS OFF CACHE BOOL "" FORCE)
set(PNG_ARM_NEON "off" CACHE STRING "" FORCE)
add_subdirectory("${DEPS_DIR}/libpng" "${CMAKE_BINARY_DIR}/deps/libpng")

# ---- Game sources ----
file(GLOB_RECURSE SA3_SRC_FILES CONFIGURE_DEPENDS "${REPO_ROOT}/src/*.c")
file(GLOB SA3_LUA_FILES CONFIGURE_DEPENDS "${REPO_ROOT}/ext/lua/src/*.c")
set(SA3_EXT_FILES ${SA3_LUA_FILES} "${REPO_ROOT}/ext/stb/sa3_vorbis.c")

add_library(sa3 SHARED ${SA3_SRC_FILES} ${SA3_EXT_FILES})

target_include_directories(sa3 PRIVATE
    "${REPO_ROOT}/include"
    "${REPO_ROOT}/ext/lua/src"
    "${DEPS_DIR}/SDL2/include"
    "${DEPS_DIR}/libpng"
    "${CMAKE_BINARY_DIR}/deps/libpng"
    "${DEPS_DIR}/libogg/include"
    "${CMAKE_BINARY_DIR}/deps/libogg/include"
    "${DEPS_DIR}/libvorbis/include"
)

target_compile_definitions(sa3 PRIVATE
    DEBUG=0
    LUA_USE_C89
    ANDROID
)

target_compile_options(sa3 PRIVATE
    -O2
    -fwrapv
    -fsigned-char
    -Wno-implicit-function-declaration
    -Wno-parentheses-equality
    -Wno-unused-value
    -Wno-switch
)

# Relax warnings for vendored Lua / stb sources
set_source_files_properties(${SA3_EXT_FILES} PROPERTIES COMPILE_OPTIONS "-std=gnu99;-O2;-w")

target_link_libraries(sa3 PRIVATE
    SDL2
    png_static
    vorbisenc
    vorbis
    ogg
    z
    m
    log
    android
    GLESv2
    OpenSLES
)
