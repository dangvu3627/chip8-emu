cmake_minimum_required(VERSION 3.16)
project(chip8 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SDL2 QUIET)
if(NOT TARGET SDL2::SDL2)
  message(STATUS "SDL2 not found, downloading it")
  include(FetchContent)
  set(SDL_TEST OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(
    SDL2
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-2.30.9
    GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(SDL2)
endif()

add_executable(
  chip8
  src/main.cpp
  src/chip8.cpp
  src/platform.cpp
)

target_compile_options(chip8 PRIVATE -Wall -Wextra)

target_link_libraries(chip8 PRIVATE SDL2::SDL2)