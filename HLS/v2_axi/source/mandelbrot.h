// mandelbrot.h : interface commune des versions 2 (baseline) et 3 (optimisee)
// Cible : Vitis HLS 2023.2, carte Pynq-Z2 (xc7z020clg400-1)
#ifndef MANDELBROT_H
#define MANDELBROT_H

#include "ap_axi_sdata.h"
#include "hls_stream.h"

// Un mot du flux de sortie AXI-Stream : 32 bits de donnees (le nombre
// d'iterations d'un pixel) + TKEEP, TSTRB et TLAST. Meme type que dans les
// tutoriels du cours (Fluid). TLAST est indispensable : c'est lui qui indique
// a l'AXI DMA (canal S2MM) que le transfert est termine.
typedef hls::axis<int, 0, 0, 0,
                  (AXIS_ENABLE_KEEP | AXIS_ENABLE_LAST | AXIS_ENABLE_STRB),
                  false> axis_t;

// Calcule l'image de Mandelbrot et l'envoie pixel par pixel sur out_stream.
//   out_stream : width*height mots, ordre ligne par ligne (ligne 0 = im_start),
//                TLAST = 1 sur le dernier pixel
//   width, height, max_iter, re_start, re_end, im_start, im_end :
//                memes parametres que compute() en Python (registres AXI-Lite)
//   retour     : 0 = succes, 1 = parametres invalides (equivalent du ValueError)
int mandelbrot(hls::stream<axis_t> &out_stream,
               int width, int height, int max_iter,
               double re_start, double re_end,
               double im_start, double im_end);

#endif
