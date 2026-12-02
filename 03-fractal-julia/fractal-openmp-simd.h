#ifndef FRACTAL_OPENMP_SIMD_H
#define FRACTAL_OPENMP_SIMD_H

#include <cstdint>

void julia_serial_simd_paralela(
    double x_min, double y_min, double x_max, double y_max,
    uint32_t width, uint32_t height,
    uint32_t*pixel_buffer
);

void julia_serial_simd_regiones_paralelas(
    double x_min, double y_min, double x_max, double y_max,
    uint32_t width, uint32_t height,
    uint32_t*pixel_buffer
);

#endif