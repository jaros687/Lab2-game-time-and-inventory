cmake_minimum_required(VERSION 3.10)
project(farmer C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(farmer
    src/main.c
    src/utils.c
    src/player.c
    src/map.c
    src/adventure.c
)

target_include_directories(farmer PRIVATE src)
