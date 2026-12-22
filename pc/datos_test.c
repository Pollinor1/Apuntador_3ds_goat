// Prueba de extremo a extremo contra tests/gas_server.js (el Code.gs de verdad sobre hojas de mentira).
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <curl/curl.h>
#include "../include/datos.h"
#include "../include/sinc.h"
extern int hoy_pc;
static void sube(void) { sinc_lanzar(); assert(sinc_recoger()); if (sinc.fase != SC_BIEN) printf("%s / %s\n", sinc.error, sinc.ayuda); }
int main(int c, char **v) {
    curl_global_init(CURL_GLOBAL_ALL);
    snprintf(dir_app, sizeof dir_app, "%s", v[1]); (void)c;
    hoy_pc = dia_de("2026-12-23");
    char b[32], iso[11];
    iso_de(hoy_pc, iso); assert(!strcmp(iso, "2026-12-23")); assert(dia_semana(hoy_pc) == 2);
    iso_de(dia_de("2028-02-29"), iso); assert(!strcmp(iso, "2028-02-29"));
    assert(num("83,6") == 83.6f && num("12.310,5") == 12310.5f && num("Sí") == NADA_F && num("") == NADA_F);
    assert(!strcmp(fmt(82.5f, b), "82,5") && !strcmp(fmt(1.25f, b), "1,25") && !strcmp(fmt(100, b), "100") && !strcmp(miles(12310, b), "12.310"));
    // reparto Prime: comparado con prime.py
    float p[3]; FILE *f = fopen(v[2], "r"); int s, k = 0; float t, m, a; char e[40];
    while (fscanf(f, "%39[^;];%d;%f;%f;%f\n", e, &s, &t, &m, &a) == 5) { prime_reparto(e, s, t, p); if (p[0] != m || p[2] != a) { printf("%s %d %g: %g/%g esperaba %g/%g\n", e, s, t, p[0], p[2], m, a); return 1; } k++; }
    printf("prime: %d casos iguales a prime.py\n", k);
    assert(!datos_cargar());
    sube(); assert(sinc.fase == SC_BIEN && n_plan > 30 && n_sesiones == 5);
    printf("plan %d, series %d, dias %d, semanas %d\n", n_plan, n_series, n_dias, n_semanas);
    Serie x[8]; assert(ultima_vez("Press inclinado (multipower)", hoy_pc, x, 8) == 2 && x[0].kg == 60 && x[1].reps == 11);
    assert(sesion_sugerida(hoy_pc) == 1);
    // apuntar: primero una serie, luego dos; una sola entrada en la cola
    Serie y[2] = {{.kg = 62.5f, .reps = 9, .rir = 1}, {.kg = 52.5f, .reps = 10, .rir = -1}};
    guardar_series(hoy_pc, "EMPUJES", "Press inclinado (multipower)", y, 1, "");
    guardar_series(hoy_pc, "EMPUJES", "Press inclinado (multipower)", y, 2, "ojo codo");
    assert(pendientes() == 1 && series_de(hoy_pc, "Press inclinado (multipower)", x, 8) == 2 && sesion_sugerida(hoy_pc) == 0);
    // diario a trozos
    guardar_campo(hoy_pc, D_PESO, "81,9"); guardar_campo(hoy_pc, D_TIPO, "Entreno"); guardar_campo(hoy_pc, D_ENTRENO, "Empujes"); guardar_campo(hoy_pc, D_SENS_E, "4");
    assert(pendientes() == 2); int tot; assert(campos_hechos(dia_diario(hoy_pc), &tot) == 4 && tot == 11);
    // cerrar y abrir: sigue todo
    assert(datos_cargar() && series_de(hoy_pc, "Press inclinado (multipower)", x, 8) == 2 && x[1].rir == -1 && !strcmp(x[0].nota, "ojo codo"));
    assert(!strcmp(dia_diario(hoy_pc)->v[D_PESO], "81,9"));
    sube(); assert(sinc.fase == SC_BIEN && sinc.subidos == 2 && !sinc.con_error && !pendientes() && !cJSON_GetArraySize(cola));
    assert(series_de(hoy_pc, "Press inclinado (multipower)", x, 8) == 2 && x[0].kg == 62.5f && !strcmp(x[0].nota, "ojo codo"));
    guardar_campo(hoy_pc, D_PASOS, "12345"); sube();                       // por la noche: no pisa lo de la mañana
    assert(!strcmp(dia_diario(hoy_pc)->v[D_PESO], "81,9") && !strcmp(dia_diario(hoy_pc)->v[D_PASOS], "12345") && !strcmp(dia_diario(hoy_pc)->v[D_ENTRENO], "Empujes"));
    guardar_campo(hoy_pc, D_TIPO, "Descanso"); assert(campos_hechos(dia_diario(hoy_pc), &tot) == 3 && tot == 9);
    guardar_campo(hoy_pc, D_TIPO, "Entreno"); assert(!dia_diario(hoy_pc)->v[D_ENTRENO][0]);
    guardar_campo(hoy_pc, D_ENTRENO, "Empujes"); sube(); assert(!pendientes());
    // un dia que no esta en la hoja: error claro y se queda en la cola
    guardar_campo(dia_de("2020-01-01"), D_PESO, "80"); sube(); assert(sinc.con_error == 1 && pendientes() == 1);
    puts(cJSON_GetObjectItem(cJSON_GetArrayItem(cola, 0), "error")->valuestring); cola_descartar(0); assert(!pendientes());
    Semana *w = semana(1); assert(w); snprintf(w->texto[0], 200, "Bien, un día libre"); snprintf(w->texto[2], 200, "Regular"); strcpy(w->fotos, "Sí"); guardar_semana(1); sube();
    assert(!strcmp(semana(1)->texto[0], "Bien, un día libre") && !strcmp(semana(1)->texto[2], "Regular") && !semana(1)->texto[1][0]);
    static char r[2400]; reporte_coach(1, r, sizeof r); puts(r);

    float q[3] = {20, 10, 10}; pines_guardar("Press plano o vertical", 1, q); assert(pines_leer("Press plano o vertical", 1, 40, p) && p[1] == 10 && !pines_leer("Press plano o vertical", 1, 42.5f, p));
    puts("DATOS OK"); return 0;
}
