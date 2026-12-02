/* contador_sec.c - Contador de palabras SECUENCIAL. Uso: contador_sec [palabras.txt] */
#include "comun.h" 

int main(int argc, char** argv) {
    const char* ruta = argc > 1 ? argv[1] : "palabras.txt";
    unsigned int n;
    char* buf = leer_archivo(ruta, &n);                  /* lectura: NO se mide */
    Entry* t = (Entry*)calloc(TAM, sizeof(Entry));

    double t0 = ahora();
    procesar_rango(buf, n, 0, n, t, 0);                  /* solo el procesamiento */
    double t1 = ahora();

    imprimir_resultados(buf, t, t1 - t0, "sec", "Modalidad: Secuencial (1 hilo)");
    return 0;
}
