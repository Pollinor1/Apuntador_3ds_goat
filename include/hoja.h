#pragma once
#include <stdbool.h>
#include "cJSON.h"
#include "red.h"

typedef struct { char url[512]; char clave[256]; } Config;

// Lee {"sync":{"url","token"}} (el config.json de la Raspberry) o {"url","token"}.
bool config_leer(const char *ruta, Config *c, char *error, size_t n);
// Pide una acción ("ping", "pull" o "push" con items). NULL si falla; el motivo queda en e->error.
// Si crudo no es NULL, se queda con el texto recibido (hay que liberarlo).
cJSON *hoja_pedir(const Config *c, const char *accion, const cJSON *items, EstadoRed *e, LatidoFn latido, Respuesta *crudo);
