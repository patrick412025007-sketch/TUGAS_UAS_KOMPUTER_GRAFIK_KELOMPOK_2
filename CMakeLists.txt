cmake_minimum_required(VERSION 3.15)
project(MiniSolarSystem CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

add_executable(solar
  src/main.cpp
  third_party/glad/src/glad.c)

target_include_directories(solar PRIVATE
  src
  third_party              # stb_image.h
  third_party/glad/include)# glad/glad.h, KHR/khrplatform.h

target_link_libraries(solar PRIVATE glfw glm::glm)
if(UNIX AND NOT APPLE)
  target_link_libraries(solar PRIVATE dl)
endif()

# Shaders + assets are loaded from the project folder, wherever the .exe is built.
target_compile_definitions(solar PRIVATE ASSET_DIR="${CMAKE_SOURCE_DIR}/")