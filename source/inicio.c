// Inicio, elegir entreno y ajustes
#include "app.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int sug, foco = 0;
static bool hecho_hoy, plan_viejo;
static char resumen[96];
static int esta_semana;
static int domingo(int d) { return d - (dia_semana(d) + 1) % 7; }

static void inicio_entrar(void) {
    int d = hoy();
    sug = sesion_sugerida(d);
    const Ejer *v[24];
    int n = ejer_de_sesion(sug, v, 24), h = 0;
    Serie s[8];
    for (int i = 0; i < n; i++) if (series_de(d, v[i]->ej, s, 8) >= v[i]->series) h++;
    hecho_hoy = n && h == n;
    if (n) snprintf(resumen, sizeof resumen, "%d ejercicios · %d series · %s reps%s%s", n, v[0]->series, v[0]->reps[0], v[0]->notas[0] ? " · " : "", v[0]->notas);
    int l = d - dia_semana(d);
    esta_semana = 0;
    for (int k = l; k < l + 7; k++) for (int i = 0; i < n_series; i++) if (series[i].dia == k) { esta_semana++; break; }
    plan_viejo = bajado_dia && domingo(bajado_dia) < domingo(d);
    static const float D[3] = {20, 10, 5};
    barra_poner(D, 0);
    barra_poner(D, 3);
}
static void pila(float x, float y, int n) {
    tarjeta(x, y, 26, 13, 3, PANEL2, GRIS, 1.5f);
    caja(x + 26, y + 4, 2, 5, GRIS);
    for (int i = 0; i < n && i < 5; i++) caja(x + 3 + i * 4.1f, y + 3, 3.2f, 7, n <= 1 ? ROJO : n == 2 ? AMARILLO : VERDE);
}
static void inicio_arriba(void) {
    char f[48];
    fecha_larga(hoy(), f, sizeof f);
    hud(f, NULL);
    int b = bateria();
    if (b >= 0) pila(360, 9, b);
    if (!n_plan) {
        letra(TIT, 200, 92, 36, TIZA, CEN, 376, "Vamos a empezar");
        parrafo(TXT, 58, 126, 16, GRIS, 290, 21, 3, "Pulsa SINCRONIZAR para bajar tu plan y tu historial. Solo hace falta WiFi esta vez.");
        discos_barra(200, 200, NULL, 0, 0.7f, 130, 46, true);
        return;
    }
    letra(DAT, 12, 62, 16, hecho_hoy ? VERDE : AMARILLO, IZQ, 0, hecho_hoy ? "HECHO HOY" : "HOY TOCA");
    float w = letra(TIT, 11, 112, 58, TIZA, IZQ, 250, sesiones[sug]);
    if (w < 215) discos_barra(306, 90 + sinf(cuadro * 0.04f) * 1.5f, NULL, 0, 0.6f, 82, 20, true);
    letra(TXT, 12, 136, 15, TIZA, IZQ, 376, resumen);
    letra(DAT, 12, 190, 13, GRIS, IZQ, 0, "ESTA SEMANA");
    letraf(DAT, 388, 190, 13, TIZA, DER, 0, "%d DE %d ENTRENOS", esta_semana, n_sesiones);
    trozos(12, 199, 376, 14, n_sesiones, esta_semana, AMARILLO);
    if (plan_viejo) letra(DAT, 12, 231, 13, AMARILLO, IZQ, 376, "Semana nueva: sincroniza para bajar las series y el RIR de esta semana");
}
static void abre(int i) {
    static const Pantalla *P[6] = {&P_ELEGIR, &P_DIARIO, &P_SEMANA, &P_PROGRESO, &P_SINC, &P_AJUSTES};
    if (!n_plan && i < 4) { aviso("Primero sincroniza para bajar el plan"); sonido(S_MAL); return; }
    ir(P[i]);
}
static void inicio_abajo(void) {
    float q, x, y;
    int d = hoy(), va = -1;
    if (zona(10, 8, 300, 84, &q)) va = 0;
    float k = q * 4, late = sinf(cuadro * 0.06f) * 0.8f;
    redondo(10, 11, 300, 84, 12, RGBA(0, 90));
    redondo(10 + k / 2, 8 + k, 300 - k, 84, 12, AMARILLO);
    letra(TIT, 26, 65 + k, 46, TINTA, IZQ, 0, "ENTRENAR");
    circulo(279, 50 + k, 17 + late, TINTA);
    letra(DAT, 279, 58 + k, 22, AMARILLO, CEN, 0, "A");
    char s[4][40];
    int tot, h = campos_hechos(dia_diario(d), &tot), p = pendientes();
    if (h == tot) strcpy(s[0], "Hoy completo"); else if (!h) strcpy(s[0], "Falta hoy"); else snprintf(s[0], 40, "Hoy %d de %d", h, tot);
    strcpy(s[1], dia_semana(d) == 6 ? "Toca hoy" : "Domingo");
    snprintf(s[2], 40, "%d ejercicios", n_plan);
    if (p) snprintf(s[3], 40, "%d pendiente%s", p, p == 1 ? "" : "s"); else strcpy(s[3], n_plan ? "Al día" : "Empieza aquí");
    static const char *T[4] = {"DIARIO", "SEMANA", "PROGRESO", "SINCRONIZAR"};
    bool ojo[4] = {h < tot, dia_semana(d) == 6, false, p > 0 || !n_plan || plan_viejo};
    for (int i = 0; i < 4; i++) {
        x = 10 + (i % 2) * 153; y = 100 + (i / 2) * 58;
        if (zona(x, y, 147, 52, &q)) va = i + 1;
        k = q * 3;
        redondo(x + k / 2, y + k, 147 - k, 52 - k / 2, 10, PANEL);
        letra(BOT, x + 12, y + 25 + k, 21, TIZA, IZQ, 126, T[i]);
        letra(TXT, x + 12, y + 42 + k, 12.5f, ojo[i] ? AMARILLO : GRIS, IZQ, 126, s[i]);
    }
    if (foco) cursor(1, foco == 0 ? 10 : 10 + ((foco - 1) % 2) * 153, 100 + ((foco - 1) / 2) * 58, 147, 52, 10);
    x = 12; x += tecla(x, 231, "X", "Ajustes"); x += tecla(x, 231, "SELECT", "Música"); tecla(x, 231, "START", "Salir");
    if (repite(KEY_DOWN)) foco = foco == 0 ? 1 : foco < 3 ? foco + 2 : foco;
    if (repite(KEY_UP)) foco = foco < 3 ? 0 : foco - 2;
    if (repite(KEY_RIGHT) && (foco == 1 || foco == 3)) foco++;
    if (repite(KEY_LEFT) && (foco == 2 || foco == 4)) foco--;
    if (pulsa(KEY_A)) { va = foco; sonido(S_TOQUE); }
    if (pulsa(KEY_X)) { va = 5; sonido(S_TOQUE); }
    if (pulsa(KEY_START)) salir_app = true;
    if (va >= 0) abre(va);
}
const Pantalla P_INICIO = {inicio_arriba, inicio_abajo, inicio_entrar, 0, M_MENU};

// ---------- elegir entreno ----------
static int cual, fecha;
static void elegir_entrar(void) { fecha = hoy(); cual = sesion_sugerida(fecha); }
static void elegir_arriba(void) {
    const Ejer *v[24];
    int n = ejer_de_sesion(cual, v, 24);
    char f[32], a[24];
    if (fecha == hoy()) strcpy(f, "HOY"); else fecha_larga(fecha, f, sizeof f);
    snprintf(a, sizeof a, "%d EJERCICIOS", n);
    letraf(DAT, 12, 20, 13, fecha == hoy() ? GRIS : AMARILLO, IZQ, 250, "ELIGE ENTRENO · %s", f);
    letra(DAT, 388, 20, 13, GRIS, DER, 0, a);
    letra(TIT, 11, 60, 42, TIZA, IZQ, 376, sesiones[cual]);
    float p = n > 9 ? 162.0f / n : 18;
    for (int i = 0; i < n; i++) {
        float y = 82 + i * p;
        Serie s[8];
        letraf(DAT, 22, y, 14, AMARILLO, DER, 0, "%d", v[i]->n);
        letra(TXT, 32, y, 15, TIZA, IZQ, 270, v[i]->ej);
        int k = series_de(fecha, v[i]->ej, s, 8);
        bool ya = k > 0;
        if (!ya) k = ultima_vez(v[i]->ej, fecha, s, 8);
        char b[24];
        if (k) letraf(DAT, 388, y, 14, ya ? VERDE : GRIS, DER, 0, "%s × %d", fmt(s[0].kg, b), s[0].reps);
        else letra(TXT, 388, y, 13, GRIS, DER, 0, "nuevo");
    }
}
static void pon_fecha(int i) { fecha = hoy() - i; }
static void elegir_abajo(void) {
    int toca = sesion_sugerida(fecha), va = -1, n = n_sesiones ? n_sesiones : 1;
    float a = fminf(39, 200.0f / n);
    for (int i = 0; i < n_sesiones; i++) {
        float q, y = 8 + i * a;
        if (zona(10, y, 300, a - 4, &q)) { if (cual == i) va = i; cual = i; }
        bool on = i == cual;
        float k = q * 3;
        redondo(10 + k, y + k / 2, 300 - 2 * k, a - 4 - k, 9, on ? AMARILLO : PANEL);
        letra(BOT, 24, y + a / 2 + 5, 22, on ? TINTA : TIZA, IZQ, 180, sesiones[i]);
        int u = ultimo_dia_sesion(sesiones[i], fecha + 1), d = fecha - u;
        char s[32];
        if (u && !d) strcpy(s, "En marcha");
        else if (i == toca) strcpy(s, "Toca ahora");
        else if (!u) strcpy(s, "Sin hacer");
        else snprintf(s, sizeof s, "Hace %d día%s", d, d == 1 ? "" : "s");
        letra(TXT, 298, y + a / 2 + 3, 13, on ? TINTA : GRIS, DER, 100, s);
    }
    float x = 12; x += tecla(x, 230, "A", "Empezar"); x += tecla(x, 230, "B", "Atrás"); tecla(x, 230, "X", "Cambiar fecha");
    if (repite(KEY_UP)) { cual = (cual + n - 1) % n; sonido(S_TOQUE); }
    if (repite(KEY_DOWN)) { cual = (cual + 1) % n; sonido(S_TOQUE); }
    if (pulsa(KEY_A)) { va = cual; sonido(S_TOQUE); }
    if (pulsa(KEY_X)) {
        static char t[7][40];
        const char *o[7];
        for (int i = 0; i < 7; i++) { char f[40]; fecha_larga(hoy() - i, f, sizeof f); snprintf(t[i], 40, "%s", i == 0 ? "HOY" : i == 1 ? "AYER" : f); o[i] = t[i]; }
        elegir("¿De qué día es?", o, 7, hoy() - fecha, pon_fecha);
    }
    if (pulsa(KEY_B)) ir(&P_INICIO);
    else if (va >= 0) { sesion_abrir(va, fecha); ir(&P_MAPA); }
}
const Pantalla P_ELEGIR = {elegir_arriba, elegir_abajo, elegir_entrar, 1, M_MENU};

// ---------- ajustes ----------
static int aj_foco;
static void ajustes_arriba(void) {
    hud("AJUSTES", "APUNTADOR 1.0");
    letra(TIT, 12, 70, 40, TIZA, IZQ, 376, "A tu gusto");
    parrafo(TXT, 12, 98, 15, GRIS, 376, 20, 3, "Se guardan solos en la tarjeta SD. La música también se quita y se pone con SELECT en cualquier pantalla.");
    float h[24];
    for (int i = 0; i < 24; i++) {                          // un ecualizador que baila con la musica puesta
        h[i] = aj.musica ? 8 + (10 + 9 * aj.musica) * fabsf(sinf(cuadro * (0.05f + i * 0.004f) + i * 1.7f)) : 3;
        redondo(12 + i * 15.8f, 222 - h[i], 11, h[i], 3, i % 5 == 0 ? AMARILLO : PANEL2);
    }
}
static void ajustes_abajo(void) {
    static const char *N[3] = {"Música", "Efectos", "Descanso entre series"}, *M[4] = {"No", "Baja", "Media", "Alta"}, *E[2] = {"No", "Sí"};
    int d = 0;
    for (int i = 0; i < 3; i++) {
        float y = 8 + i * 60;
        redondo(10, y, 300, 54, 10, PANEL);
        letra(DAT, 22, y + 33, 17, TIZA, IZQ, 116, N[i]);
        if (boton(146, y + 8, 44, 38, (Estilo){PANEL2, TIZA, 24, TIT}, "−", NULL)) { d = -1; aj_foco = i; }
        if (boton(258, y + 8, 44, 38, (Estilo){PANEL2, TIZA, 24, TIT}, "+", NULL)) { d = 1; aj_foco = i; }
        char s[16];
        if (i == 0) strcpy(s, M[aj.musica]); else if (i == 1) strcpy(s, E[aj.efectos]); else snprintf(s, sizeof s, "%d:%02d", aj.descanso / 60, aj.descanso % 60);
        letra(BOT, 224, y + 34, 21, AMARILLO, CEN, 62, s);
    }
    cursor(2, 10, 8 + aj_foco * 60, 300, 54, 10);
    float x = 12; x += tecla(x, 230, "Cruceta", "Cambiar"); tecla(x, 230, "B", "Volver");
    if (repite(KEY_UP) && aj_foco) aj_foco--;
    if (repite(KEY_DOWN) && aj_foco < 2) aj_foco++;
    if (repite(KEY_LEFT)) d = -1;
    if (repite(KEY_RIGHT)) d = 1;
    if (d) {
        if (aj_foco == 0 && aj.musica + d >= 0 && aj.musica + d < 4) aj.musica += d;
        if (aj_foco == 1) aj.efectos = d > 0;
        if (aj_foco == 2 && aj.descanso + d * 15 >= 30 && aj.descanso + d * 15 <= 600) aj.descanso += d * 15;
        ajustes_guardar();
        sonido(S_DISCO3);
    }
    if (pulsa(KEY_B)) ir(&P_INICIO);
}
const Pantalla P_AJUSTES = {ajustes_arriba, ajustes_abajo, NULL, 1, M_MENU};
