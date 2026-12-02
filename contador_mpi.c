/* contador_mpi.c - Contador de palabras con MPI (1 proceso por equipo, datos por la red).
   El proceso 0 lee el archivo, reparte trozos por la red, todos cuentan y el 0 junta resultados.
   Uso: mpiexec -wdir C:\paralela -hosts 3 DESKTOP-MVMOEF1 1 MSI 1 Nadya 1 contador_mpi.exe
   palabras.txt solo hace falta en el equipo donde corre el proceso 0. */
#include "comun.h"
#include <mpi.h>

#define MAESTRO_TRABAJA 1   /* 1 = el proceso 0 tambien cuenta su trozo; 0 = solo reparte y junta */
#define EXTRA 64            /* bytes extra al final de cada trozo (palabras de maximo 64 letras) */

static void limites(unsigned int n, int nw, int k, unsigned int* s, unsigned int* e,
                    unsigned int* ss, unsigned int* se) {
    *s = (unsigned int)((unsigned long long)n * k / nw);
    *e = (unsigned int)((unsigned long long)n * (k + 1) / nw);
    *ss = *s > 0 ? *s - 1 : 0;
    *se = *e + EXTRA;
    if (*se > n) *se = n;
}

int main(int argc, char** argv) {
    int rank, size, ln;
    char nombre[MPI_MAX_PROCESSOR_NAME];
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Get_processor_name(nombre, &ln);

    const char* ruta = argc > 1 ? argv[1] : "palabras.txt";
    char* buf = NULL;
    unsigned int n = 0;
    if (rank == 0) buf = leer_archivo(ruta, &n);         /* lectura: NO se mide */
    MPI_Bcast(&n, 1, MPI_UNSIGNED, 0, MPI_COMM_WORLD);

    printf("Proceso %d de %d corriendo en el equipo %s\n", rank, size, nombre);
    fflush(stdout);

    Entry* local = (Entry*)calloc(TAM, sizeof(Entry));
    Entry* todas = NULL;
    if (rank == 0) todas = (Entry*)malloc((size_t)size * TAM * sizeof(Entry));
    int primero = MAESTRO_TRABAJA ? 0 : 1;
    int nw = size - primero;
    int bytes_tabla = (int)(TAM * sizeof(Entry));
    unsigned int s, e, ss, se;

    MPI_Barrier(MPI_COMM_WORLD);
    double t0 = MPI_Wtime();

    if (rank == 0) {
        for (int r = primero; r < size; r++) {           /* reparto por la red */
            if (r == 0) continue;
            limites(n, nw, r - primero, &s, &e, &ss, &se);
            MPI_Send(buf + ss, (int)(se - ss), MPI_CHAR, r, 0, MPI_COMM_WORLD);
        }
        if (primero == 0) {
            limites(n, nw, 0, &s, &e, &ss, &se);
            procesar_rango(buf, n, s, e, local, 0);
        }
    } else if (rank >= primero) {
        limites(n, nw, rank - primero, &s, &e, &ss, &se);
        unsigned int len = se - ss;
        char* lb = (char*)malloc(len);
        MPI_Recv(lb, (int)len, MPI_CHAR, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        procesar_rango(lb, len, s - ss, e - ss, local, ss);
        free(lb);
    }

    MPI_Gather(local, bytes_tabla, MPI_BYTE, todas, bytes_tabla, MPI_BYTE, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        Entry* t = (Entry*)calloc(TAM, sizeof(Entry));
        for (int r = 0; r < size; r++) tabla_merge(t, todas + (size_t)r * TAM);
        double t1 = MPI_Wtime();
        char extra[160];
        sprintf(extra, "Modalidad: MPI (%d procesos, 1 por equipo, reparto por red)", size);
        imprimir_resultados(buf, t, t1 - t0, "mpi", extra);
    }
    MPI_Finalize();
    return 0;
}
