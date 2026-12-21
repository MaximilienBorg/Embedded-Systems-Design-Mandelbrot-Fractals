// tb_mandelbrot.cpp : testbench de la version 1 (etape 2b / 2c)
// 1) appelle compute() avec les memes parametres que le notebook
// 2) compare pixel par pixel avec la sortie du Python (golden_320x240_100.txt)
// 3) ecrit le resultat C++ dans csim_result_v1.txt (pour tracer l'image)
// Retourne 0 si tout est identique (le flot HLS considere alors la C-sim OK).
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

    // ---- Appel de la fonction a tester ----
    int ret = compute(result, WIDTH, HEIGHT, MAX_ITER, -2.0, 1.0, -1.2, 1.2);
    if (ret != 0) { printf("ERREUR : compute() a retourne %d\n", ret); return 1; }

    // ---- Comparaison pixel par pixel ----
    int errors = 0;
    long long sum = 0;
    int inside = 0;
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        sum += result[i];
        if (result[i] == MAX_ITER) inside++;
        if (result[i] != golden[i]) {
            if (errors < 10)
                printf("Ecart pixel (y=%d, x=%d) : C++=%d, Python=%d\n",
                       i / WIDTH, i % WIDTH, result[i], golden[i]);
            errors++;
        }
    }

    // ---- Sauvegarde du resultat C++ ----
    FILE *fo = fopen("csim_result_v1.txt", "w");
    if (fo) { for (int i = 0; i < WIDTH * HEIGHT; i++) fprintf(fo, "%d\n", result[i]); fclose(fo); }

    // ---- Test du cas invalide (equivalent du ValueError) ----
    int bad = compute(result, 1, HEIGHT, MAX_ITER, -2.0, 1.0, -1.2, 1.2);

    // ---- Apercu ASCII (1 pixel sur 8 en x, 1 sur 12 en y) ----
    // Ligne y = 0 correspond a im_start : on affiche du haut (im_end) vers le bas
    for (int y = HEIGHT - 1; y >= 0; y -= 12) {
        for (int x = 0; x < WIDTH; x += 8)
            putchar(result[y * WIDTH + x] == MAX_ITER ? '#' :
                    result[y * WIDTH + x] > 10 ? '+' : '.');
        putchar('\n');
    }

    printf("Image %dx%d, max_iter=%d\n", WIDTH, HEIGHT, MAX_ITER);
    printf("Somme des iterations : %lld (Python : 1962332)\n", sum);
    printf("Pixels non echappes  : %d (Python : 16396)\n", inside);
    printf("Cas invalide (width=1) : code retour %d (attendu 1)\n", bad);

    if (errors == 0 && bad == 1) {
        printf("*** TEST PASSED : resultat identique au Python (0 ecart sur %d pixels) ***\n",
               WIDTH * HEIGHT);
        return 0;
    }
    printf("*** TEST FAILED : %d pixels differents ***\n", errors);
    return 1;
}
