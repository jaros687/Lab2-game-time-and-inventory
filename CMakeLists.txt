cmake_minimum_required(VERSION 3.10)
project(FarmerGame C)

set(CMAKE_C_STANDARD 11)

add_executable(farmer
    main.c
    player.c
    map.c
    adventure.c
    utils.c
)