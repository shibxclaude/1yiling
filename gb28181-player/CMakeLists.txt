cmake_minimum_required(VERSION 3.16)
project(gbplayer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
option(GBPLAYER_TESTS "构建测试" ON)
set(FFMPEG_ROOT "" CACHE PATH "FFmpeg 开发包目录（含 include 和 lib）；留空时用 pkg-config 查找")

# 国产系统自带的 Qt 5 小版本不一，只使用 5.12 已有的接口
find_package(Qt5 5.12 REQUIRED COMPONENTS Core Gui Network WebSockets Multimedia Qml Quick QuickControls2 Widgets)
add_definitions(-DQT_DEPRECATED_WARNINGS -DQT_DISABLE_DEPRECATED_BEFORE=0x050c00)

add_library(ffmpeg INTERFACE)
if(FFMPEG_ROOT)
  target_include_directories(ffmpeg INTERFACE "${FFMPEG_ROOT}/include")
  foreach(lib avformat avcodec swscale swresample avutil)
    find_library(FF_${lib} NAMES ${lib} PATHS "${FFMPEG_ROOT}/lib" NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH REQUIRED)
    target_link_libraries(ffmpeg INTERFACE "${FF_${lib}}")
  endforeach()
else()
  find_package(PkgConfig REQUIRED)
  # 60.16 即 FFmpeg 6.1：更早的版本不认识 Enhanced FLV，H.265 无法播放
  pkg_check_modules(FF REQUIRED IMPORTED_TARGET libavformat>=60.16 libavcodec libswscale libswresample libavutil)
  target_link_libraries(ffmpeg INTERFACE PkgConfig::FF)
endif()

add_library(gbcore STATIC
  src/api/Types.h src/api/Parse.cpp src/api/ApiClient.cpp src/api/EventSocket.cpp
  src/core/Trust.cpp src/core/Log.cpp
  src/player/FrameBox.cpp src/player/HttpFlvSource.cpp src/player/StreamWorker.cpp src/player/Session.cpp
  src/cruise/CruisePlan.cpp src/cruise/Cruiser.cpp src/cruise/GroupStore.cpp)
target_include_directories(gbcore PUBLIC src)
target_link_libraries(gbcore PUBLIC Qt5::Core Qt5::Gui Qt5::Network Qt5::WebSockets ffmpeg)
if(MSVC)
  target_compile_options(gbcore PUBLIC /utf-8 /W3)
else()
  target_compile_options(gbcore PUBLIC -Wall -Wextra)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
  include(cmake/app.cmake)
endif()

if(GBPLAYER_TESTS AND NOT ANDROID)
  enable_testing()
  find_package(Qt5 REQUIRED COMPONENTS Test)
  foreach(t parse stream session api cruise)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/tst_${t}.cpp")
      add_executable(tst_${t} tests/tst_${t}.cpp)
      target_link_libraries(tst_${t} gbcore Qt5::Test)
      target_compile_definitions(tst_${t} PRIVATE TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests" TOOLS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tools")
      add_test(NAME ${t} COMMAND tst_${t})
      set_tests_properties(${t} PROPERTIES TIMEOUT 90)
    endif()
  endforeach()
endif()
