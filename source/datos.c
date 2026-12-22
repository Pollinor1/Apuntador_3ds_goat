#include "datos.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

char dir_app[128] = "sdmc:/3ds/apuntador", coach[40] = "";
Ejer *plan; int n_plan;
Serie *series; int n_series; static int cap_series;
Dia *dias; int n_dias; static int cap_dias;
Semana *semanas; int n_semanas; static int cap_semanas;
cJSON *cola;
char sesiones[8][32]; int n_sesiones;
int bajado_dia;
static int dia_inicio;
static char (*nombres)[80]; static int n_nombres, cap_nombres;
static cJSON *pines;
Ajustes aj = {2, 1, 180};
const char *CAMPO_ID[D_TOTAL] = {"peso", "cardio", "recup", "tipo", "entreno", "sensEntreno", "pasos", "agua", "sensDieta", "libre", "supl", "notas"};
const char *CAMPO[D_TOTAL] = {"Peso en ayunas", "Cardio 30 min", "Recuperación", "Tipo de día", "Entreno", "Sens. entreno", "Pasos", "Agua", "Sens. dieta", "Comida libre", "Suplementos", "Notas"};

#define CRECE(v, n, cap) do { if ((n) >= (cap)) { cap = cap ? cap * 2 : 64; v = realloc(v, sizeof *(v) * cap); if (!v) abort(); } } while (0)
static const cJSON *hijo(const cJSON *o, const char *k) { return cJSON_GetObjectItemCaseSensitive(o, k); }
static const char *txt(const cJSON *v) { return cJSON_IsString(v) ? v->valuestring : ""; }
static void valor(const cJSON *v, char *b, size_t n) {      // numero o texto, tal como se vera
    if (cJSON_IsNumber(v)) { char t[32]; snprintf(b, n, "%s", fmt((float)v->valuedouble, t)); }
    else snprintf(b, n, "%s", txt(v));
}

// ---------- fechas ----------
static int civil(int y, int m, int d) {                     // dias desde 1970-01-01
    y -= m <= 2;
    int e = y / 400, a = y - e * 400, u = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return e * 146097 + a * 365 + a / 4 - a / 100 + u - 719468;
}
static void descivil(int z, int *y, int *m, int *d) {
    z += 719468;
    int e = z / 146097, o = z - e * 146097, a = (o - o / 1460 + o / 36524 - o / 146096) / 365;
    int u = o - (365 * a + a / 4 - a / 100), p = (5 * u + 2) / 153;
    *d = u - (153 * p + 2) / 5 + 1;
    *m = p < 10 ? p + 3 : p - 9;
    *y = a + e * 400 + (*m <= 2);
}
int dia_de(const char *s) { int y, m, d; return s && sscanf(s, "%d-%d-%d", &y, &m, &d) == 3 ? civil(y, m, d) : 0; }
void iso_de(int z, char *b) { int y, m, d; descivil(z, &y, &m, &d); snprintf(b, 11, "%04u-%02u-%02u", (unsigned)y % 10000u, (unsigned)m % 100u, (unsigned)d % 100u); }
#ifndef HOY_FIJO
int hoy(void) { time_t t = time(NULL); struct tm l = *localtime(&t); return civil(l.tm_year + 1900, l.tm_mon + 1, l.tm_mday); }
#else
int hoy_pc; int hoy(void) { return hoy_pc; }
#endif
int dia_semana(int z) { return ((z + 3) % 7 + 7) % 7; }
static const char *MES[] = {"ene", "feb", "mar", "abr", "may", "jun", "jul", "ago", "sep", "oct", "nov", "dic"};
static const char *MESM[] = {"ENE", "FEB", "MAR", "ABR", "MAY", "JUN", "JUL", "AGO", "SEP", "OCT", "NOV", "DIC"};
static const char *DS[] = {"LUNES", "MARTES", "MIÉRCOLES", "JUEVES", "VIERNES", "SÁBADO", "DOMINGO"};
void fecha_corta(int z, char *b, size_t n) { int y, m, d; descivil(z, &y, &m, &d); snprintf(b, n, "%d %s", d, MES[m - 1]); }
void fecha_larga(int z, char *b, size_t n) { int y, m, d; descivil(z, &y, &m, &d); snprintf(b, n, "%s %d %s", DS[dia_semana(z)], d, MESM[m - 1]); }
int semana_de(int z) {
    for (int i = 0; i < n_semanas; i++) if (semanas[i].del && z >= semanas[i].del && z < semanas[i].del + 7) return semanas[i].semana;
    return dia_inicio && z >= dia_inicio ? (z - dia_inicio) / 7 + 1 : 1;
}

// ---------- textos ----------
float num(const char *s) {
    char b[32], *f;
    size_t j = 0;
    if (!s) return NADA_F;
    bool coma = strchr(s, ',') != NULL;
    for (; *s && j < sizeof b - 1; s++) { if (*s == '.' && coma) continue; b[j++] = *s == ',' ? '.' : *s; }
    b[j] = 0;
    float v = strtof(b, &f);
    while (*f == ' ') f++;
    return f == b || *f ? NADA_F : v;
}
const char *fmt(float v, char *b) {
    int c = (int)lroundf(fabsf(v) * 100);
    const char *s = v < 0 && c ? "-" : "";
    if (c % 100 == 0) sprintf(b, "%s%d", s, c / 100);
    else if (c % 10 == 0) sprintf(b, "%s%d,%d", s, c / 100, c / 10 % 10);
    else sprintf(b, "%s%d,%02d", s, c / 100, c % 100);
    return b;
}
const char *miles(float v, char *b) {
    int n = (int)lroundf(v);
    if (n >= 1000000) sprintf(b, "%d.%03d.%03d", n / 1000000, n / 1000 % 1000, n % 1000);
    else if (n >= 1000) sprintf(b, "%d.%03d", n / 1000, n % 1000);
    else sprintf(b, "%d", n);
    return b;
}
void titulo(const char *in, char *out, size_t n) {
    size_t j = 0;
    bool ini = true;
    for (; *in && j + 1 < n; in++) {
        char c = *in;
        if (!ini && c >= 'A' && c <= 'Z') c += 32;
        else if (ini && c >= 'a' && c <= 'z') c -= 32;
        ini = c == ' ' || c == '(';
        out[j++] = c;
    }
    out[j] = 0;
}

// ---------- archivos ----------
static void ruta(char *b, size_t n, const char *f) { snprintf(b, n, "%s/%s", dir_app, f); }
static char *leer(const char *f, size_t *n) {
    char r[200];
    ruta(r, sizeof r, f);
    FILE *h = fopen(r, "rb");
    if (!h) return NULL;
    fseek(h, 0, SEEK_END);
    long t = ftell(h);
    rewind(h);
    char *b = t >= 0 ? malloc(t + 1) : NULL;
    if (b) { t = fread(b, 1, t, h); b[t] = 0; if (n) *n = t; }
    fclose(h);
    return b;
}
// Escribe en .tmp, y solo cuando esta entero ocupa el sitio del bueno. El anterior queda en .bak.
static bool escribir(const char *f, const char *s, size_t n) {
    char r[200], t[208], k[208];
    ruta(r, sizeof r, f);
    snprintf(t, sizeof t, "%s.tmp", r);
    snprintf(k, sizeof k, "%s.bak", r);
    FILE *h = fopen(t, "wb");
    if (!h) return false;
    bool ok = fwrite(s, 1, n, h) == n;
    if (fclose(h)) ok = false;
    if (!ok) return false;
    remove(k);
    rename(r, k);
    if (rename(t, r)) { rename(k, r); return false; }
    return true;
}
static cJSON *leer_json(const char *f) {                    // si el bueno falta o esta roto, el .tmp o el .bak
    static const char *EXT[] = {"", ".tmp", ".bak"};
    for (int i = 0; i < 3; i++) {
        char r[64];
        snprintf(r, sizeof r, "%s%s", f, EXT[i]);
        char *b = leer(r, NULL);
        cJSON *j = b ? cJSON_Parse(b) : NULL;
        free(b);
        if (j) return j;
    }
    return NULL;
}

// ---------- nombres de ejercicio ----------
int nombre_de(const char *s, bool crear) {
    for (int i = 0; i < n_nombres; i++) if (!strcmp(nombres[i], s)) return i;
    if (!crear) return -1;
    CRECE(nombres, n_nombres, cap_nombres);
    snprintf(nombres[n_nombres], sizeof nombres[0], "%s", s);
    return n_nombres++;
}
const char *nombre(int i) { return i >= 0 && i < n_nombres ? nombres[i] : ""; }

static int comparar(const void *a, const void *b) {
    const Serie *x = a, *y = b;
    return x->dia != y->dia ? x->dia - y->dia : x->ej != y->ej ? x->ej - y->ej : x->serie - y->serie;
}
static void meter_serie(int dia, int ses, int ej, int serie, float kg, int reps, int rir, const char *nota) {
    CRECE(series, n_series, cap_series);
    char *c = nota && nota[0] ? malloc(strlen(nota) + 1) : NULL;
    if (c) strcpy(c, nota);
    series[n_series++] = (Serie){.dia = dia, .ses = ses, .ej = ej, .serie = serie, .reps = reps, .rir = rir, .kg = kg, .nota = c};
}
static void quitar_series(int dia, int ej) {
    int j = 0;
    for (int i = 0; i < n_series; i++) {
        if (series[i].dia == dia && series[i].ej == ej) free(series[i].nota);
        else series[j++] = series[i];
    }
    n_series = j;
}

// ---------- lo pendiente, encima de lo bajado ----------
static void aplicar(const cJSON *it) {
    const char *t = txt(hijo(it, "type"));
    const cJSON *x;
    if (!strcmp(t, "ex")) {
        int d = dia_de(txt(hijo(it, "date"))), ej = nombre_de(txt(hijo(it, "ejercicio")), true), ses = nombre_de(txt(hijo(it, "sesion")), true), i = 0;
        quitar_series(d, ej);
        cJSON_ArrayForEach(x, hijo(it, "series")) {
            const cJSON *r = hijo(x, "rir");
            meter_serie(d, ses, ej, hijo(x, "serie")->valueint, (float)hijo(x, "peso")->valuedouble, hijo(x, "reps")->valueint,
                        cJSON_IsNumber(r) ? r->valueint : -1, i++ ? "" : txt(hijo(it, "notas")));
        }
    } else if (!strcmp(t, "daily")) {
        Dia *d = dia_diario(dia_de(txt(hijo(it, "date"))));
        for (int c = 0; c < D_TOTAL; c++) if ((x = hijo(it, CAMPO_ID[c]))) valor(x, d->v[c], sizeof d->v[c]);
    } else if (!strcmp(t, "weekly")) {
        Semana *s = semana(hijo(it, "semana") ? hijo(it, "semana")->valueint : 0);
        if (!s) return;
        if ((x = hijo(it, "fotos"))) snprintf(s->fotos, sizeof s->fotos, "%s", txt(x));
        if ((x = hijo(it, "reporte"))) snprintf(s->reporte, sizeof s->reporte, "%s", txt(x));
        for (int i = 0; i < 3; i++) if ((x = cJSON_GetArrayItem(hijo(it, "textos"), i))) snprintf(s->texto[i], sizeof s->texto[i], "%s", txt(x));
    }
}

static const char *TEMA[3] = {"Dieta:", "Entreno:", "Recuperación:"};
static void partir_sensaciones(const char *s, Semana *w) {
    const char *p[4];
    for (int i = 0; i < 3; i++) p[i] = strstr(s, TEMA[i]);
    if (!p[0] && !p[1] && !p[2]) { snprintf(w->texto[0], sizeof w->texto[0], "%s", s); return; }
    for (int i = 0; i < 3; i++) if (p[i]) {
        const char *a = p[i] + strlen(TEMA[i]), *b = s + strlen(s);
        for (int k = 0; k < 3; k++) if (p[k] && p[k] > p[i] && p[k] < b) b = p[k];
        while (*a == ' ') a++;
        while (b > a && (b[-1] == '\n' || b[-1] == ' ' || b[-1] == '\r')) b--;
        snprintf(w->texto[i], sizeof w->texto[i], "%.*s", (int)(b - a), a);
    }
}

static void vaciar(void) {
    for (int i = 0; i < n_series; i++) free(series[i].nota);
    n_plan = n_series = n_dias = n_semanas = n_sesiones = 0;
}
static void montar(const cJSON *d) {
    const cJSON *x, *y;
    vaciar();
    free(plan);
    plan = calloc(cJSON_GetArraySize(hijo(d, "plan")) + 1, sizeof *plan);
    cJSON_ArrayForEach(x, hijo(d, "plan")) {
        Ejer *e = &plan[n_plan++];
        snprintf(e->ses, sizeof e->ses, "%s", txt(hijo(x, "ses")));
        snprintf(e->ej, sizeof e->ej, "%s", txt(hijo(x, "ej")));
        snprintf(e->det, sizeof e->det, "%s", txt(hijo(x, "det")));
        snprintf(e->notas, sizeof e->notas, "%s", txt(hijo(x, "notas")));
        e->n = cJSON_IsNumber(hijo(x, "n")) ? hijo(x, "n")->valueint : n_plan;
        e->series = cJSON_IsNumber(hijo(x, "series")) ? hijo(x, "series")->valueint : 0;
        if (e->series < 1) e->series = 1;
        if (e->series > 8) e->series = 8;
        e->prime = cJSON_IsTrue(hijo(x, "prime"));
        cJSON_ArrayForEach(y, hijo(x, "reps")) if (e->nreps < 5) snprintf(e->reps[e->nreps++], sizeof e->reps[0], "%s", txt(y));
        int k = 0;
        while (k < n_sesiones && strcmp(sesiones[k], e->ses)) k++;
        if (k == n_sesiones && k < 8) snprintf(sesiones[n_sesiones++], sizeof sesiones[0], "%s", e->ses);
    }
    cJSON_ArrayForEach(x, hijo(d, "historial")) {           // [fecha, sesion, ejercicio, serie, kg, reps, rir, nota]
        const cJSON *c[8];
        for (int i = 0; i < 8; i++) c[i] = NULL;
        int i = 0;
        cJSON_ArrayForEach(y, x) if (i < 8) c[i++] = y;
        if (i < 6 || !cJSON_IsNumber(c[4]) || !cJSON_IsNumber(c[5])) continue;
        meter_serie(dia_de(txt(c[0])), nombre_de(txt(c[1]), true), nombre_de(txt(c[2]), true), c[3]->valueint, (float)c[4]->valuedouble,
                    c[5]->valueint, cJSON_IsNumber(c[6]) ? c[6]->valueint : -1, txt(c[7]));
    }
    cJSON_ArrayForEach(x, hijo(d, "diario")) {
        CRECE(dias, n_dias, cap_dias);
        Dia *e = &dias[n_dias++];
        memset(e, 0, sizeof *e);
        e->dia = dia_de(txt(hijo(x, "fecha")));
        e->semana = cJSON_IsNumber(hijo(x, "semana")) ? hijo(x, "semana")->valueint : 0;
        for (int i = 0; i < D_TOTAL; i++) valor(hijo(x, CAMPO_ID[i]), e->v[i], sizeof e->v[i]);
    }
    cJSON_ArrayForEach(x, hijo(d, "semanas")) {
        CRECE(semanas, n_semanas, cap_semanas);
        Semana *s = &semanas[n_semanas++];
        memset(s, 0, sizeof *s);
        s->semana = hijo(x, "semana") ? hijo(x, "semana")->valueint : 0;
        s->del = dia_de(txt(hijo(x, "del")));
        snprintf(s->fotos, sizeof s->fotos, "%s", txt(hijo(x, "fotos")));
        snprintf(s->reporte, sizeof s->reporte, "%s", txt(hijo(x, "reporte")));
        snprintf(s->ajustes, sizeof s->ajustes, "%s", txt(hijo(x, "ajustes")));
        partir_sensaciones(txt(hijo(x, "sensaciones")), s);
    }
    dia_inicio = dia_de(txt(hijo(d, "inicio")));
    bajado_dia = dia_de(txt(hijo(d, "ahora")));
    cJSON_ArrayForEach(x, cola) aplicar(x);
    if (n_series) qsort(series, n_series, sizeof *series, comparar);
}

bool datos_cargar(void) {
    if (!cola) {
        cola = leer_json("pendiente.json");
        if (cola && !cJSON_IsArray(cola)) { cJSON_Delete(cola); cola = NULL; }
        if (!cola) {
            char a[200], b[200];                            // ilegible: se aparta, no se pisa
            ruta(a, sizeof a, "pendiente.json"); ruta(b, sizeof b, "pendiente_roto.json");
            rename(a, b);
            cola = cJSON_CreateArray();
        }
        cJSON *j = leer_json("ajustes.json");
        const cJSON *v;
        if ((v = hijo(j, "musica")) && cJSON_IsNumber(v)) aj.musica = v->valueint & 3;
        if ((v = hijo(j, "efectos")) && cJSON_IsNumber(v)) aj.efectos = v->valueint != 0;
        if ((v = hijo(j, "descanso")) && cJSON_IsNumber(v) && v->valueint >= 30 && v->valueint <= 600) aj.descanso = v->valueint;
        cJSON_Delete(j);
        j = leer_json("config.json");
        snprintf(coach, sizeof coach, "%s", txt(hijo(j, "coach")));
        cJSON_Delete(j);
        pines = leer_json("pines.json");
        if (!cJSON_IsObject(pines)) { cJSON_Delete(pines); pines = cJSON_CreateObject(); }
    }
    cJSON *d = leer_json("datos.json");
    montar(d);
    cJSON_Delete(d);
    return n_plan > 0;
}
bool datos_guardar(const char *json, size_t n) {
    cJSON *d = cJSON_Parse(json);
    if (!d || !cJSON_IsArray(hijo(d, "plan")) || !cJSON_GetArraySize(hijo(d, "plan")) || !cJSON_IsArray(hijo(d, "historial"))) { cJSON_Delete(d); return false; }
    if (!escribir("datos.json", json, n)) { cJSON_Delete(d); return false; }
    for (int i = cJSON_GetArraySize(cola) - 1; i >= 0; i--) if (cJSON_IsTrue(hijo(cJSON_GetArrayItem(cola, i), "subido"))) cJSON_DeleteItemFromArray(cola, i);
    cola_guardar();
    montar(d);
    cJSON_Delete(d);
    return true;
}

// ---------- cola ----------
int pendientes(void) {
    int n = 0;
    const cJSON *x;
    cJSON_ArrayForEach(x, cola) if (!cJSON_IsTrue(hijo(x, "subido"))) n++;
    return n;
}
bool cola_guardar(void) {
    char *s = cJSON_PrintUnformatted(cola);
    bool ok = s && escribir("pendiente.json", s, strlen(s));
    cJSON_free(s);
    return ok;
}
static cJSON *en_cola(const char *clave, const char *tipo) {        // la que haya con esa clave, o una nueva; y sube de version
    cJSON *x;
    cJSON_ArrayForEach(x, cola) if (!strcmp(txt(hijo(x, "clave")), clave)) {
        cJSON_SetNumberValue(cJSON_GetObjectItemCaseSensitive(x, "ver"), hijo(x, "ver")->valueint + 1);
        cJSON_DeleteItemFromObject(x, "subido");
        cJSON_DeleteItemFromObject(x, "error");
        return x;
    }
    x = cJSON_CreateObject();
    cJSON_AddStringToObject(x, "clave", clave);
    cJSON_AddNumberToObject(x, "ver", 1);
    cJSON_AddStringToObject(x, "type", tipo);
    cJSON_AddItemToArray(cola, x);
    return x;
}
static void poner(cJSON *o, const char *k, cJSON *v) { cJSON_DeleteItemFromObject(o, k); cJSON_AddItemToObject(o, k, v); }
void cola_acuse(const cJSON *res) {
    const cJSON *r;
    cJSON *x;
    cJSON_ArrayForEach(r, res) cJSON_ArrayForEach(x, cola) {
        char id[160];
        snprintf(id, sizeof id, "%s#%d", txt(hijo(x, "clave")), hijo(x, "ver")->valueint);
        if (strcmp(id, txt(hijo(r, "id")))) continue;
        if (cJSON_IsTrue(hijo(r, "ok"))) { poner(x, "subido", cJSON_CreateTrue()); cJSON_DeleteItemFromObject(x, "error"); }
        else poner(x, "error", cJSON_CreateString(txt(hijo(r, "error"))));
    }
    cola_guardar();
}
void cola_descartar(int i) {
    cJSON_DeleteItemFromArray(cola, i);
    cola_guardar();
    datos_cargar();
}
void cola_nombre(const cJSON *it, char *a, size_t n, char *b, size_t m) {
    const char *t = txt(hijo(it, "type"));
    char f[16];
    fecha_corta(dia_de(txt(hijo(it, "date"))), f, sizeof f);
    if (!strcmp(t, "ex")) {
        int k = cJSON_GetArraySize(hijo(it, "series"));
        snprintf(a, n, "%s", txt(hijo(it, "ejercicio")));
        snprintf(b, m, "%s · %d serie%s", f, k, k == 1 ? "" : "s");
    } else if (!strcmp(t, "daily")) {
        snprintf(a, n, "Diario %s", f);
        size_t j = 0;
        int k = 0;
        b[0] = 0;
        for (int c = 0; c < D_TOTAL; c++) if (hijo(it, CAMPO_ID[c]) && ++k <= 3) j += snprintf(b + j, j < m ? m - j : 0, "%s%s", k > 1 ? ", " : "", CAMPO[c]);
        if (k > 3 && j < m) snprintf(b + j, m - j, " y %d más", k - 3);
    } else { snprintf(a, n, "Revisión semanal"); snprintf(b, m, "Semana %d", hijo(it, "semana") ? hijo(it, "semana")->valueint : 0); }
}

// ---------- entreno ----------
int ultimo_dia_sesion(const char *ses, int antes) {
    int s = nombre_de(ses, false), m = 0;
    for (int i = 0; i < n_series; i++) if (series[i].ses == s && series[i].dia < antes && series[i].dia > m) m = series[i].dia;
    return m;
}
int sesion_sugerida(int dia) {
    int m = 0, u = -1;
    for (int i = 0; i < n_sesiones; i++) {
        int d = ultimo_dia_sesion(sesiones[i], dia + 1);
        if (d > m) { m = d; u = i; }
    }
    if (u < 0) return 0;
    return m == dia ? u : (u + 1) % n_sesiones;
}
int ejer_de_sesion(int ses, const Ejer **v, int max) {
    int n = 0;
    for (int i = 0; i < n_plan && n < max; i++) if (ses >= 0 && ses < n_sesiones && !strcmp(plan[i].ses, sesiones[ses])) v[n++] = &plan[i];
    return n;
}
int series_de(int dia, const char *ej, Serie *v, int max) {
    int e = nombre_de(ej, false), n = 0;
    for (int i = 0; i < n_series && n < max; i++) if (series[i].dia == dia && series[i].ej == e) v[n++] = series[i];
    return n;
}
int ultima_vez(const char *ej, int antes, Serie *v, int max) {
    int e = nombre_de(ej, false), m = 0;
    for (int i = 0; i < n_series; i++) if (series[i].ej == e && series[i].dia < antes && series[i].dia > m) m = series[i].dia;
    return m ? series_de(m, ej, v, max) : 0;
}
float rm1(float kg, int reps) { return roundf(kg * (1 + reps / 30.0f) * 10) / 10; }
float mejor_rm(const char *ej, int antes) {
    int e = nombre_de(ej, false);
    float m = 0;
    for (int i = 0; i < n_series; i++) if (series[i].ej == e && series[i].dia < antes) m = fmaxf(m, rm1(series[i].kg, series[i].reps));
    return m;
}
static void apuntar_log(int dia, const char *ses, const char *ej, const Serie *v, int n) {     // nunca se borra: la ultima red
    char r[200], f[11];
    ruta(r, sizeof r, "historial_consola.csv");
    FILE *h = fopen(r, "ab");
    if (!h) return;
    iso_de(dia, f);
    for (int i = 0; i < n; i++) fprintf(h, "%ld;%s;%s;%s;%d;%.2f;%d;%d\n", (long)time(NULL), f, ses, ej, i + 1, v[i].kg, v[i].reps, v[i].rir);
    fclose(h);
}
void guardar_series(int dia, const char *ses, const char *ej, Serie *v, int n, const char *nota) {
    char clave[140], f[11];
    if (n < 1) return;
    iso_de(dia, f);
    snprintf(clave, sizeof clave, "ex|%s|%s", f, ej);
    cJSON *x = en_cola(clave, "ex"), *a = cJSON_CreateArray();
    for (int i = 0; i < n; i++) {
        cJSON *s = cJSON_CreateObject();
        cJSON_AddNumberToObject(s, "serie", i + 1);
        cJSON_AddNumberToObject(s, "peso", roundf(v[i].kg * 100) / 100.0);
        cJSON_AddNumberToObject(s, "reps", v[i].reps);
        if (v[i].rir >= 0) cJSON_AddNumberToObject(s, "rir", v[i].rir); else cJSON_AddNullToObject(s, "rir");
        cJSON_AddItemToArray(a, s);
    }
    poner(x, "date", cJSON_CreateString(f));
    poner(x, "sesion", cJSON_CreateString(ses));
    poner(x, "ejercicio", cJSON_CreateString(ej));
    poner(x, "notas", cJSON_CreateString(nota ? nota : ""));
    poner(x, "series", a);
    cola_guardar();
    aplicar(x);
    qsort(series, n_series, sizeof *series, comparar);
    apuntar_log(dia, ses, ej, v, n);
}
float volumen(int dia, const char *ses, int *n) {
    int s = nombre_de(ses, false), k = 0;
    float v = 0;
    for (int i = 0; i < n_series; i++) if (series[i].dia == dia && series[i].ses == s) { v += series[i].kg * series[i].reps; k++; }
    if (n) *n = k;
    return v;
}
int historia(const char *ej, Punto *v, int max) {
    int e = nombre_de(ej, false), n = 0;
    for (int i = 0; i < n_series; i++) if (series[i].ej == e) {
        const Serie *s = &series[i];
        if (!n || v[n - 1].dia != s->dia) {
            if (n == max) { memmove(v, v + 1, sizeof *v * (max - 1)); n--; }
            v[n++] = (Punto){.dia = s->dia};
        }
        Punto *p = &v[n - 1];
        p->rm = fmaxf(p->rm, rm1(s->kg, s->reps));
        if (s->kg > p->kg) { p->kg = s->kg; p->reps = s->reps; }
        p->vol += s->kg * s->reps;
    }
    return n;
}

// ---------- diario ----------
Dia *dia_diario(int z) {
    for (int i = 0; i < n_dias; i++) if (dias[i].dia == z) return &dias[i];
    CRECE(dias, n_dias, cap_dias);
    memset(&dias[n_dias], 0, sizeof *dias);
    dias[n_dias].dia = z;
    dias[n_dias].semana = semana_de(z);
    return &dias[n_dias++];
}
bool campo_sobra(const Dia *d, Campo c) { return (c == D_ENTRENO || c == D_SENS_E) && !strcmp(d->v[D_TIPO], "Descanso"); }
int campos_hechos(const Dia *d, int *total) {
    int n = 0, t = 0;
    for (int c = 0; c < D_TOTAL; c++) if (c != D_NOTAS && !campo_sobra(d, c)) { t++; if (d->v[c][0]) n++; }
    if (total) *total = t;
    return n;
}
void guardar_campo(int z, Campo c, const char *v) {
    char clave[40], f[11];
    iso_de(z, f);
    snprintf(clave, sizeof clave, "daily|%s", f);
    cJSON *x = en_cola(clave, "daily");
    poner(x, "date", cJSON_CreateString(f));
    float n = num(v);
    bool numero = c != D_NOTAS && n != NADA_F;
    poner(x, CAMPO_ID[c], numero ? cJSON_CreateNumber(roundf(n * 100) / 100.0) : cJSON_CreateString(v));
    // La hoja mira el tipo para saber que hacer con el entreno, asi que van juntos
    const Dia *d = dia_diario(z);
    if ((c == D_ENTRENO || c == D_SENS_E) && !hijo(x, "tipo") && d->v[D_TIPO][0]) poner(x, "tipo", cJSON_CreateString(d->v[D_TIPO]));
    if (c == D_TIPO) {
        if (!strcmp(v, "Descanso")) { poner(x, "entreno", cJSON_CreateString("Descanso")); poner(x, "sensEntreno", cJSON_CreateString("")); }
        else if (!strcmp(d->v[D_ENTRENO], "Descanso")) poner(x, "entreno", cJSON_CreateString(""));
    }
    cola_guardar();
    aplicar(x);
}

// ---------- semana ----------
Semana *semana(int n) {
    if (n < 1) return NULL;
    for (int i = 0; i < n_semanas; i++) if (semanas[i].semana == n) return &semanas[i];
    return NULL;
}
static void sensaciones(const Semana *s, char *b, size_t n) {
    snprintf(b, n, "Dieta: %s\nEntreno: %s\nRecuperación: %s", s->texto[0], s->texto[1], s->texto[2]);
}
void guardar_semana(int n) {
    Semana *s = semana(n);
    if (!s) return;
    char clave[24], b[700];
    snprintf(clave, sizeof clave, "weekly|%d", n);
    cJSON *x = en_cola(clave, "weekly"), *t = cJSON_CreateArray();
    poner(x, "semana", cJSON_CreateNumber(n));
    if (s->fotos[0]) poner(x, "fotos", cJSON_CreateString(s->fotos));
    if (s->reporte[0]) poner(x, "reporte", cJSON_CreateString(s->reporte));
    for (int i = 0; i < 3; i++) cJSON_AddItemToArray(t, cJSON_CreateString(s->texto[i]));
    poner(x, "textos", t);
    if (s->texto[0][0] || s->texto[1][0] || s->texto[2][0]) { sensaciones(s, b, sizeof b); poner(x, "sensaciones", cJSON_CreateString(b)); }
    cola_guardar();
    // el reporte listo para mandar, en la SD
    static char rep[2400];
    char f[40];
    reporte_coach(n, rep, sizeof rep);
    snprintf(f, sizeof f, "reporte_semana_%d.txt", n);
    escribir(f, rep, strlen(rep));
}
static float media(const float *v, int n) {
    float s = 0;
    int k = 0;
    for (int i = 0; i < n; i++) if (v[i] != NADA_F) { s += v[i]; k++; }
    return k ? s / k : NADA_F;
}
static int lunes_de(int n) { const Semana *s = semana(n); return s && s->del ? s->del : dia_inicio + 7 * (n - 1); }
static float peso_semana(int n, float *p) {
    int a = lunes_de(n);
    for (int i = 0; i < 7; i++) p[i] = NADA_F;
    for (int i = 0; i < n_dias; i++) if (dias[i].dia >= a && dias[i].dia < a + 7) { float v = num(dias[i].v[D_PESO]); p[dias[i].dia - a] = v > 0 ? v : NADA_F; }
    return media(p, 7);
}
void media_semana(int n, Media *m) {
    memset(m, 0, sizeof *m);
    int a = lunes_de(n);
    float v[5][7], ant[7];
    for (int k = 0; k < 5; k++) for (int i = 0; i < 7; i++) v[k][i] = NADA_F;
    static const Campo C[5] = {D_PASOS, D_AGUA, D_SENS_E, D_SENS_D, D_RECUP};
    for (int i = 0; i < n_dias; i++) {
        const Dia *d = &dias[i];
        int q = d->dia - a;
        if (q < 0 || q > 6) continue;
        for (int k = 0; k < 5; k++) v[k][q] = num(d->v[C[k]]);
        if (v[0][q] >= 12000) m->d12++;
        if (!strcmp(d->v[D_TIPO], "Entreno")) m->entrenos++;
        if (!strcmp(d->v[D_CARDIO], "Sí")) m->cardio++;
        if (!strcmp(d->v[D_LIBRE], "Sí")) m->libres++;
    }
    m->peso = peso_semana(n, m->pesos);
    float p = n > 1 ? peso_semana(n - 1, ant) : NADA_F;
    m->delta = m->peso != NADA_F && p != NADA_F ? m->peso - p : NADA_F;
    m->pasos = media(v[0], 7); m->agua = media(v[1], 7); m->sens_e = media(v[2], 7); m->sens_d = media(v[3], 7); m->recup = media(v[4], 7);
    for (int i = 0; i < n_series; i++) if (series[i].dia >= a && series[i].dia < a + 7) { m->vol += series[i].kg * series[i].reps; m->series++; }
}
static const char *uno(float v, char *b) { if (v == NADA_F) strcpy(b, "-"); else fmt(roundf(v * 10) / 10, b); return b; }
void reporte_coach(int n, char *b, size_t t) {
    Media m;
    char x[24], y[24], z[24], s[700];
    media_semana(n, &m);
    const Semana *w = semana(n);
    size_t j = snprintf(b, t, "Buenas%s%s, reporte de la semana %d.\n\nPeso medio: %s kg", coach[0] ? " " : "", coach, n, uno(m.peso, x));
    if (m.delta != NADA_F && j < t) j += snprintf(b + j, t - j, " (%s%s vs semana anterior)", m.delta >= 0 ? "+" : "", uno(m.delta, x));
    if (j < t) j += snprintf(b + j, t - j, ".\nPasos de media: %s. Días de 12k o más: %d.\nEntrenos: %d. Cardio: %d días.\nAgua media: %s L.\n",
                             m.pasos == NADA_F ? "-" : miles(m.pasos, x), m.d12, m.entrenos, m.cardio, uno(m.agua, y));
    if (j < t) j += snprintf(b + j, t - j, "Del 1 al 5: entreno %s, dieta %s, recuperación %s.\nComidas libres: %d.\n", uno(m.sens_e, x), uno(m.sens_d, y), uno(m.recup, z), m.libres);
    if (w && w->fotos[0] && j < t) j += snprintf(b + j, t - j, "Fotos: %s.\n", !strcmp(w->fotos, "Sí") ? "hechas" : "pendientes");
    if (w && (w->texto[0][0] || w->texto[1][0] || w->texto[2][0]) && j < t) { sensaciones(w, s, sizeof s); snprintf(b + j, t - j, "\n%s\n", s); }
}

// ---------- ajustes, discos y Prime ----------
void ajustes_guardar(void) {
    char b[100];
    snprintf(b, sizeof b, "{\"musica\":%d,\"efectos\":%d,\"descanso\":%d}\n", aj.musica, aj.efectos, aj.descanso);
    escribir("ajustes.json", b, strlen(b));
}
int discos(float kg, float *v, int max) {
    static const float D[] = {20, 10, 5, 2.5f, 1.25f};
    int n = 0;
    for (int i = 0; i < 5; i++) while (kg >= D[i] - 0.01f && n < max) { v[n++] = D[i]; kg -= D[i]; }
    return n;
}
// El mismo reparto que el movil y la Raspberry: S1 75/25, S2 50/50, S3 25/75 entre centro (pin 1) y arriba (pin 3)
void prime_reparto(const char *ej, int serie, float total, float p[3]) {
    static const int P[3][2] = {{75, 25}, {50, 50}, {25, 75}}, B[3][2] = {{10, 90}, {0, 100}, {0, 100}};
    int k = serie < 3 ? serie - 1 : 2, u = (int)floorf(total / 2.5f + 0.5f), mid;
    const int *r = !strcmp(ej, "Remo bajo") ? B[k] : P[k];
    p[0] = p[1] = p[2] = 0;
    if (u < 1) return;
    if (!r[0]) mid = 0;
    else if (u == 1) mid = 1;
    else {
        int x = u * r[0], lo = x / 100, resto = x % 100;
        mid = resto < 50 ? lo : resto > 50 ? lo + 1 : r[0] >= 50 ? lo + 1 : lo;
        if (resto == 0) mid = lo;
        if (mid < 1) mid = 1;
        if (mid > u - 1) mid = u - 1;
    }
    p[0] = mid * 2.5f;
    p[2] = (u - mid) * 2.5f;
}
bool pines_leer(const char *ej, int serie, float total, float p[3]) {
    char k[100];
    snprintf(k, sizeof k, "%s#%d", ej, serie);
    const cJSON *a = hijo(pines, k);
    if (cJSON_GetArraySize(a) != 3) return false;
    for (int i = 0; i < 3; i++) p[i] = (float)cJSON_GetArrayItem(a, i)->valuedouble;
    return fabsf(p[0] + p[1] + p[2] - total) < 0.01f;
}
void pines_guardar(const char *ej, int serie, const float p[3]) {
    char k[100];
    snprintf(k, sizeof k, "%s#%d", ej, serie);
    if (p) poner(pines, k, cJSON_CreateFloatArray(p, 3)); else cJSON_DeleteItemFromObject(pines, k);
    char *s = cJSON_PrintUnformatted(pines);
    if (s) escribir("pines.json", s, strlen(s));
    cJSON_free(s);
}
