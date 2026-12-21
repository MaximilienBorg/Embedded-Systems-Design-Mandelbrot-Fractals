// mandelbrot.cpp : version 2 = baseline (etapes 2d, 2e, 2f)
//
// Meme algorithme, ligne pour ligne, que la version 1 (et que le Python).
// Seules differences :
//  - les parametres scalaires arrivent par AXI-Lite (une valeur chacun)
//  - les resultats sortent pixel par pixel sur un AXI-Stream (vers le DMA)
//  - le controle (ap_start, ap_done, ...) et le code retour passent par AXI-Lite
// Aucun pragma d'optimisation : c'est la reference pour les rapports de
// synthese de l'etape 2i (les LOOP_TRIPCOUNT servent seulement a obtenir une
// estimation de latence dans le rapport, ils ne changent pas le materiel).
#include "mandelbrot.h"

int mandelbrot(hls::stream<axis_t> &out_stream,
               int width, int height, int max_iter,
               double re_start, double re_end,
               double im_start, double im_end)
{
    // Sortie produite pas a pas -> AXI-Stream
#pragma HLS INTERFACE mode=axis port=out_stream
    // Parametres lus une seule fois -> registres AXI-Lite
#pragma HLS INTERFACE mode=s_axilite port=width
#pragma HLS INTERFACE mode=s_axilite port=height
#pragma HLS INTERFACE mode=s_axilite port=max_iter
#pragma HLS INTERFACE mode=s_axilite port=re_start
#pragma HLS INTERFACE mode=s_axilite port=re_end
#pragma HLS INTERFACE mode=s_axilite port=im_start
#pragma HLS INTERFACE mode=s_axilite port=im_end
    // Registre de controle + valeur de retour (etape 2f)
#pragma HLS INTERFACE mode=s_axilite port=return

    // Equivalent du "raise ValueError" Python
    if (width < 2 || height < 2 || max_iter < 1)
        return 1;

    double re_step = (re_end - re_start) / (width - 1);
    double im_step = (im_end - im_start) / (height - 1);

    ROW_LOOP:
    for (int y = 0; y < height; y++) {
#pragma HLS LOOP_TRIPCOUNT min=240 max=240 avg=240
        double c_im = im_start + y * im_step;

        COL_LOOP:
        for (int x = 0; x < width; x++) {
#pragma HLS LOOP_TRIPCOUNT min=320 max=320 avg=320
            double c_re = re_start + x * re_step;
            double z_re = 0.0;
            double z_im = 0.0;
            int iterations = 0;

            // z(n+1) = z(n)^2 + c jusqu'a echappement ou max_iter
            ITER_LOOP:
            while (iterations < max_iter) {
#pragma HLS LOOP_TRIPCOUNT min=1 max=100 avg=26
                double next_re = z_re * z_re - z_im * z_im + c_re;
                double next_im = 2.0 * z_re * z_im + c_im;
                z_re = next_re;
                z_im = next_im;
                iterations++;
                if (z_re * z_re + z_im * z_im > 4.0)
                    break;
            }

            // Envoi du pixel sur le flux AXI-Stream
            axis_t pix;
            pix.data = iterations;
            pix.keep = -1;      // les 4 octets du mot sont valides
            pix.strb = -1;
            pix.last = (y == height - 1) && (x == width - 1);
            out_stream.write(pix);
        }
    }
    return 0;   // succes
}
