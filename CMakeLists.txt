cmake_minimum_required(VERSION 3.31)
project(game_overlay C)

set(CMAKE_C_STANDARD 23)


add_executable(game_overlay main.c)

target_include_directories(game_overlay PUBLIC "include/")
target_link_libraries(game_overlay raylib m)