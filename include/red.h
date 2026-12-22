#pragma once
#include <stdbool.h>
#include <stddef.h>

typedef struct { char *datos; size_t n; } Respuesta;

typedef struct {
    long http;          // código HTTP final
    int curl;           // código de error de libcurl (0 = bien)
    char error[256];    // explicación en claro, sin la URL ni la clave
    double segundos;
} EstadoRed;

// Devuelve false para cancelar. Se llama a menudo durante la petición.
typedef bool (*LatidoFn)(void);

// POST de un JSON al Apps Script. Sigue la redirección 302 que siempre hace Google.
bool red_post(const char *url, const char *json, Respuesta *r, EstadoRed *e, LatidoFn latido);
void red_liberar(Respuesta *r);
