cmake_minimum_required(VERSION 3.10)
project(FarmerGame C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(farmer
    main.c
    player.c
    map.c
    adventure.c
    utils.c
    entity.c
)