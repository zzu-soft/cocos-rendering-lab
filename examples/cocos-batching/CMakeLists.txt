cmake_minimum_required(VERSION 3.24)
project(CocosRenderingLab LANGUAGES C CXX)

set(COCOS2DX_ROOT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../engine/cocos2d-x")
list(APPEND CMAKE_MODULE_PATH "${COCOS2DX_ROOT_PATH}/cmake/Modules")
include(CocosBuildSet)

if(MACOSX)
    enable_language(OBJC)
endif()

set(BUILD_LUA_LIBS OFF)
set(BUILD_JS_LIBS OFF)
add_subdirectory("${COCOS2DX_ROOT_PATH}/cocos" "${ENGINE_BINARY_PATH}/cocos/core")
if(MACOSX)
    # Cocos 3.17.2 marks these files as C, which makes modern CMake pass -x c.
    set(cocos_mac_audio "${COCOS2DX_ROOT_PATH}/cocos/audio/mac")
    set_source_files_properties(
        "${cocos_mac_audio}/CDAudioManager.m"
        "${cocos_mac_audio}/CDOpenALSupport.m"
        "${cocos_mac_audio}/CocosDenshion.m"
        "${cocos_mac_audio}/SimpleAudioEngine_objc.m"
        TARGET_DIRECTORY cocos2d
        PROPERTIES LANGUAGE OBJC)
endif()

set(BUILD_ENGINE_DONE ON)
add_subdirectory("${COCOS2DX_ROOT_PATH}/tests/cpp-tests" "${ENGINE_BINARY_PATH}/tests/cpp-tests")

add_executable(cocos-batching
    main.cpp
    LabApplication.cpp
    BatchingLab.cpp
    BlendingLab.cpp
    SpriteLightLab.cpp
    ModelAttachmentLab.cpp
    TransparentLightLab.cpp
    DepthLab.cpp)
target_link_libraries(cocos-batching PRIVATE cocos2d)
target_compile_definitions(cocos-batching PRIVATE
    LAB_MODEL_RESOURCES="${COCOS2DX_ROOT_PATH}/tests/cpp-tests/Resources")
set_target_properties(cocos-batching PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/cocos-batching")
cocos_copy_target_dll(cocos-batching)
