// Conexión HTTPS con el Apps Script: libcurl + mbedTLS (TLS 1.2), sin usar el
// cifrado del sistema de la consola, que es antiguo y Google puede rechazar.
#include "red.h"
#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef RUTA_CA
#define RUTA_CA "romfs:/cacert.pem"
#endif
#define MAX_RESPUESTA (6 * 1024 * 1024)

static size_t escribir(char *p, size_t t, size_t n, void *u) {
    Respuesta *r = u;
    size_t b = t * n;
    if (r->n + b > MAX_RESPUESTA) return 0;
    char *q = realloc(r->datos, r->n + b + 1);
    if (!q) return 0;
    r->datos = q;
    memcpy(q + r->n, p, b);
    r->n += b;
    q[r->n] = 0;
    return b;
}

static int progreso(void *u, curl_off_t a, curl_off_t b, curl_off_t c, curl_off_t d) {
    (void)a; (void)b; (void)c; (void)d;
    LatidoFn f = *(LatidoFn *)u;
    return f && !f() ? 1 : 0;
}

void red_liberar(Respuesta *r) { free(r->datos); r->datos = NULL; r->n = 0; }

bool red_post(const char *url, const char *json, Respuesta *r, EstadoRed *e, LatidoFn latido) {
    memset(r, 0, sizeof *r);
    memset(e, 0, sizeof *e);
    CURL *c = curl_easy_init();
    if (!c) { snprintf(e->error, sizeof e->error, "No arranca libcurl"); e->curl = -1; return false; }
    char detalle[CURL_ERROR_SIZE] = "";
    struct curl_slist *cab = curl_slist_append(NULL, "Content-Type: application/json");
    cab = curl_slist_append(cab, "Expect:");
    curl_easy_setopt(c, CURLOPT_URL, url);
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, cab);
    curl_easy_setopt(c, CURLOPT_POSTFIELDS, json);      // tras el 302, curl pasa solo a GET
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_MAXREDIRS, 5L);
    if (!strncmp(url, "https://", 8)) curl_easy_setopt(c, CURLOPT_REDIR_PROTOCOLS_STR, "https");
    curl_easy_setopt(c, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 2L);
    curl_easy_setopt(c, CURLOPT_CAINFO, RUTA_CA);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");   // gzip: el historial pesa mucho menos
    curl_easy_setopt(c, CURLOPT_USERAGENT, "apuntador-3ds/1.0");
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 30L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 120L);
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, escribir);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, r);
    curl_easy_setopt(c, CURLOPT_ERRORBUFFER, detalle);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, progreso);
    curl_easy_setopt(c, CURLOPT_XFERINFODATA, &latido);
    CURLcode rc = curl_easy_perform(c);
    e->curl = rc;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &e->http);
    curl_easy_getinfo(c, CURLINFO_TOTAL_TIME, &e->segundos);
    if (rc != CURLE_OK) snprintf(e->error, sizeof e->error, "%s", detalle[0] ? detalle : curl_easy_strerror(rc));
    curl_slist_free_all(cab);
    curl_easy_cleanup(c);
    if (rc != CURLE_OK || !r->datos) {
        if (rc == CURLE_OK) snprintf(e->error, sizeof e->error, "Respuesta vacía");
        red_liberar(r);
        return false;
    }
    return true;
}
