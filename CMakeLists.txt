cmake_minimum_required(VERSION 3.10)
project(OpenGLProject VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(PROJECT_ROOT_DIR ${CMAKE_SOURCE_DIR})

set(GLFW_DIR "${PROJECT_ROOT_DIR}/libs/glfw")
set(GLEW_DIR "${PROJECT_ROOT_DIR}/libs/glew")

# OpenGL App
add_executable(OpenGLApp src/main.cpp src/Mesh.cpp src/Camera.cpp)

target_include_directories(OpenGLApp PRIVATE
    ${GLFW_DIR}/include
    ${GLEW_DIR}/include
    ${PROJECT_ROOT_DIR}/include
    ${PROJECT_ROOT_DIR}/libs/glm
)

target_link_directories(OpenGLApp PRIVATE
    ${GLFW_DIR}/lib-mingw-w64
    ${GLEW_DIR}/lib/Release/x64  # Change this to MinGW path after downloading
)

target_compile_definitions(OpenGLApp PRIVATE GLEW_STATIC)

target_link_libraries(OpenGLApp PRIVATE
    glfw3
    glew32s
    opengl32
)