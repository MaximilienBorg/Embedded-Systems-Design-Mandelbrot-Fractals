// mandelbrot.cpp : version 3 optimisee (etape 2j)
// Meme interface et memes resultats (bit a bit) que les versions 1 et 2.
//
// Probleme de la version 2 : dans ITER_LOOP, l'iteration n+1 a besoin de
// z(n), qui sort d'une chaine multiplication + soustraction + addition en
// double (une vingtaine de cycles). Le materiel attend donc ~20 a 30 cycles
// par iteration et les operateurs sont inoccupes la plupart du temps.
//
// Idee : les pixels sont independants. On traite les pixels par lots de
// P = 64. Un "tour" (LANE_LOOP) fait avancer chacun des 64 pixels d'une
// iteration : a chaque cycle, un pixel different entre dans le pipeline.
// Dans un meme tour, les 64 iterations de la boucle touchent 64 pixels
// differents : il n'y a aucune dependance entre elles, donc la boucle peut
// demarrer une nouvelle iteration a chaque cycle (II = 1). Le pipeline se
// vide a la fin du tour (D cycles) avant que le tour suivant ne relise les
// pixels : un tour coute environ P + D cycles pour P iterations utiles.
//
// Optimisations :
//  1) entrelacement de P pixels ("lanes") -> LANE_LOOP pipelinee a II = 1
//  2) test d'echappement fait sur z(n) au debut de la visite suivante :
//     z_re^2 et z_im^2 servent a la fois au test |z|^2 > 4 et au calcul de
//     z(n+1) (4 multiplications par iteration au lieu de 6, et le test
//     n'attend plus la mise a jour : pipeline plus court)
//  3) 2*z_re*z_im remplace par ab + ab (exact en virgule flottante,
//     une multiplication de moins : 3 multiplieurs double au total)
//  4) arret anticipe : on quitte ROUND_LOOP des que les P pixels ont fini
//  5) BIND_STORAGE : etat des pixels en memoires double port (LUTRAM)
//
// Exactitude : les operations double sont faites dans le meme ordre que le
// Python, donc le resultat est identique pixel par pixel (verifie par le
// testbench).
#include "mandelbrot.h"

#define P 64   // pixels entrelaces : compromis entre la vidange du pipeline
               // (petit P) et l'attente du pixel le plus lent du lot (grand P)

int mandelbrot(hls::stream<axis_t> &out_stream,
               int width, int height, int max_iter,
               double re_start, double re_end,
               double im_start, double im_end)
{
#pragma HLS INTERFACE mode=axis port=out_stream
#pragma HLS INTERFACE mode=s_axilite port=width
#pragma HLS INTERFACE mode=s_axilite port=height
#pragma HLS INTERFACE mode=s_axilite port=max_iter
#pragma HLS INTERFACE mode=s_axilite port=re_start
#pragma HLS INTERFACE mode=s_axilite port=re_end
#pragma HLS INTERFACE mode=s_axilite port=im_start
#pragma HLS INTERFACE mode=s_axilite port=im_end
#pragma HLS INTERFACE mode=s_axilite port=return

    if (width < 2 || height < 2 || max_iter < 1)
        return 1;

    double re_step = (re_end - re_start) / (width - 1);
    double im_step = (im_end - im_start) / (height - 1);
    int total = width * height;

    // Etat des P pixels en cours de calcul (petites memoires double port)
    double zr[P], zi[P], cr[P], ci[P];
    int    it[P];
    bool   act[P];
    // Memoires double port simples (1 port lecture + 1 port ecriture) en LUTRAM :
    // LANE_LOOP lit et ecrit chaque tableau a chaque cycle, ce qui exige 2 ports
    // pour tenir II = 1.
#pragma HLS BIND_STORAGE variable=zr  type=ram_s2p impl=lutram
#pragma HLS BIND_STORAGE variable=zi  type=ram_s2p impl=lutram
#pragma HLS BIND_STORAGE variable=cr  type=ram_s2p impl=lutram
#pragma HLS BIND_STORAGE variable=ci  type=ram_s2p impl=lutram
#pragma HLS BIND_STORAGE variable=it  type=ram_s2p impl=lutram
#pragma HLS BIND_STORAGE variable=act type=ram_s2p impl=lutram

    int x0 = 0, y0 = 0;   // coordonnees du premier pixel du lot courant

    BATCH_LOOP:
    for (int base = 0; base < total; base += P) {
#pragma HLS LOOP_TRIPCOUNT min=1200 max=1200 avg=1200

        // ---- 1) Chargement de P pixels consecutifs (ordre ligne par ligne) ----
        int x = x0, y = y0;
        INIT_LOOP:
        for (int l = 0; l < P; l++) {
#pragma HLS PIPELINE II=1
            cr[l]  = re_start + x * re_step;   // meme formule que le Python
            ci[l]  = im_start + y * im_step;
            zr[l]  = 0.0;
            zi[l]  = 0.0;
            it[l]  = 0;
            act[l] = (base + l < total);       // lanes vides au dernier lot
            if (x == width - 1) { x = 0; y++; } else { x++; }
        }
        x0 = x;
        y0 = y;

        // ---- 2) Iterations entrelacees jusqu'a ce que les P pixels aient fini ----
        ROUND_LOOP:
        while (true) {
#pragma HLS LOOP_TRIPCOUNT min=1 max=101 avg=41
            int n_active = 0;

            LANE_LOOP:
            for (int l = 0; l < P; l++) {
#pragma HLS PIPELINE II=1
                // Chaque iteration de LANE_LOOP touche une lane differente :
                // pas de dependance entre iterations sur ces tableaux.
#pragma HLS DEPENDENCE variable=zr  type=inter dependent=false
#pragma HLS DEPENDENCE variable=zi  type=inter dependent=false
#pragma HLS DEPENDENCE variable=it  type=inter dependent=false
#pragma HLS DEPENDENCE variable=act type=inter dependent=false
                if (act[l]) {
                    double a  = zr[l];
                    double b  = zi[l];
                    double a2 = a * a;
                    double b2 = b * b;
                    double ab = a * b;
                    // Test sur z(it) : equivalent au test du Python fait
                    // juste apres l'increment de iterations
                    if (a2 + b2 > 4.0 || it[l] == max_iter) {
                        act[l] = false;              // pixel termine
                    } else {
                        zr[l] = a2 - b2 + cr[l];     // = z_re*z_re - z_im*z_im + c_re
                        zi[l] = (ab + ab) + ci[l];   // = 2.0*z_re*z_im + c_im
                        it[l] = it[l] + 1;
                        n_active++;
                    }
                }
            }
            if (n_active == 0)
                break;
        }

        // ---- 3) Envoi des P resultats dans le flux, dans l'ordre ----
        OUT_LOOP:
        for (int l = 0; l < P; l++) {
#pragma HLS PIPELINE II=1
            if (base + l < total) {
                axis_t pix;
                pix.data = it[l];
                pix.keep = -1;
                pix.strb = -1;
                pix.last = (base + l == total - 1);
                out_stream.write(pix);
            }
        }
    }
    return 0;
}
