cmake_minimum_required(VERSION 3.24)

set(LIBFPV_DIR "$ENV{HOME}/Projects/libfpv" CACHE PATH "libfpv source checkout")
# Local development builds only (tools/deploy.sh), never CI or releases: must
# match a libfpv built with -DLIBFPV_KAMIKAZE=ON (the frame's layout changes,
# libfpv docs/INTEGRATION.md "Build the game for the same kind of libfpv").
# The core refuses a libfpv of the other kind (src/fpvapi.cpp). On a kamikaze
# dev machine (LIBFPV_KAMIKAZE_DEV=1 or true, libfpv CLAUDE.md) it defaults to
# ON; CI never sets the variable.
set(_kamikaze_default OFF)
if("$ENV{LIBFPV_KAMIKAZE_DEV}" STREQUAL "1" OR "$ENV{LIBFPV_KAMIKAZE_DEV}" STREQUAL "true")
  set(_kamikaze_default ON)
endif()
option(P2FPV_KAMIKAZE "Local dev build against a kamikaze libfpv" ${_kamikaze_default})

if(APPLE)
  # macOS: Portal 2 recompiled by source-recomp (the Linux build, as a native
  # arm64 app). The mod is a native plugin it loads in place of a Linux module.
  set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "")
  project(portal2_fpv CXX)
  set(LIBFPV_BUILD "${LIBFPV_DIR}/build/mac" CACHE PATH "libfpv macOS build dir")
else()
  # Build with: cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-i686.cmake
  # RC: the binaries' VERSIONINFO (src/version.rc)
  project(portal2_fpv CXX RC)
  if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Portal 2 is 32-bit on Windows: configure with cmake/mingw-w64-i686.cmake")
  endif()
  set(LIBFPV_BUILD "${LIBFPV_DIR}/build/win32" CACHE PATH "libfpv i686 build dir")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CORE_SOURCES
  src/core.cpp
  src/crash.cpp
  src/sdk.cpp
  src/fpvapi.cpp
  src/render.cpp
  src/audio.cpp
  src/drone.cpp
  src/world.cpp
  src/gameplay.cpp
  src/pilot.cpp
  src/kamikaze.cpp
  src/devtools.cpp
  src/log.cpp
  src/paths.cpp
  src/guest.cpp
  src/video.cpp
)

if(APPLE)
  # libfpv_portal2.so: the plugin the game loads (addons/libfpv.vdf). An
  # arm64 dylib under the name the Linux engine asks for.
  add_library(p2fpv_loader MODULE src/loader_mac.cpp src/log.cpp src/paths.cpp src/guest.cpp src/platform_mac.cpp)
  set_target_properties(p2fpv_loader PROPERTIES PREFIX "" OUTPUT_NAME "libfpv_portal2" SUFFIX ".so")
  # core.dylib: the mod itself, hot-reloaded by the plugin.
  add_library(p2fpv_core MODULE ${CORE_SOURCES} src/platform_mac.cpp)
  set_target_properties(p2fpv_core PROPERTIES PREFIX "" OUTPUT_NAME "core" SUFFIX ".dylib")
  target_link_libraries(p2fpv_core PRIVATE "-framework AudioToolbox" "-framework CoreFoundation")
  foreach(target p2fpv_loader p2fpv_core)
    set_target_properties(${target} PROPERTIES CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-unused-parameter)
  endforeach()
else()
  # libfpv_portal2.dll: the server plugin Portal 2 loads (addons/libfpv.vdf).
  # It owns the log and the D3D9 hook, and hot-reloads the core.
  add_library(p2fpv_loader SHARED src/loader.cpp src/log.cpp src/paths.cpp src/guest.cpp src/platform_win.cpp
              src/loader.rc)
  set_target_properties(p2fpv_loader PROPERTIES PREFIX "" OUTPUT_NAME "libfpv_portal2")
  target_link_libraries(p2fpv_loader PRIVATE d3d9)
  # core.dll: the mod itself.
  add_library(p2fpv_core SHARED ${CORE_SOURCES} src/platform_win.cpp src/core.rc)
  set_target_properties(p2fpv_core PROPERTIES PREFIX "" OUTPUT_NAME "core")
  target_link_libraries(p2fpv_core PRIVATE winmm d3d9 psapi)
  foreach(target p2fpv_loader p2fpv_core)
    target_compile_definitions(${target} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(${target} PRIVATE
                           $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wno-unused-parameter -Wno-cast-function-type>)
    target_link_options(${target} PRIVATE -static)
  endforeach()
endif()
target_compile_definitions(p2fpv_core PRIVATE FPVLOG_APPEND)

# build_info.h: the mod's version and commit, rewritten on every build, for
# F8 > About (host_build, src/fpvapi.cpp) and the Windows VERSIONINFO.
set(P2FPV_BUILD_INFO "${CMAKE_BINARY_DIR}/generated/build_info.h")
add_custom_target(p2fpv_build_info
  COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_SOURCE_DIR} -DOUT=${P2FPV_BUILD_INFO} -P ${CMAKE_SOURCE_DIR}/cmake/build_info.cmake
  BYPRODUCTS ${P2FPV_BUILD_INFO}
  COMMENT "Build info for the About tab")

foreach(target p2fpv_loader p2fpv_core)
  add_dependencies(${target} p2fpv_build_info)
  target_include_directories(${target} PRIVATE "${CMAKE_BINARY_DIR}/generated")
  # docs/renderers: fpv_video_d3d9.h, the video feed's renderer (src/video.cpp)
  target_include_directories(${target} PRIVATE src "${LIBFPV_DIR}/include" "${LIBFPV_DIR}/docs/renderers")
  # libfpv is loaded at runtime; the header is only used for declarations.
  target_compile_definitions(${target} PRIVATE LIBFPV_STATIC)
  if(P2FPV_KAMIKAZE)
    target_compile_definitions(${target} PRIVATE LIBFPV_KAMIKAZE)
  endif()
endforeach()
