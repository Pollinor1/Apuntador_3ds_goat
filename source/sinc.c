#include "sinc.h"
#include <curl/curl.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "datos.h"
#include "hoja.h"
#ifdef __3DS__
#include <3ds.h>
static Thread hilo;
#else
#define __dmb() ((void)0)
static bool hilo;
#endif
#define LOTE 4

Sinc sinc;
bool red_lista;
static cJSON *envio, *acuses;               // copia de lo que se sube: la cola es de la pantalla
static Respuesta bajado;
static FILE *reg;

static bool latido(void) { return !sinc.cancelar; }
static void apunta(const char *q, const char *d) { if (reg) { fprintf(reg, "%s: %s\n", q, d); fflush(reg); } }

static bool falla(const char *error, const char *ayuda) {
    snprintf(sinc.error, sizeof sinc.error, "%s", error);
    snprintf(sinc.ayuda, sizeof sinc.ayuda, "%s", ayuda);
    apunta("FALLO", error);
    return false;
}
static bool falla_red(const EstadoRed *e) {
    apunta("detalle", e->error);
    switch (e->curl) {
        case CURLE_COULDNT_RESOLVE_HOST: return falla("No hay internet", "Revisa el WiFi de la consola.");
        case CURLE_COULDNT_CONNECT:
        case CURLE_RECV_ERROR:
        case CURLE_SEND_ERROR:
        case CURLE_OPERATION_TIMEDOUT: return falla("Se ha cortado la conexión", "Acércate al router y repite.");
        case CURLE_PEER_FAILED_VERIFICATION: return falla("Google no se fía de la fecha", "Pon bien la fecha y la hora de la consola.");
        case CURLE_ABORTED_BY_CALLBACK: return falla("Cancelado", "Lo que falta sigue guardado en la SD.");
        case 0: return falla(e->error, strstr(e->error, "Clave") ? "Revisa la clave en config.json." : "Repite en un minuto.");
        default: return falla("No he podido conectar", "El detalle está en registro.txt.");
    }
}

static bool correr(void) {
    static Config c;
    EstadoRed e;
    char err[64], r[200];
    sinc.fase = SC_CONECTANDO;
    snprintf(r, sizeof r, "%s/config.json", dir_app);
    if (!config_leer(r, &c, err, sizeof err)) return falla(err, "Va en la SD, en 3ds/apuntador/.");
    time_t t = time(NULL);
    if (localtime(&t)->tm_year + 1900 < 2026) return falla("La fecha de la consola está mal", "Ponla bien en Configuración.");
#ifdef __3DS__
    u32 w = 0;
    if (R_FAILED(ACU_GetWifiStatus(&w)) || !w || !red_lista) return falla("Sin WiFi", "Lo apuntado sigue guardado en la SD.");
#endif
    int n = cJSON_GetArraySize(envio);
    while (sinc.hechos < n) {
        sinc.fase = SC_SUBIENDO;
        cJSON *lote = cJSON_CreateArray();
        for (int i = 0; i < LOTE && sinc.hechos + i < n; i++) cJSON_AddItemReferenceToArray(lote, cJSON_GetArrayItem(envio, sinc.hechos + i));
        int k = cJSON_GetArraySize(lote);
        cJSON *j = hoja_pedir(&c, "push", lote, &e, latido, NULL);
        cJSON_Delete(lote);
        if (!j) return falla_red(&e);
        cJSON *res = cJSON_DetachItemFromObjectCaseSensitive(j, "results"), *x;
        while ((x = cJSON_DetachItemFromArray(res, 0))) cJSON_AddItemToArray(acuses, x);
        cJSON_Delete(res);
        cJSON_Delete(j);
        sinc.hechos += k;
        apunta("subido", "lote");
    }
    sinc.fase = SC_BAJANDO;
    cJSON *j = hoja_pedir(&c, "pull", NULL, &e, latido, &bajado);
    if (!j) return falla_red(&e);
    cJSON_Delete(j);
    apunta("bajado", "todo");
    return true;
}
static bool salio;
static void trabajo(void *x) {
    (void)x;
    char r[200];
    snprintf(r, sizeof r, "%s/registro.txt", dir_app);
    reg = fopen(r, "w");
    salio = correr();
    if (reg) { fprintf(reg, "%s\n", salio ? "BIEN" : "NO HA SALIDO"); fclose(reg); reg = NULL; }
    __dmb();
    sinc.acabado = true;
}

bool sinc_en_marcha(void) { return hilo; }
void sinc_lanzar(void) {
    if (hilo) return;
    memset(&sinc, 0, sizeof sinc);
    memset(&bajado, 0, sizeof bajado);
    envio = cJSON_CreateArray();
    acuses = cJSON_CreateArray();
    const cJSON *x;
    cJSON_ArrayForEach(x, cola) if (!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(x, "subido"))) {
        cJSON *y = cJSON_Duplicate(x, true);
        char id[160];
        snprintf(id, sizeof id, "%s#%d", cJSON_GetObjectItemCaseSensitive(y, "clave")->valuestring, cJSON_GetObjectItemCaseSensitive(y, "ver")->valueint);
        cJSON_AddStringToObject(y, "id", id);
        cJSON_AddItemToArray(envio, y);
    }
    sinc.total = cJSON_GetArraySize(envio);
    sinc.fase = SC_CONECTANDO;
#ifdef __3DS__
    hilo = threadCreate(trabajo, NULL, 256 * 1024, 0x3A, -2, false);        // pila grande para el cifrado
    if (!hilo) { falla("Sin memoria", "Reinicia la consola y repite."); sinc.fase = SC_FALLO; }
#else
    hilo = true;
    trabajo(NULL);
#endif
}
bool sinc_recoger(void) {
    if (!hilo || !sinc.acabado) return false;
#ifdef __3DS__
    threadJoin(hilo, U64_MAX);
    threadFree(hilo);
    hilo = NULL;
#else
    hilo = false;
#endif
    const cJSON *a;
    cJSON_ArrayForEach(a, acuses) if (cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(a, "ok"))) sinc.subidos++; else sinc.con_error++;
    cola_acuse(acuses);
    if (salio && !datos_guardar(bajado.datos, bajado.n)) salio = falla("No puedo guardar lo bajado", "Mira si la SD está llena.");
    red_liberar(&bajado);
    cJSON_Delete(envio);
    cJSON_Delete(acuses);
    envio = acuses = NULL;
    sinc.fase = salio ? SC_BIEN : SC_FALLO;
    return true;
}
