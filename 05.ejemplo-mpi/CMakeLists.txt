cmake_minimum_required(VERSION 3.16)

project(EmploMPI)

find_package(MPI)

message(STATUS "MPI encontrado: ${MPI_INCLUDE_PATH}")
message(STATUS "MPI encontrado: ${MPI_CXX_LIBRARIES}")

# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fopenmp")

include_directories(SYSTEM ${MPI_INCLUDE_PATH})
# target_include_directories(ejemplo-mpi PRIVATE ${MPI_INCLUDE_PATH})

find_package(fmt CONFIG REQUIRED)
add_executable(ejemplo-mpi
main.cpp
exa.cpp
)

target_link_libraries(ejemplo-mpi PRIVATE 
    fmt::fmt
    ${MPI_CXX_LIBRARIES}
)

#------------------------------------

add_executable(matrices-mult
matrices_mult.cpp)

target_link_libraries(matrices-mult PRIVATE 
    fmt::fmt
    ${MPI_CXX_LIBRARIES}
)