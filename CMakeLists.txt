cmake_minimum_required(VERSION 3.28...3.30)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/common/bootstrap.cmake" NO_POLICY_SCOPE)

option(ZOOMSYNC_FREE_BUILD "Build the free variant (no face tracking, no OpenCV dependency)" OFF)
if(ZOOMSYNC_FREE_BUILD)
  string(APPEND _name "-free")
endif()

project(${_name} VERSION ${_version})

option(ENABLE_FRONTEND_API "Use obs-frontend-api for UI functionality" OFF)
option(ENABLE_QT "Use Qt functionality" OFF)

include(compilerconfig)
include(defaults)
include(helpers)

add_library(${CMAKE_PROJECT_NAME} MODULE)

if(ZOOMSYNC_FREE_BUILD)
  target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE ZOOMSYNC_FREE_BUILD)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The vcpkg toolchain sets CMAKE_PREFIX_PATH as a normal variable at the
# top-level scope, which shadows the CACHE value that _check_dependencies()
# (called via include(defaults) above) appended ".deps" to from inside a
# function() scope. Re-append it explicitly here so find_package(libobs)
# below can see it.
list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/.deps")

find_package(libobs REQUIRED)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::libobs)

if(NOT ZOOMSYNC_FREE_BUILD)
  find_package(OpenCV CONFIG REQUIRED COMPONENTS core imgproc dnn objdetect)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE opencv_core opencv_imgproc opencv_dnn opencv_objdetect)
endif()

if(ENABLE_FRONTEND_API)
  find_package(obs-frontend-api REQUIRED)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE OBS::obs-frontend-api)
endif()

if(ENABLE_QT)
  find_package(Qt6 COMPONENTS Widgets Core)
  target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Qt6::Core Qt6::Widgets)
  target_compile_options(
    ${CMAKE_PROJECT_NAME}
    PRIVATE $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-quoted-include-in-framework-header -Wno-comma>
  )
  set_target_properties(
    ${CMAKE_PROJECT_NAME}
    PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON
  )
endif()

target_sources(
  ${CMAKE_PROJECT_NAME}
  PRIVATE
    src/plugin-main.cpp
    src/zoom-filter.cpp
    src/zoom-filter.h
)

if(NOT ZOOMSYNC_FREE_BUILD)
  target_sources(${CMAKE_PROJECT_NAME} PRIVATE src/face-tracker.cpp src/face-tracker.h)
endif()

set_target_properties_plugin(${CMAKE_PROJECT_NAME} PROPERTIES OUTPUT_NAME ${_name})
