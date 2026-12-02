/* gen_datos.c - Genera palabras.txt en paralelo (OpenMP). Uso: gen_datos [num_palabras] [archivo] */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>

static unsigned long long mix(unsigned long long x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

int main(int argc, char** argv) {
    long long N = argc > 1 ? atoll(argv[1]) : 10500000LL;      /* mas de 10,000,000 */
    const char* ruta = argc > 2 ? argv[2] : "palabras.txt";
    const int V = 5000;                                         /* vocabulario: palabra0000..palabra4999 */
    size_t tam = (size_t)N * 12;
    char* b = (char*)malloc(tam);
    if (!b) { printf("Sin memoria\n"); return 1; }
    double t0 = omp_get_wtime();
    int i;                                   /* MSVC (OpenMP 2.0) exige declarar la variable antes */
    #pragma omp parallel for schedule(static)
    for (i = 0; i < (int)N; i++) {
        int v = (int)(mix((unsigned long long)i) % (unsigned long long)V);
        char* p = b + (size_t)i * 12;
        memcpy(p, "palabra", 7);
        p[7] = (char)('0' + v / 1000);
        p[8] = (char)('0' + (v / 100) % 10);
        p[9] = (char)('0' + (v / 10) % 10);
        p[10] = (char)('0' + v % 10);
        p[11] = ((i + 1) % 10 == 0) ? '\n' : ' ';
    }
    double t1 = omp_get_wtime();
    FILE* f = fopen(ruta, "wb");
    if (!f) { printf("No se pudo crear %s\n", ruta); return 1; }
    fwrite(b, 1, tam, f);
    fclose(f);
    printf("Generadas %lld palabras (%zu bytes) en %s con %d hilos. Tiempo de generacion: %.3f s\n",
           N, tam, ruta, omp_get_max_threads(), t1 - t0);
    free(b);
    return 0;
}
