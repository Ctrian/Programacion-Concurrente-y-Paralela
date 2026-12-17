cmake_minimum_required(VERSION 3.16)

project(EjemploMPI LANGUAGES CXX)

find_package(MPI REQUIRED COMPONENTS CXX)

add_executable(ejemplo-mpi main.cpp)
target_link_libraries(ejemplo-mpi PRIVATE MPI::MPI_CXX)
