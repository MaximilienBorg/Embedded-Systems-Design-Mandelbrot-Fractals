// mandelbrot.h : version 1, traduction C++ directe de compute() (Python)
#ifndef MANDELBROT_H
#define MANDELBROT_H

// Taille maximale de l'image (utile pour dimensionner les tableaux du testbench)
#define MAX_WIDTH  1024
#define MAX_HEIGHT 1024

// Calcule le nombre d'iterations avant echappement pour chaque pixel.
// result doit contenir height*width entiers, ordre ligne par ligne
// (result[y*width + x]), comme le tableau NumPy de forme (height, width).
// Retourne 0 si tout s'est bien passe, 1 si les parametres sont invalides
// (equivalent du ValueError Python).
int compute(int *result, int width, int height, int max_iter,
            double re_start, double re_end, double im_start, double im_end);

#endif
