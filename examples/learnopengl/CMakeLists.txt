cmake_minimum_required(VERSION 3.24)
project(LearnOpenGL LANGUAGES C CXX)

include(FetchContent)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "Build GLFW examples")
set(GLFW_BUILD_TESTS OFF CACHE BOOL "Build GLFW tests")
set(GLFW_BUILD_DOCS OFF CACHE BOOL "Build GLFW documentation")
set(GLFW_INSTALL OFF CACHE BOOL "Install GLFW")
set(GLFW_LIBRARY_TYPE STATIC CACHE STRING "GLFW library type")
FetchContent_Declare(
    glfw
    URL https://codeload.github.com/glfw/glfw/tar.gz/refs/tags/3.4
    URL_HASH SHA256=c038d34200234d071fae9345bc455e4a8f2f544ab60150765d7704e08f3dac01
)
FetchContent_MakeAvailable(glfw)

set(GLM_BUILD_LIBRARY OFF CACHE BOOL "Build GLM as a compiled library")
FetchContent_Declare(
    glm
    URL https://codeload.github.com/g-truc/glm/tar.gz/refs/tags/1.0.1
    URL_HASH SHA256=9f3174561fd26904b23f0db5e560971cbf9b3cbda0b280f04d5c379d03bf234c
)
FetchContent_MakeAvailable(glm)

add_library(glad STATIC third_party/glad/src/glad.c)
target_include_directories(glad PUBLIC third_party/glad/include)
target_link_libraries(glad PRIVATE ${CMAKE_DL_LIBS})

add_executable(hello_window hello_window.cpp)
target_compile_features(hello_window PRIVATE cxx_std_11)
target_compile_definitions(hello_window PRIVATE GLFW_INCLUDE_NONE)
target_link_libraries(hello_window PRIVATE glad glfw)

add_executable(hello_triangle hello_triangle.cpp)
target_compile_features(hello_triangle PRIVATE cxx_std_11)
target_compile_definitions(hello_triangle PRIVATE GLFW_INCLUDE_NONE)
target_link_libraries(hello_triangle PRIVATE glad glfw)

add_executable(lighting_colors lighting_colors.cpp)
target_compile_features(lighting_colors PRIVATE cxx_std_11)
target_compile_definitions(lighting_colors PRIVATE GLFW_INCLUDE_NONE)
target_link_libraries(lighting_colors PRIVATE glad glfw glm::glm)
