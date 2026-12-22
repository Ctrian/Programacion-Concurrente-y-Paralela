#include <iostream>
#include <fmt/core.h>
#include <mpi.h>

void ejecutar_exa();

int main(int argc, char ** argv) {
    fmt::println("buenas");

    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    fmt::println("Hello from rank {} of {}", rank, size);

    //ejecutar_exa(); // Se ejecuta con MPI ya inicializado

    MPI_Finalize();

    return 0;
}