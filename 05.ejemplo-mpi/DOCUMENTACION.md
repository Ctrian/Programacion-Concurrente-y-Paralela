# Documentación — Proyecto `05.ejemplo-mpi`

Guía de estudio y referencia técnica del proyecto de Programación Distribuida y Paralela con **C++** y **MPI (Message Passing Interface)**.

---

## 1. Estado actual del proyecto

El proyecto compila **dos ejecutables independientes** configurados en `CMakeLists.txt`:

| Archivo | Rol en el proyecto | Estado |
| :--- | :--- | :--- |
| `CMakeLists.txt` | Configuración de compilación con CMake (define `ejemplo-mpi` y `matrices-mult`). | Listo |
| `main.cpp` | Programa introductorio "Hello World" con MPI (`rank` y `size`). Llama opcionalmente a `ejecutar_exa()`. | Listo |
| `exa.cpp` | Ejemplo complementario de suma distribuida usando `MPI_Reduce`. | Listo |
| `matrices_mult.cpp` | Multiplicación matriz-vector $x = A \cdot b$ en paralelo usando `MPI_Send` y `MPI_Recv` (patrón Maestro–Trabajador). | Corregido y documentado |
| `install.md` | Notas de instalación de OpenMPI en Linux. | Referencia |
| `visualizador_mpi.html` | Visualizador web interactivo paso a paso de `matrices_mult.cpp`. | Listo |

### Limitación actual conocida en `matrices_mult.cpp`
El reparto de filas usa división entera simple:
```cpp
int rows_per_process = MATRIX_DIM / size;
```
Por lo tanto, el número de procesos (`-np`) **debe dividir exactamente** a `MATRIX_DIM` (`20`), es decir: **`1`, `2`, `4`, `5`, `10` o `20`**. Si se ejecuta con `-np 3` o `-np 6`, quedarían filas sin calcular (para casos no divisibles se usaría reparto con residuo + `MPI_Scatterv` / `MPI_Gatherv`).

---

## 2. Tecnologías y herramientas utilizadas

- **Lenguaje:** C++ (`std::vector`).
- **Paralelismo distribuido:** **MPI** (OpenMPI, cabecera `<mpi.h>`). Cada proceso tiene su **propia memoria privada** y solo comparte datos enviando y recibiendo mensajes.
- **Formato de salida:** librería **`fmt`** (`<fmt/core.h>`, gestionada con `vcpkg`) para `fmt::print` / `fmt::println`.
- **Sistema de compilación:** **CMake** ($\ge 3.16$) con generador **Ninja Multi-Config** (carpetas `build/Debug`, `build/Release`, `build/RelWithDebInfo`).

---

## 3. Comandos para compilar y ejecutar

### Opción A — Desde la raíz del proyecto (`05.ejemplo-mpi/`)

```bash
# Compilar ambos ejecutables en modo Debug
cmake --build build --config Debug

# Compilar solo matrices-mult
cmake --build build --config Debug --target matrices-mult

# Ejecutar el ejemplo básico (4 procesos)
mpirun -np 4 ./build/Debug/ejemplo-mpi

# Ejecutar la multiplicación matriz-vector (4 procesos -> 5 filas c/u)
mpirun -np 4 ./build/Debug/matrices-mult
```

### Opción B — Si ya estás dentro de `build/Debug/`

```bash
# Compilar (apuntando al directorio padre build/)
cmake --build .. --config Debug --target matrices-mult

# Ejecutar
mpirun -np 4 ./matrices-mult
```

> **Tip:** Si OpenMPI indica que no hay suficientes núcleos físicos (slots), añade `--oversubscribe`:
> ```bash
> mpirun --oversubscribe -np 4 ./matrices-mult
> ```

### Salida esperada de `matrices-mult` con `-np 4`
```text
buenas
buenas
buenas
buenas
MATRIX_DIM: 20, num processes: 4, rows per process: 5
Proceso 1 recibió la matriz A_local:
5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 5 
6 6 6 6 6 6 6 6 6 6 6 6 6 6 6 6 6 6 6 6 
7 7 7 7 7 7 7 7 7 7 7 7 7 7 7 7 7 7 7 7 
8 8 8 8 8 8 8 8 8 8 8 8 8 8 8 8 8 8 8 8 
9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 
x = Ab:
0 20 40 60 80 100 120 140 160 180 200 220 240 260 280 300 320 340 360 380
```

---

## 4. Teoría: ¿Cómo se conecta la matemática con el código?

### 4.1. La multiplicación matriz-vector $x = A \cdot b$

Tienes una matriz $A$ de $20 \times 20$ y un vector columna $b$ de $20$ elementos. El resultado es un vector $x$ de $20$ elementos:

$$
\begin{bmatrix}
a_{0,0} & a_{0,1} & \cdots & a_{0,19} \\
a_{1,0} & a_{1,1} & \cdots & a_{1,19} \\
\vdots  & \vdots  & \ddots & \vdots   \\
a_{19,0} & a_{19,1} & \cdots & a_{19,19}
\end{bmatrix}
\cdot
\begin{bmatrix}
b_0 \\
b_1 \\
\vdots \\
b_{19}
\end{bmatrix}
=
\begin{bmatrix}
x_0 \\
x_1 \\
\vdots \\
x_{19}
\end{bmatrix}
$$

**Regla clave:** cada elemento $x_i$ depende **únicamente de la fila $i$ de $A$** y de todo el vector $b$:

$$x_i = \sum_{j=0}^{19} a_{i,j} \cdot b_j = a_{i,0}b_0 + a_{i,1}b_1 + \dots + a_{i,19}b_{19}$$

Con los valores de prueba del programa ($a_{i,j} = i$ y $b_j = 1$):
- Fila $0$: $x_0 = 0\cdot 1 + \dots + 0\cdot 1 = 0 \times 20 = 0$
- Fila $5$: $x_5 = 5\cdot 1 + \dots + 5\cdot 1 = 5 \times 20 = 100$
- Fila $19$: $x_{19} = 19\cdot 1 + \dots + 19\cdot 1 = 19 \times 20 = 380$

---

### 4.2. ¿Por qué `A` es un `std::vector` 1D de 400 elementos y no `A[20][20]`?

MPI envía **bloques contiguos de memoria** (como un arreglo plano). Por eso la matriz 2D ($20 \times 20$) se guarda "aplanada" fila tras fila (**row-major**) en un solo vector de `20 * 20 = 400` elementos:

```text
Matriz 2D (20 filas x 20 columnas):        Vector 1D en memoria (400 doubles):
Fila  0: [ 0,  0, ...,  0]  ─────────────► índices   0 ..  19   (20 elementos)
Fila  1: [ 1,  1, ...,  1]  ─────────────► índices  20 ..  39   (20 elementos)
...                                        ...
Fila  5: [ 5,  5, ...,  5]  ─────────────► índices 100 .. 119   (20 elementos)
...                                        ...
Fila 19: [19, 19, ..., 19]  ─────────────► índices 380 .. 399   (20 elementos)
```

Para convertir una coordenada `(fila i, columna j)` a su posición en el vector 1D se usa:

```cpp
int index = i * cols + j;
```

**Así se traduce la fórmula matemática directamente al código C++:**

```cpp
// Matemática: x[i] = Σ (A[i][j] * b[j]) para j = 0 .. cols-1
for (int i = 0; i < rows; i++) {        // Recorre cada fila asignada
    double suma = 0;
    for (int j = 0; j < cols; j++) {    // Recorre las 20 columnas de esa fila
        int index = i * cols + j;       // Traduce (i, j) al índice 1D
        suma = suma + A[index] * b[j];  // Producto punto fila i · vector b
    }
    x[i] = suma;                        // Guarda el resultado de la fila i
}
```

---

### 4.3. ¿Cómo se reparte el trabajo en MPI? (Ejemplo con 4 procesos)

Como calcular una fila **no depende de las otras filas**, cortamos `A` horizontalmente en 4 tiras de `20 / 4 = 5` filas cada una:

```text
Memoria de A en Rank 0 (400 doubles = 20 filas x 20 cols):

┌───────────────────────────────────────────────┐
│ Filas  0..4  (índices   0..99)  -> 100 doubles│──► Se queda en Rank 0  ──► calcula x[0..4]
├───────────────────────────────────────────────┤
│ Filas  5..9  (índices 100..199) -> 100 doubles│──► MPI_Send a Rank 1   ──► calcula x_local[0..4] (es x[5..9])
├───────────────────────────────────────────────┤
│ Filas 10..14 (índices 200..299) -> 100 doubles│──► MPI_Send a Rank 2   ──► calcula x_local[0..4] (es x[10..14])
├───────────────────────────────────────────────┤
│ Filas 15..19 (índices 300..399) -> 100 doubles│──► MPI_Send a Rank 3   ──► calcula x_local[0..4] (es x[15..19])
└───────────────────────────────────────────────┘
```

#### ¿De dónde salen los índices de desplazamiento (offsets)?
1. **Al enviar bloques de `A` (`MPI_Send`):**
   ```cpp
   &buffer[i * rows_per_process * MATRIX_DIM]
   ```
   - `rows_per_process * MATRIX_DIM` = `5 * 20` = **`100` doubles** por proceso.
   - `i = 1` → empieza en `buffer[100]` (envía `100..199`).
   - `i = 2` → empieza en `buffer[200]` (envía `200..299`).
   - `i = 3` → empieza en `buffer[300]` (envía `300..399`).

2. **Al recibir resultados en `x` (`MPI_Recv`):**
   ```cpp
   int delta = i * rows_per_process;
   MPI_Recv(&x[delta], rows_per_process, MPI_DOUBLE, ...);
   ```
   - Cada trabajador devuelve solo **5 doubles** (`x_local`).
   - `i = 1` → `delta = 5` → se guarda en `x[5..9]`.
   - `i = 2` → `delta = 10` → se guarda en `x[10..14]`.
   - `i = 3` → `delta = 15` → se guarda en `x[15..19]`.

---

## 5. Diagramas de flujo y comunicación MPI

### Arquitectura Maestro–Trabajador

```mermaid
flowchart TD
    R0["Rank 0 (Maestro)<br/>Tiene A (400), b (20), x (20)"]
    R1["Rank 1 (Trabajador)<br/>A_local (100), b (20), x_local (5)"]
    R2["Rank 2 (Trabajador)<br/>A_local (100), b (20), x_local (5)"]
    R3["Rank 3 (Trabajador)<br/>A_local (100), b (20), x_local (5)"]

    R0 -->|"data={20,5}, A[100..199], b"| R1
    R0 -->|"data={20,5}, A[200..299], b"| R2
    R0 -->|"data={20,5}, A[300..399], b"| R3

    R1 -->|"x_local (5) -> x[5..9]"| R0
    R2 -->|"x_local (5) -> x[10..14]"| R0
    R3 -->|"x_local (5) -> x[15..19]"| R0
```

### Orden exacto de mensajes (`MPI_Send` / `MPI_Recv`)

> **Regla crítica de MPI:** Si dos mensajes entre los mismos procesos usan el mismo `tag` (`0`), se reciben en el **mismo orden exacto** en el que se enviaron. Por eso `data` se envía primero: el trabajador necesita saber `matrix_dim` y `rows_per_process` antes de reservar memoria para `A_local` y `b`.

```mermaid
sequenceDiagram
    participant R0 as Rank 0 (Maestro)
    participant Ri as Rank i (1, 2, 3)

    Note over R0: Inicializa A(20x20) y b(20)
    R0->>Ri: 1. MPI_Send(data = {20, 5}, 2 ints)
    Note over Ri: Reserva A_local(100) y b(20)
    R0->>Ri: 2. MPI_Send(A[i*100 ..], 100 doubles)
    R0->>Ri: 3. MPI_Send(b[0..19], 20 doubles)

    par Cálculo en paralelo
        Note over R0: Multiplica filas 0..4 -> x[0..4]
    and
        Note over Ri: Multiplica A_local * b -> x_local[0..4]
    end

    Ri->>R0: 4. MPI_Send(x_local, 5 doubles)
    Note over R0: MPI_Recv en &x[i * 5]<br/>Imprime x completo (0..380)
```

---

## 6. Visualizador interactivo

Abre el archivo [`visualizador_mpi.html`](./visualizador_mpi.html) en cualquier navegador web (doble clic o `xdg-open visualizador_mpi.html`) para explorar **paso a paso**:
- Cómo se aplana la matriz 2D en memoria 1D (`index = i * cols + j`).
- Cómo se divide `A` entre los distintos procesos (`-np 2`, `4`, `5`).
- Qué datos exactos viajan en cada `MPI_Send` / `MPI_Recv`.
- Cómo se calcula el producto punto de cada fila (`x[i] = fila · b`) y cómo `delta` ensambla el vector final `x`.
