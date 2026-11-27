#include "fractal-openmp.h"

#include <complex>
#include "palette.h"
#include <omp.h>

extern std::complex<double> c;
extern int max_iteraciones;

uint32_t acotado_openmp(double x, double y)
{
    /*
     * Cada píxel aporta su propio z0; se repite z(n+1) = z(n)^2 + c.
     * El límite permite observar una órbita finita, no demostrar pertenencia.
     */

    int iter = 1;

    double zr = x;
    double zi = y;

    while (iter < max_iteraciones && (zr * zr + zi * zi) < 4.0)
    {
        double new_zr = zr * zr - zi * zi + c.real();
        double new_zi = 2 * zr * zi + c.imag();

        zr = new_zr;
        zi = new_zi;
        iter++;
    }

    if (iter < max_iteraciones)
    {
        int index = iter % PALETTE_SIZE;
        return color_ramp[index];
    }

    return 0x000000FF;
}

void julia_openmp_regiones(
    double x_min, double y_min, double x_max, double y_max,
    uint32_t width, uint32_t height,
    uint32_t *pixel_buffer)
{
    double dx = (x_max - x_min) / width;
    double dy = (y_max - y_min) / height;

#pragma omp parallel
    {
        int thread_count = omp_get_num_threads();
        int thread_id = omp_get_thread_num();

        // check que hace ceil
        // 2.1 -> 3 ??
        int delta = std::ceil(width * 1.0 / thread_count);

        int start = thread_id * delta;
        int end = (thread_id + 1) * delta; // start + delta

        /*
        w = 10
        #threads = 4

        delta = 3

        to: s=0, e=3    s=0, e=2
        t1: s=3, e=6    s=2, e=4
        t2: s=6, e=9    s=4, e=6
        t3: s=9, e=12 -> 10          s=6, e=8 -> 10  tiene mas carga de trabajo a proposito
         */

        if (thread_id == thread_count - 1)
        {
            // estamos en el último hilo/thread
            end = width;
        }

        for (int i = start; i < end; i++)
        {
            for (int j = 0; j < height; j++)
            {
                double x = x_min + i * dx;
                double y = y_max - j * dy;

                uint32_t color = acotado_openmp(x, y);

                pixel_buffer[j * width + i] = color;
            }
        }
    }
}

void julia_openmp_for(
    double x_min, double y_min, double x_max, double y_max,
    uint32_t width, uint32_t height,
    uint32_t *pixel_buffer)
{
    double dx = (x_max - x_min) / width;
    double dy = (y_max - y_min) / height;

#pragma omp parallel for
    for (int i = 0; i < width; i++)
    {
        for (int j = 0; j < height; j++)
        {
            double x = x_min + i * dx;
            // Las filas crecen hacia abajo; el eje imaginario, hacia arriba.
            double y = y_max - j * dy;
            // Los dos double seleccionan la sobrecarga de acotado para Serial II.
            uint32_t color = acotado_openmp(x, y);

            // Buffer por filas: saltar j filas completas y avanzar i columnas.
            pixel_buffer[j * width + i] = color;
        }
    }
}
