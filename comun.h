/* comun.h - Funciones compartidas por las 4 versiones del Contador de palabras */
#ifndef COMUN_H
#define COMUN_H
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

#ifdef __CUDACC__
#define HD __host__ __device__
#else
#define HD
#endif

#define TAM  65536u            /* casillas de la tabla hash (maximo ~30,000 palabras distintas) */
#define MASK (TAM - 1u)
#define FNV_OFF   1469598103934665603ULL
#define FNV_PRIME 1099511628211ULL

typedef struct { unsigned long long h; unsigned int count; unsigned int first; } Entry;

static HD int isws(char c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t'; }

static double ahora(void) {
#ifdef _WIN32
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)f.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
#endif
}

/* Lee todo el archivo a un arreglo (esto NO entra en el tiempo medido) */
static char* leer_archivo(const char* ruta, unsigned int* n) {
    FILE* f = fopen(ruta, "rb");
    if (!f) { printf("No se pudo abrir %s\n", ruta); exit(1); }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* b = (char*)malloc((size_t)sz + 1);
    if (!b) { printf("Sin memoria\n"); exit(1); }
    size_t r = fread(b, 1, (size_t)sz, f);
    fclose(f);
    b[r] = 0;
    *n = (unsigned int)r;
    return b;
}

static void tabla_add(Entry* t, unsigned long long h, unsigned int first, unsigned int c) {
    unsigned int i = (unsigned int)(h & MASK);
    for (;;) {
        if (t[i].h == 0) { t[i].h = h; t[i].first = first; t[i].count = c; return; }
        if (t[i].h == h) { t[i].count += c; return; }
        i = (i + 1) & MASK;
    }
}

static void tabla_merge(Entry* dst, const Entry* src) {
    for (unsigned int j = 0; j < TAM; j++)
        if (src[j].h) tabla_add(dst, src[j].h, src[j].first, src[j].count);
}

/* Cuenta las palabras que EMPIEZAN en [s,e) del arreglo buf (longitud n).
   base se suma a la posicion para guardar posiciones globales. */
static void procesar_rango(const char* buf, unsigned int n, unsigned int s, unsigned int e,
                           Entry* t, unsigned int base) {
    unsigned int i = s;
    if (s > 0 && !isws(buf[s - 1]))            /* esta palabra empezo en el trozo anterior */
        while (i < n && !isws(buf[i])) i++;
    while (i < e) {
        while (i < e && isws(buf[i])) i++;
        if (i >= e) break;
        unsigned int ini = i;
        unsigned long long h = FNV_OFF;
        while (i < n && !isws(buf[i])) { h ^= (unsigned char)buf[i]; h *= FNV_PRIME; i++; }
        if (h == 0) h = 1;
        tabla_add(t, h, base + ini, 1);
    }
}

typedef struct { unsigned int first, len, count; } Item;
static const char* G_BUF;
static int cmp_item(const void* a, const void* b) {
    const Item* x = (const Item*)a;
    const Item* y = (const Item*)b;
    unsigned int m = x->len < y->len ? x->len : y->len;
    int c = memcmp(G_BUF + x->first, G_BUF + y->first, m);
    if (c) return c;
    return (x->len > y->len) - (x->len < y->len);
}

/* Muestra cada palabra con su frecuencia + tiempo, y guarda resultados_<etiqueta>.txt */
static void imprimir_resultados(const char* buf, const Entry* t, double seg,
                                const char* etiqueta, const char* extra) {
    Item* v = (Item*)malloc(TAM * sizeof(Item));
    unsigned int k = 0;
    unsigned long long total = 0;
    for (unsigned int j = 0; j < TAM; j++) {
        if (t[j].h) {
            unsigned int p = t[j].first, l = 0;
            while (buf[p + l] != 0 && !isws(buf[p + l])) l++;
            v[k].first = p; v[k].len = l; v[k].count = t[j].count;
            total += t[j].count; k++;
        }
    }
    G_BUF = buf;
    qsort(v, k, sizeof(Item), cmp_item);

    printf("\n===== CONTADOR DE PALABRAS: %s =====\n", etiqueta);
    printf("TIEMPO DE PROCESAMIENTO: %.6f s\n", seg);
    if (extra && extra[0]) printf("%s\n", extra);
    printf("Total de palabras: %llu | Palabras distintas: %u\n\n", total, k);

    char nombre[128];
    sprintf(nombre, "resultados_%s.txt", etiqueta);
    FILE* f = fopen(nombre, "w");
    for (unsigned int i = 0; i < k; i++) {
        printf("%.*s %u\n", (int)v[i].len, buf + v[i].first, v[i].count);
        if (f) fprintf(f, "%.*s %u\n", (int)v[i].len, buf + v[i].first, v[i].count);
    }
    if (f) fclose(f);
    printf("\nTotal de palabras: %llu | Palabras distintas: %u\n", total, k);
    printf("TIEMPO DE PROCESAMIENTO: %.6f s\n", seg);
    if (extra && extra[0]) printf("%s\n", extra);
    printf("Resultados guardados en %s\n", nombre);
    free(v);
}
#endif
