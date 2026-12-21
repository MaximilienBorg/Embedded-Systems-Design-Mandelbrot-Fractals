// mandelbrot.cpp : version 1, traduction ligne a ligne du code Python.
// Aucun pragma HLS ici : cette version sert uniquement a verifier
// (C-simulation) que le C++ se comporte exactement comme le Python.
#include "mandelbrot.h"

int compute(int *result, int width, int height, int max_iter,
            double re_start, double re_end, double im_start, double im_end)
{
    // Equivalent du "raise ValueError" Python
    if (width < 2 || height < 2 || max_iter < 1)
        return 1;

    // Meme calcul des pas qu'en Python (double precision = float Python)
    double re_step = (re_end - re_start) / (width - 1);
    double im_step = (im_end - im_start) / (height - 1);

    // Chaque pixel correspond a un point independant c = c_re + i*c_im
    ROW_LOOP:
    for (int y = 0; y < height; y++) {
        double c_im = im_start + y * im_step;
        COL_LOOP:
        for (int x = 0; x < width; x++) {
            double c_re = re_start + x * re_step;
            double z_re = 0.0;
            double z_im = 0.0;
            int iterations = 0;

            // z(n+1) = z(n)^2 + c jusqu'a echappement ou max_iter
            ITER_LOOP:
            while (iterations < max_iter) {
                double next_re = z_re * z_re - z_im * z_im + c_re;
                double next_im = 2.0 * z_re * z_im + c_im;
                z_re = next_re;
                z_im = next_im;
                iterations++;
                if (z_re * z_re + z_im * z_im > 4.0)
                    break;
            }
            result[y * width + x] = iterations;
        }
    }
    return 0;
}
