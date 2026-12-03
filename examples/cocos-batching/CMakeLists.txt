cmake_minimum_required(VERSION 3.24)
project(CocosRenderingLab LANGUAGES C CXX)

set(COCOS2DX_ROOT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../engine/cocos2d-x")
list(APPEND CMAKE_MODULE_PATH "${COCOS2DX_ROOT_PATH}/cmake/Modules")
include(CocosBuildSet)

set(BUILD_LUA_LIBS OFF)
set(BUILD_JS_LIBS OFF)
add_subdirectory("${COCOS2DX_ROOT_PATH}/cocos" "${ENGINE_BINARY_PATH}/cocos/core")
set(BUILD_ENGINE_DONE ON)
add_subdirectory("${COCOS2DX_ROOT_PATH}/tests/cpp-tests" "${ENGINE_BINARY_PATH}/tests/cpp-tests")

add_executable(cocos-batching main.cpp)
target_link_libraries(cocos-batching PRIVATE cocos2d)
set_target_properties(cocos-batching PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/cocos-batching")
cocos_copy_target_dll(cocos-batching)
