#include <mpi.h>

#include <iostream>
#include <sstream>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rango = 0;
    int procesos = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rango);
    MPI_Comm_size(MPI_COMM_WORLD, &procesos);

    const int cantidad = 10;
    int suma_local = 0;
    std::ostringstream salida;
    salida << "Proceso " << rango << " | valores:";

    // Cada rango comienza en un indice distinto y avanza con el mismo salto.
    for (int i = rango; i < cantidad; i += procesos) {
        suma_local += i;
        salida << ' ' << i;
    }
    salida << " | suma parcial = " << suma_local << '\n';
    std::cout << salida.str() << std::flush;

    const int raiz = 0;
    int suma_total = 0;
    MPI_Reduce(&suma_local, &suma_total, 1, MPI_INT, MPI_SUM, raiz, MPI_COMM_WORLD);

    if (rango == raiz) {
        std::cout << "Suma total = " << suma_total << '\n';
    }

    MPI_Finalize();
    return 0;
}
