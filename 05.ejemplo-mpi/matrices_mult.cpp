#include <fmt/core.h>
#include <mpi.h>
#include <vector>

// Dimensión de la matriz cuadrada A (20x20) y de los vectores b y x (20 elementos).
// NOTA: Con la división simple (MATRIX_DIM / size), el número de procesos (-np)
// debe dividir exactamente a MATRIX_DIM (por ejemplo: 1, 2, 4, 5, 10 o 20).
#define MATRIX_DIM 20

/*
================================================================================
OBJETIVO: Calcular x = A * b en paralelo con MPI (patrón Maestro - Trabajador)
================================================================================
A es una matriz de 20 x 20 (400 elementos en total) y b es un vector de 20.

  [ a(0,0)   a(0,1)   ...  a(0,19)  ]   [ b0  ]     [ x0  ]
  [ a(1,0)   a(1,1)   ...  a(1,19)  ]   [ b1  ]     [ x1  ]
  [ a(2,0)   a(2,1)   ...  a(2,19)  ] * [ b2  ]  =  [ x2  ]
  [  ...      ...     ...    ...    ]   [ ... ]     [ ... ]
  [ a(19,0)  a(19,1)  ...  a(19,19) ]   [ b19 ]     [ x19 ]

Cada elemento x[i] es el producto punto de la FILA i de A con el vector b:
  x[i] = a(i,0)*b[0] + a(i,1)*b[1] + ... + a(i,19)*b[19]

Como cada fila i se calcula de forma INDEPENDIENTE de las demás filas,
podemos repartir las 20 filas entre los procesos (ranks):
  - Con 4 procesos (-np 4): cada proceso calcula 20 / 4 = 5 filas.
  - Rank 0: filas  0..4  -> calcula x[0..4]
  - Rank 1: filas  5..9  -> calcula x[5..9]
  - Rank 2: filas 10..14 -> calcula x[10..14]
  - Rank 3: filas 15..19 -> calcula x[15..19]
*/

// Inicializa la matriz A (20x20) y el vector b (20) con valores de prueba
// que permiten verificar fácilmente el resultado a simple vista.
void inicializar(std::vector<double> &A, std::vector<double> &b) {
    /*
    A se guarda "aplanada" en un vector 1D de tamaño 20 * 20 = 400 (orden por filas / row-major):
      Fila  0 (índices   0..19):  0  0  0 ...  0
      Fila  1 (índices  20..39):  1  1  1 ...  1
      Fila  2 (índices  40..59):  2  2  2 ...  2
      ...
      Fila 19 (índices 380..399): 19 19 19 ... 19

    Fórmula para pasar de (fila i, columna j) a índice 1D:
      index = i * MATRIX_DIM + j
    */
    for (int i = 0; i < MATRIX_DIM; i++) {
        for (int j = 0; j < MATRIX_DIM; j++) {
            int index = i * MATRIX_DIM + j;
            A[index] = i;
        }
    }

    // Vector b de 20 elementos todos iguales a 1: [1, 1, 1, ..., 1]
    for (int i = 0; i < MATRIX_DIM; i++) {
        b[i] = 1;
    }

    /*
    Resultado esperado x = A * b:
    Como la fila i tiene 20 veces el valor i, y todos los b[j] valen 1:
      x[i] = i*1 + i*1 + ... (20 veces) = i * 20

    Para i = 0..19:
      x = [0, 20, 40, 60, 80, 100, 120, 140, 160, 180,
           200, 220, 240, 260, 280, 300, 320, 340, 360, 380]
    */
}

// Imprime un vector 1D interpretándolo como una matriz de (rows x cols).
void imprimir_matriz(std::vector<double> &A, int rows, int cols) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            int index = i * cols + j;
            fmt::print("{} ", A[index]);
        }
        fmt::println("");
    }
}

// Multiplica una matriz (o submatriz A_local) de tamaño (rows x cols)
// por el vector b (de tamaño cols), guardando el resultado en x (de tamaño rows).
void multiplicar_matriz_vector(std::vector<double> &A, std::vector<double> &b,
                               std::vector<double> &x, int rows, int cols) {
    // Recorre cada fila asignada a este proceso
    for (int i = 0; i < rows; i++) {
        double suma = 0;
        // Recorre las 20 columnas de la fila i y multiplica por su correspondiente b[j]
        for (int j = 0; j < cols; j++) {
            int index = i * cols + j; // Posición del elemento A(i, j) en el vector 1D
            suma = suma + A[index] * b[j];
        }
        // El resultado de la fila i es el elemento x[i]
        x[i] = suma;
    }
}

int main(int argc, char **argv) {
    fmt::println("buenas");

    // 1. Inicializar el entorno MPI
    MPI_Init(&argc, &argv);

    // rank = identificador único de este proceso (0, 1, 2, ..., size-1)
    // size = cantidad total de procesos lanzados con mpirun -np <size>
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // =========================================================================
    // PROCESO MAESTRO (rank == 0):
    //   - Crea A (completa), b y x
    //   - Reparte bloques de filas de A + el vector b a los ranks 1..size-1
    //   - Calcula sus propias filas (las primeras rows_per_process filas)
    //   - Recibe los resultados parciales y arma el vector final x
    // =========================================================================
    if (rank == 0) {
        std::vector<double> A(MATRIX_DIM * MATRIX_DIM); // 20 * 20 = 400 doubles
        std::vector<double> b(MATRIX_DIM);              // 20 doubles
        std::vector<double> x(MATRIX_DIM);              // 20 doubles (resultado final)

        inicializar(A, b);

        // Cantidad de filas que procesará cada rank (ej: 20 / 4 = 5 filas c/u)
        int rows_per_process = MATRIX_DIM / size;

        fmt::println("MATRIX_DIM: {}, num processes: {}, rows per process: {}",
                     MATRIX_DIM, size, rows_per_process);

        // Puntero al inicio de los datos contiguos de A en memoria
        const double *buffer = A.data();

        // -- FASE 1: Enviar datos a cada trabajador (ranks 1, 2, ..., size-1)
        // IMPORTANTE: El orden de los MPI_Send debe coincidir EXACTAMENTE
        // con el orden de los MPI_Recv en el bloque else (data -> A -> b).
        for (int i = 1; i < size; i++) {
            // Paquete con metadatos: [número de columnas, filas asignadas a este rank]
            std::vector<int> data = {MATRIX_DIM, rows_per_process};

            // Envío 1: Dimensiones (el trabajador las necesita primero para reservar A_local y b)
            MPI_Send(data.data(),   // puntero a los datos a enviar
                     2,             // cantidad de elementos (2 enteros)
                     MPI_INT,       // tipo de dato MPI
                     i,             // rank destino
                     0,             // tag (etiqueta del mensaje)
                     MPI_COMM_WORLD // comunicador (todos los procesos)
            );

            // Envío 2: Bloque de filas de A para el rank i.
            // Como cada fila tiene MATRIX_DIM (20) elementos, el rank i empieza en:
            //   i * rows_per_process * MATRIX_DIM
            // Ej. con 4 procesos (5 filas c/u):
            //   i=1 -> índice 100 (filas  5..9,  envía 100 doubles)
            //   i=2 -> índice 200 (filas 10..14, envía 100 doubles)
            //   i=3 -> índice 300 (filas 15..19, envía 100 doubles)
            MPI_Send(&buffer[i * rows_per_process * MATRIX_DIM], // inicio del bloque del rank i
                     rows_per_process * MATRIX_DIM,              // total de elementos (ej: 5*20 = 100)
                     MPI_DOUBLE,                                 // tipo de dato
                     i,                                          // rank destino
                     0,                                          // tag
                     MPI_COMM_WORLD                              // comunicador
            );

            // Envío 3: Vector b completo (20 doubles). Todos los ranks necesitan todo b.
            MPI_Send(b.data(),      // inicio del vector b
                     MATRIX_DIM,    // 20 elementos
                     MPI_DOUBLE,    // tipo de dato
                     i,             // rank destino
                     0,             // tag
                     MPI_COMM_WORLD // comunicador
            );
        }

        // -- FASE 2: El rank 0 calcula su propia parte (filas 0..rows_per_process-1)
        // Guarda directamente en x[0 .. rows_per_process-1] (ej: x[0..4]).
        multiplicar_matriz_vector(A, b, x, rows_per_process, MATRIX_DIM);

        // -- FASE 3: Recibir los resultados parciales de cada trabajador y pegarlos en x
        for (int i = 1; i < size; i++) {
            /*
            Cómo se ensambla el vector final x (20 elementos con 4 procesos):
              R0 (ya calculado): [ x0  x1  x2  x3  x4 | ...                                    ]
              R1 (delta =  5)  : [ ...                | x5  x6  x7  x8  x9 | ...               ]
              R2 (delta = 10)  : [ ...                                     | x10..x14 | ...    ]
              R3 (delta = 15)  : [ ...                                                | x15..19]
            */

            // Desplazamiento (índice inicial) en x donde caen los resultados del rank i
            int delta = i * rows_per_process;

            MPI_Recv(&x[delta],        // dirección exacta dentro de x donde guardar
                     rows_per_process, // cuántos resultados llegan (ej: 5 doubles)
                     MPI_DOUBLE,       // tipo de dato
                     i,                // rank origen del que esperamos el mensaje
                     MPI_ANY_TAG,      // acepta cualquier tag
                     MPI_COMM_WORLD,   // comunicador
                     MPI_STATUS_IGNORE // ignoramos metadata extra porque ya sabemos el tamaño
            );
        }

        // Mostrar el vector resultante completo x = A * b
        fmt::println("x = Ab:");
        imprimir_matriz(x, 1, MATRIX_DIM);
    }
    // =========================================================================
    // PROCESOS TRABAJADORES (rank != 0):
    //   - Reciben dimensiones (data), su porción de A (A_local) y b completo
    //   - Multiplican A_local * b -> x_local
    //   - Envían x_local de vuelta al rank 0
    // =========================================================================
    else {
        // Recepción 1: Dimensiones {matrix_dim, rows_per_process} desde rank 0
        std::vector<int> data(2);
        MPI_Recv(data.data(),      // buffer destino
                 2,                // 2 enteros
                 MPI_INT,          // tipo de dato
                 0,                // origen: rank 0
                 0,                // tag
                 MPI_COMM_WORLD,   // comunicador
                 MPI_STATUS_IGNORE // status ignorado
        );

        int matrix_dim = data[0];       // columnas de A y tamaño de b (20)
        int rows_per_process = data[1]; // filas asignadas a este proceso (ej: 5)

        // Recepción 2: Solo la porción de filas de A que le corresponde a este rank
        // (ej: 5 filas * 20 columnas = 100 doubles, NO los 400 completos)
        std::vector<double> A_local(rows_per_process * matrix_dim);
        MPI_Recv(A_local.data(),                // buffer destino
                 rows_per_process * matrix_dim, // 100 doubles
                 MPI_DOUBLE,                    // tipo de dato
                 0,                             // origen: rank 0
                 0,                             // tag
                 MPI_COMM_WORLD,                // comunicador
                 MPI_STATUS_IGNORE              // status ignorado
        );

        // Recepción 3: Vector b completo (20 doubles)
        std::vector<double> b(matrix_dim);
        MPI_Recv(b.data(),         // buffer destino
                 matrix_dim,       // 20 doubles
                 MPI_DOUBLE,       // tipo de dato
                 0,                // origen: rank 0
                 0,                // tag
                 MPI_COMM_WORLD,   // comunicador
                 MPI_STATUS_IGNORE // status ignorado
        );

        // Impresión de depuración: solo el rank 1 muestra su submatriz recibida
        if (rank == 1) {
            fmt::println("Proceso {} recibió la matriz A_local:", rank);
            imprimir_matriz(A_local, rows_per_process, matrix_dim);
        }

        // Cálculo local: multiplica sus filas (A_local) por b -> obtiene sus resultados (x_local)
        std::vector<double> x_local(rows_per_process);
        multiplicar_matriz_vector(A_local, b, x_local, rows_per_process, matrix_dim);

        // Envío del resultado parcial x_local al proceso maestro (rank 0)
        MPI_Send(x_local.data(),   // inicio de x_local
                 rows_per_process, // 5 doubles
                 MPI_DOUBLE,       // tipo de dato
                 0,                // destino: rank 0
                 0,                // tag
                 MPI_COMM_WORLD    // comunicador
        );
    }

    // 2. Finalizar el entorno MPI (libera recursos de comunicación)
    MPI_Finalize();

    return 0;
}
