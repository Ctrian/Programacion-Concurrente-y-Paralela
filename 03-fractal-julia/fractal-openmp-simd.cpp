#include "fractal-openmp.h"

#include <complex>
#include "palette.h"
#include <omp.h>
#include <immintrin.h>

extern std::complex<double> c;
extern int max_iteraciones;

// 6 
void julia_serial_simd_paralela(
    double x_min, double y_min, double x_max, double y_max,
    uint32_t width, uint32_t height,
    uint32_t *pixel_buffer)
{
    double dx = (x_max - x_min) / width;
    double dy = (y_max - y_min) / height;

    __m256 xmin = _mm256_set1_ps(x_min);
    __m256 ymax = _mm256_set1_ps(y_max);

    __m256 xscale = _mm256_set1_ps(dx);
    __m256 yscale = _mm256_set1_ps(dy);

    __m256 c_real = _mm256_set1_ps(c.real());
    __m256 c_imag = _mm256_set1_ps(c.imag());

    __m256 max_norma = _mm256_set1_ps(4.0f);
    __m256 one = _mm256_set1_ps(1.0f);

    // Cada hilo recibe columnas diferentes.
    #pragma omp parallel
    {
        for (int i = 0; i < width; i++)
    {
        for (int j = 0; j < height; j += 8)
        {
            __m256 mx = _mm256_set1_ps((float)i);

            __m256 my = _mm256_setr_ps(
                (float)(j + 0), (float)(j + 1),
                (float)(j + 2), (float)(j + 3),
                (float)(j + 4), (float)(j + 5),
                (float)(j + 6), (float)(j + 7)
            );

            __m256 zr = _mm256_add_ps(
                xmin,
                _mm256_mul_ps(mx, xscale)
            );

            __m256 zi = _mm256_sub_ps(
                ymax,
                _mm256_mul_ps(my, yscale)
            );

            __m256 mk = _mm256_set1_ps(1.0f);

            int iter = 1;

            while (iter < max_iteraciones)
            {
                __m256 zr2 = _mm256_mul_ps(zr, zr);
                __m256 zi2 = _mm256_mul_ps(zi, zi);
                __m256 zrzi = _mm256_mul_ps(zr, zi);

                zr = _mm256_add_ps(
                    _mm256_sub_ps(zr2, zi2),
                    c_real
                );

                zi = _mm256_add_ps(
                    _mm256_add_ps(zrzi, zrzi),
                    c_imag
                );

                zr2 = _mm256_mul_ps(zr, zr);
                zi2 = _mm256_mul_ps(zi, zi);

                __m256 norma2 = _mm256_add_ps(zr2, zi2);

                __m256 mask = _mm256_cmp_ps(
                    norma2,
                    max_norma,
                    _CMP_LE_OQ
                );

                mk = _mm256_add_ps(
                    mk,
                    _mm256_and_ps(mask, one)
                );

                if (_mm256_testz_ps(mask, _mm256_set1_ps(-1)))
                    break;

                iter++;
            }

            float resultados[8];

            _mm256_storeu_ps(resultados, mk);

            for (int k = 0; k < 8; k++)
            {
                int fila = j + k;

                if (fila >= height)
                    continue;

                int index = fila * width + i;

                if (resultados[k] < max_iteraciones)
                {
                    int color_index =
                        (int)resultados[k] % PALETTE_SIZE;

                    pixel_buffer[index] = color_ramp[color_index];
                }
                else
                {
                    pixel_buffer[index] = 0xFF000000;
                }
            }
        }
    }
    }
    
}


// 7

void julia_serial_simd_regiones_paralelas(
    double x_min, double y_min, double x_max, double y_max,
    uint32_t width, uint32_t height,
    uint32_t *pixel_buffer)
{
    double dx = (x_max - x_min) / width;
    double dy = (y_max - y_min) / height;

    __m256 xmin = _mm256_set1_ps(x_min);
    __m256 ymax = _mm256_set1_ps(y_max);

    __m256 xscale = _mm256_set1_ps(dx);
    __m256 yscale = _mm256_set1_ps(dy);

    __m256 c_real = _mm256_set1_ps(c.real());
    __m256 c_imag = _mm256_set1_ps(c.imag());

    __m256 max_norma = _mm256_set1_ps(4.0f);
    __m256 one = _mm256_set1_ps(1.0f);

    // Cada hilo recibe columnas diferentes.
    #pragma omp parallel for
    for (int i = 0; i < width; i++)
    {
        for (int j = 0; j < height; j += 8)
        {
            __m256 mx = _mm256_set1_ps((float)i);

            __m256 my = _mm256_setr_ps(
                (float)(j + 0), (float)(j + 1),
                (float)(j + 2), (float)(j + 3),
                (float)(j + 4), (float)(j + 5),
                (float)(j + 6), (float)(j + 7)
            );

            __m256 zr = _mm256_add_ps(
                xmin,
                _mm256_mul_ps(mx, xscale)
            );

            __m256 zi = _mm256_sub_ps(
                ymax,
                _mm256_mul_ps(my, yscale)
            );

            __m256 mk = _mm256_set1_ps(1.0f);

            int iter = 1;

            while (iter < max_iteraciones)
            {
                __m256 zr2 = _mm256_mul_ps(zr, zr);
                __m256 zi2 = _mm256_mul_ps(zi, zi);
                __m256 zrzi = _mm256_mul_ps(zr, zi);

                zr = _mm256_add_ps(
                    _mm256_sub_ps(zr2, zi2),
                    c_real
                );

                zi = _mm256_add_ps(
                    _mm256_add_ps(zrzi, zrzi),
                    c_imag
                );

                zr2 = _mm256_mul_ps(zr, zr);
                zi2 = _mm256_mul_ps(zi, zi);

                __m256 norma2 = _mm256_add_ps(zr2, zi2);

                __m256 mask = _mm256_cmp_ps(
                    norma2,
                    max_norma,
                    _CMP_LE_OQ
                );

                mk = _mm256_add_ps(
                    mk,
                    _mm256_and_ps(mask, one)
                );

                if (_mm256_testz_ps(mask, _mm256_set1_ps(-1)))
                    break;

                iter++;
            }

            float resultados[8];

            _mm256_storeu_ps(resultados, mk);

            for (int k = 0; k < 8; k++)
            {
                int fila = j + k;

                if (fila >= height)
                    continue;

                int index = fila * width + i;

                if (resultados[k] < max_iteraciones)
                {
                    int color_index =
                        (int)resultados[k] % PALETTE_SIZE;

                    pixel_buffer[index] = color_ramp[color_index];
                }
                else
                {
                    pixel_buffer[index] = 0xFF000000;
                }
            }
        }
    }
}
