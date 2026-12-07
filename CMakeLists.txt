cmake_minimum_required(VERSION 3.10)
project(jackal)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_executable(jackal
    src/main.cpp
    src/input.cpp
    src/tile.cpp
    src/player.cpp
    src/bot_strategy.cpp
    src/game_map.cpp
    src/game.cpp
)