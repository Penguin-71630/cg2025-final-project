cmake_minimum_required(VERSION 3.16)

project(final-project LANGUAGES CXX C)

#####################################
# Project settings
#####################################
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)  # Generate compile_commands.json for LSP support
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # Binary output directory
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)


#####################################
# Dependencies
#####################################

### OpenGL (use system's OpenGL library)
find_package(OpenGL REQUIRED)

# GLFW (windowing)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_SOURCE_DIR}/extern/glfw)  # Tell CMake to read CMakeLists.txt in extern/glfw

# GLM (math library)
set(GLM_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_SOURCE_DIR}/extern/glm)  # Tell CMake to read CMakeLists.txt in extern/glm

# ImGui (UI)
file(GLOB IMGUI_SOURCES
  ${CMAKE_SOURCE_DIR}/extern/imgui/*.cpp
)

# GLAD
set(GLAD_DIR ${CMAKE_SOURCE_DIR}/extern/glad)
set(GLAD_SOURCE ${GLAD_DIR}/src/glad.c)

# Shape data
file(GLOB_RECURSE SHAPE_DATA_SOURCES
  ${CMAKE_SOURCE_DIR}/include/shape_data/*.cpp
)

######################################
# Executables
######################################

add_executable(final-project
  src/main.cpp
  src/sdf.cpp
  ${IMGUI_SOURCES}
  ${SHAPE_DATA_SOURCES}
  ${GLAD_SOURCE}
)


######################################
# Executables
######################################

target_include_directories(final-project PRIVATE
  ${CMAKE_SOURCE_DIR}/include
  ${CMAKE_SOURCE_DIR}/extern/glfw/include
  ${CMAKE_SOURCE_DIR}/extern/glm
  ${CMAKE_SOURCE_DIR}/extern/glad/include
  ${CMAKE_SOURCE_DIR}/extern/imgui
  ${CMAKE_SOURCE_DIR}/extern/glad/include
)


######################################
# Linking
######################################

target_link_libraries(final-project PRIVATE
  OpenGL::GL
  glfw
  glm::glm
)

if (WIN32)
  target_compile_definitions(final-project PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

