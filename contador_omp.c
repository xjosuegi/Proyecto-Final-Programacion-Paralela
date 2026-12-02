/* contador_omp.c - Contador de palabras con OpenMP. Uso: contador_omp [palabras.txt]
   Hilos = nucleos (logicos) del equipo; minimo 4. Se puede forzar con: set OMP_NUM_THREADS=8 */
#include "comun.h"
#include <omp.h>

int main(int argc, char** argv) {
    const char* ruta = argc > 1 ? argv[1] : "palabras.txt";
    unsigned int n;
    char* buf = leer_archivo(ruta, &n);                  /* lectura: NO se mide */

    int nt = omp_get_max_threads();
    if (nt < 4) nt = 4;
    Entry** loc = (Entry**)malloc(nt * sizeof(Entry*));
    for (int i = 0; i < nt; i++) loc[i] = (Entry*)calloc(TAM, sizeof(Entry));
    Entry* t = (Entry*)calloc(TAM, sizeof(Entry));
    printf("Hilos OpenMP: %d | Procesadores logicos del equipo: %d\n", nt, omp_get_num_procs());

    double t0 = omp_get_wtime();
    int id;                                  /* MSVC (OpenMP 2.0) exige declarar la variable antes */
    #pragma omp parallel for num_threads(nt) schedule(static, 1)
    for (id = 0; id < nt; id++) {
        unsigned int s = (unsigned int)((unsigned long long)n * id / nt);
        unsigned int e = (unsigned int)((unsigned long long)n * (id + 1) / nt);
        procesar_rango(buf, n, s, e, loc[id], 0);
    }
    for (id = 0; id < nt; id++) tabla_merge(t, loc[id]);
    double t1 = omp_get_wtime();

    char extra[128];
    sprintf(extra, "Modalidad: OpenMP (%d hilos)", nt);
    imprimir_resultados(buf, t, t1 - t0, "omp", extra);
    return 0;
}
