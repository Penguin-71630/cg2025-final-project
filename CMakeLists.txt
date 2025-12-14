cmake_minimum_required(VERSION 3.16)
project(sdf_morph_gl LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG 3.3.9
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

find_package(OpenGL REQUIRED)

add_executable(final-project
  src/main.cpp
  src/sdf.cpp
)

set_target_properties(final-project PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)

target_include_directories(final-project PRIVATE 
  src
  include
)

target_link_libraries(final-project PRIVATE glfw OpenGL::GL)

if (WIN32)
  target_link_libraries(final-project PRIVATE opengl32)
endif()

if (APPLE)
  target_link_libraries(final-project PRIVATE 
    "-framework Cocoa"
    "-framework IOKit"
    "-framework CoreVideo"
  )
endif()
