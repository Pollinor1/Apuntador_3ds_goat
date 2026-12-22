#include "hoja.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *txt(const cJSON *o, const char *k) {
    const cJSON *v = cJSON_GetObjectItemCaseSensitive(o, k);
    return cJSON_IsString(v) ? v->valuestring : "";
}

bool config_leer(const char *ruta, Config *c, char *error, size_t n) {
    memset(c, 0, sizeof *c);
    FILE *f = fopen(ruta, "rb");
    if (!f) { snprintf(error, n, "Falta el archivo config.json"); return false; }
    char *b = calloc(1, 16385);
    if (b) b[fread(b, 1, 16384, f)] = 0;
    fclose(f);
    const char *ini = b ? b : "";
    if (!strncmp(ini, "\xEF\xBB\xBF", 3)) ini += 3;     // el Bloc de notas mete esta marca
    cJSON *j = cJSON_Parse(ini);
    free(b);
    if (!j) { snprintf(error, n, "config.json está mal escrito"); return false; }
    const cJSON *s = cJSON_GetObjectItemCaseSensitive(j, "sync");
    if (!s) s = j;
    snprintf(c->url, sizeof c->url, "%s", txt(s, "url"));
    snprintf(c->clave, sizeof c->clave, "%s", txt(s, "token"));
    cJSON_Delete(j);
    if (strncmp(c->url, "http", 4) || strstr(c->url, "PEGA")) { snprintf(error, n, "Falta la URL en config.json"); return false; }
    if (!c->clave[0] || strstr(c->clave, "PEGA")) { snprintf(error, n, "Falta la clave en config.json"); return false; }
    return true;
}

cJSON *hoja_pedir(const Config *c, const char *accion, const cJSON *items, EstadoRed *e, LatidoFn latido, Respuesta *crudo) {
    cJSON *p = cJSON_CreateObject();
    cJSON_AddStringToObject(p, "k", c->clave);
    cJSON_AddStringToObject(p, "action", accion);
    if (items) cJSON_AddItemReferenceToObject(p, "items", (cJSON *)items);
    char *json = cJSON_PrintUnformatted(p);
    cJSON_Delete(p);
    Respuesta r;
    bool ok = json && red_post(c->url, json, &r, e, latido);
    cJSON_free(json);
    if (!ok) return NULL;
    cJSON *j = cJSON_Parse(r.datos);
    if (!j) {
        snprintf(e->error, sizeof e->error, "Google no ha devuelto datos (HTTP %ld)", e->http);
    } else if (!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(j, "ok"))) {
        snprintf(e->error, sizeof e->error, "La hoja dice: %s", txt(j, "error"));
        cJSON_Delete(j);
        j = NULL;
    }
    if (j && crudo) *crudo = r; else red_liberar(&r);
    return j;
}
