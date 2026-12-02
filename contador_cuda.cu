/* contador_cuda.cu - Contador de palabras con CUDA (GPU). Uso: contador_cuda [palabras.txt]
   Cada hilo de la GPU cuenta las palabras de un trozo y las suma en una tabla hash global (atomicas). */
#include "comun.h"
#include <cuda_runtime.h>

#define BLOQUES 256
#define HILOS   256

#define CK(x) do { cudaError_t err = (x); if (err != cudaSuccess) { \
    printf("Error CUDA: %s (linea %d)\n", cudaGetErrorString(err), __LINE__); exit(1); } } while (0)

__global__ void k_contar(const char* buf, unsigned int n, Entry* t, unsigned int chunk) {
    unsigned long long tid = (unsigned long long)blockIdx.x * blockDim.x + threadIdx.x;
    unsigned long long s = tid * chunk;
    if (s >= n) return;
    unsigned long long e = s + chunk;
    if (e > n) e = n;
    unsigned long long i = s;
    if (s > 0 && !isws(buf[s - 1]))
        while (i < n && !isws(buf[i])) i++;
    while (i < e) {
        while (i < e && isws(buf[i])) i++;
        if (i >= e) break;
        unsigned int ini = (unsigned int)i;
        unsigned long long h = FNV_OFF;
        while (i < n && !isws(buf[i])) { h ^= (unsigned char)buf[i]; h *= FNV_PRIME; i++; }
        if (h == 0) h = 1;
        unsigned int j = (unsigned int)(h & MASK);
        for (;;) {
            unsigned long long old = atomicCAS(&t[j].h, 0ULL, h);
            if (old == 0ULL) { t[j].first = ini; atomicAdd(&t[j].count, 1u); break; }
            if (old == h)    { atomicAdd(&t[j].count, 1u); break; }
            j = (j + 1) & MASK;
        }
    }
}

int main(int argc, char** argv) {
    const char* ruta = argc > 1 ? argv[1] : "palabras.txt";
    unsigned int n;
    char* buf = leer_archivo(ruta, &n);                  /* lectura: NO se mide */

    cudaDeviceProp p;
    CK(cudaGetDeviceProperties(&p, 0));
    printf("GPU: %s | Bloques: %d x Hilos: %d = %d hilos\n", p.name, BLOQUES, HILOS, BLOQUES * HILOS);

    char* d_buf; Entry* d_t;
    CK(cudaFree(0));                                     /* inicializa el contexto (fuera del tiempo) */
    CK(cudaMalloc((void**)&d_buf, n));
    CK(cudaMalloc((void**)&d_t, TAM * sizeof(Entry)));
    Entry* t = (Entry*)calloc(TAM, sizeof(Entry));
    unsigned int total_hilos = BLOQUES * HILOS;
    unsigned int chunk = (n + total_hilos - 1) / total_hilos;

    cudaEvent_t ea, eb;
    cudaEventCreate(&ea); cudaEventCreate(&eb);

    double t0 = ahora();
    CK(cudaMemcpy(d_buf, buf, n, cudaMemcpyHostToDevice));
    CK(cudaMemset(d_t, 0, TAM * sizeof(Entry)));
    cudaEventRecord(ea);
    k_contar<<<BLOQUES, HILOS>>>(d_buf, n, d_t, chunk);
    cudaEventRecord(eb);
    CK(cudaEventSynchronize(eb));
    CK(cudaGetLastError());
    CK(cudaMemcpy(t, d_t, TAM * sizeof(Entry), cudaMemcpyDeviceToHost));
    double t1 = ahora();

    float ms = 0;
    cudaEventElapsedTime(&ms, ea, eb);
    char extra[200];
    sprintf(extra, "Modalidad: CUDA en %s | Solo kernel: %.3f ms (el tiempo total incluye copias CPU<->GPU)", p.name, ms);
    imprimir_resultados(buf, t, t1 - t0, "cuda", extra);

    cudaFree(d_buf); cudaFree(d_t);
    return 0;
}
