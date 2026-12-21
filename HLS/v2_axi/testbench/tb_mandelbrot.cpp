// tb_mandelbrot.cpp : testbench des versions 2 et 3 (etape 2g)
// Par rapport au testbench v1 :
//  - la sortie est lue dans un hls::stream (comme le ferait le DMA)
//  - on verifie le nombre de mots recus et la position de TLAST
//  - on verifie la valeur de retour (0 = succes, 1 = parametres invalides)
#include <cstdio>
#include "mandelbrot.h"

#define WIDTH    320
#define HEIGHT   240
#define MAX_ITER 100

static int golden[WIDTH * HEIGHT];
static int result[WIDTH * HEIGHT];

// Ouvre le fichier de reference. Vitis HLS copie normalement les fichiers
// "testbench" dans le dossier d'execution (proj_xxx/solution1/csim/build).
// Si ce n'est pas le cas, on le cherche dans le dossier des sources,
// 4 niveaux plus haut (meme chose depuis solution1/sim/wrapc en co-simulation).
static FILE *open_golden(void)
{
    const char *paths[] = {
        "golden_320x240_100.txt",
        "../../../../golden_320x240_100.txt",
        "../../../golden_320x240_100.txt",
        "../../golden_320x240_100.txt",
        "../golden_320x240_100.txt"
    };
    for (unsigned i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
        FILE *f = fopen(paths[i], "r");
        if (f) { printf("Reference lue dans : %s\n", paths[i]); return f; }
    }
    printf("ERREUR : golden_320x240_100.txt introuvable.\n"
           "Ajouter ce fichier comme fichier testbench (Add Test Bench File)\n"
           "ou le copier dans le dossier d'execution de la simulation.\n");
    return NULL;
}

int main()
{
    // ---- Lecture de la reference Python ----
    FILE *fg = open_golden();
    if (!fg) return 1;
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        if (fscanf(fg, "%d", &golden[i]) != 1) {
            printf("ERREUR : fichier golden incomplet (%d valeurs)\n", i);
            fclose(fg); return 1;
        }
    }
    fclose(fg);

    // ---- Appel de l'IP (comme le PS l'appellera) ----
    hls::stream<axis_t> out_stream;
    int ret = mandelbrot(out_stream, WIDTH, HEIGHT, MAX_ITER, -2.0, 1.0, -1.2, 1.2);

    // ---- Lecture du flux et controle de TLAST ----
    int received = 0, tlast_errors = 0;
    while (!out_stream.empty()) {
        axis_t pix = out_stream.read();
        bool expected_last = (received == WIDTH * HEIGHT - 1);
        if ((pix.last == 1) != expected_last) tlast_errors++;
        if (received < WIDTH * HEIGHT) result[received] = (int)pix.data;
        received++;
    }

    // ---- Comparaison pixel par pixel ----
    int errors = 0;
    long long sum = 0;
    int inside = 0;
    for (int i = 0; i < WIDTH * HEIGHT && i < received; i++) {
        sum += result[i];
        if (result[i] == MAX_ITER) inside++;
        if (result[i] != golden[i]) {
            if (errors < 10)
                printf("Ecart pixel (y=%d, x=%d) : C++=%d, Python=%d\n",
                       i / WIDTH, i % WIDTH, result[i], golden[i]);
            errors++;
        }
    }

    FILE *fo = fopen("csim_result.txt", "w");
    if (fo) { for (int i = 0; i < received && i < WIDTH * HEIGHT; i++) fprintf(fo, "%d\n", result[i]); fclose(fo); }

    // ---- Cas invalide : retour 1 et aucun mot dans le flux ----
    hls::stream<axis_t> bad_stream;
    int bad = mandelbrot(bad_stream, 1, HEIGHT, MAX_ITER, -2.0, 1.0, -1.2, 1.2);
    bool bad_ok = (bad == 1) && bad_stream.empty();

    printf("Valeur de retour      : %d (attendu 0)\n", ret);
    printf("Mots recus sur le flux: %d (attendu %d)\n", received, WIDTH * HEIGHT);
    printf("Erreurs de TLAST      : %d\n", tlast_errors);
    printf("Somme des iterations  : %lld (Python : 1962332)\n", sum);
    printf("Pixels non echappes   : %d (Python : 16396)\n", inside);
    printf("Cas invalide          : retour %d, flux vide : %s\n", bad, bad_stream.empty() ? "oui" : "non");

    if (ret == 0 && received == WIDTH * HEIGHT && tlast_errors == 0 && errors == 0 && bad_ok) {
        printf("*** TEST PASSED : resultat identique au Python (0 ecart sur %d pixels) ***\n",
               WIDTH * HEIGHT);
        return 0;
    }
    printf("*** TEST FAILED : %d pixels differents ***\n", errors);
    return 1;
}
