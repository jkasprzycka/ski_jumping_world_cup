cmake_minimum_required(VERSION 3.25)
project(ski_jumping_simulation VERSION 1.0.0 LANGUAGES CXX)

add_executable(ski_jumping_sim
    main.cpp
    data_loader.cpp
    simulation.cpp
)

target_compile_options(ski_jumping_sim PRIVATE -Wall -Wextra -Wfloat-conversion)

set_property(TARGET ski_jumping_sim PROPERTY CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)