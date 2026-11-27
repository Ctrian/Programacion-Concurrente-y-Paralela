cmake_minimum_required(VERSION 3.16)

project(EjemploOpenMP)

find_package(fmt CONFIG REQUIRED)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fopenmp")

# Compila y enlaza las tres implementaciones, la interfaz SFML y la paleta.
add_executable(ejemplo-openmp
main.cpp
)

target_link_libraries(ejemplo-openmp PRIVATE 
    fmt::fmt
)