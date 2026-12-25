cmake_minimum_required(VERSION 3.21)
project(HayaVI CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "ViceHook plugins are x64 only")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # no VC++ redist needed

# The ViceHook SDK bundled with this project. It must be the same version as the installed
# ViceHook.dll, or older (now 0.27.0).
set(VICEHOOK_SDK "${CMAKE_SOURCE_DIR}/sdk/vicehook-0.27.0" CACHE PATH "ViceHook SDK folder (inc/ and lib/)")

# Kerosene's addon interface: a single header, so the mod has its page in the Kerosene menu.
set(KEROSENE_ADDON "${CMAKE_SOURCE_DIR}/sdk/kerosene-addon-1.3" CACHE PATH "Folder with kerosene_addon.h")

add_library(HayaVI SHARED src/plugin.cpp)
set_target_properties(HayaVI PROPERTIES SUFFIX ".asi")
target_include_directories(HayaVI PRIVATE "${VICEHOOK_SDK}/inc" "${KEROSENE_ADDON}")
target_link_libraries(HayaVI PRIVATE "${VICEHOOK_SDK}/lib/ViceHook.lib")
target_compile_definitions(HayaVI PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)

# The mod's version, shown in the Kerosene menu. The Release workflow updates the VERSION file.
file(STRINGS "${CMAKE_SOURCE_DIR}/VERSION" HAYAVI_VERSION LIMIT_COUNT 1)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/VERSION")
target_compile_definitions(HayaVI PRIVATE "MOD_VERSION=\"${HAYAVI_VERSION}\"")
target_compile_options(HayaVI PRIVATE /W4 /WX /utf-8)

# vhsim, the plugin simulator, in build/vhsim: tests the plugin without opening the game.
option(VICEHOOK_SIM "Build vhsim, the plugin simulator" ON)
if(VICEHOOK_SIM AND EXISTS "${VICEHOOK_SDK}/sim/CMakeLists.txt")
  add_subdirectory("${VICEHOOK_SDK}/sim" vhsim-build)
endif()
