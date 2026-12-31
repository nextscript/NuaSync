cmake_minimum_required(VERSION 3.24)
project(NuaSync VERSION 1.0.0 LANGUAGES CXX RC)
if(NOT MSVC)
  message(FATAL_ERROR "NuaSync benoetigt MSVC und das Windows SDK.")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
add_compile_options(/utf-8 /W4 /wd4324 /permissive- /Zc:__cplusplus /EHsc /guard:cf $<$<CONFIG:Release>:/Zi>)
add_compile_options(/Brepro)
add_link_options(/Brepro /guard:cf $<$<CONFIG:Release>:/DEBUG> $<$<CONFIG:Release>:/OPT:REF> $<$<CONFIG:Release>:/OPT:ICF>)
add_compile_definitions(_CRT_SECURE_NO_WARNINGS UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00 NTDDI_VERSION=0x0A00000C
  QT_NO_CAST_TO_ASCII QT_NO_KEYWORDS NUASYNC_VERSION="${PROJECT_VERSION}")
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Network Svg LinguistTools)
include_directories(include src)

file(GLOB_RECURSE CORE_SRC CONFIGURE_DEPENDS
  src/dsp/*.cpp src/dsp/*.h src/graph/*.h src/capture/*.cpp src/capture/*.h src/render/*.cpp src/render/*.h
  src/windows/*.h src/devices/*.cpp src/devices/*.h src/sessions/*.cpp src/sessions/*.h
  src/processes/*.cpp src/processes/*.h src/routing/*.cpp src/routing/*.h src/game_detection/*.cpp src/game_detection/*.h
  src/settings/*.cpp src/settings/*.h src/ipc/*.cpp src/ipc/*.h src/diagnostics/*.cpp src/diagnostics/*.h
  include/audiorouter/*.h)
add_library(nuasync_core STATIC ${CORE_SRC})
target_link_libraries(nuasync_core PUBLIC Qt6::Core Qt6::Network ole32 mmdevapi avrt version cfgmgr32 shell32 advapi32 runtimeobject propsys uuid ksuser)

# Must stay above the include: cmake/Ui.cmake already uses it.
option(NUASYNC_TESTS "Tests bauen" ON)
include(cmake/Apps.cmake)

if(NUASYNC_TESTS)
  include(FetchContent)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(googletest URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926)
  FetchContent_MakeAvailable(googletest)
  enable_testing()
  include(GoogleTest)
  file(GLOB UNIT_SRC CONFIGURE_DEPENDS tests/unit/*.cpp)
  add_executable(nuasync_tests ${UNIT_SRC})
  target_include_directories(nuasync_tests PRIVATE driver/common)
  target_compile_definitions(nuasync_tests PRIVATE FIXTURES="${CMAKE_SOURCE_DIR}/tests/fixtures")
  target_link_libraries(nuasync_tests PRIVATE nuasync_core GTest::gtest_main)
endif()
if(NUASYNC_TESTS)
  add_executable(nuasync_tone tests/signal_generator/tone.cpp)
  target_compile_definitions(nuasync_tone PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(nuasync_tone PRIVATE nuasync_core)
endif()
