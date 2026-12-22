// Progreso por ejercicio y sincronizar
#include "app.h"
#include "sinc.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MAXP 24
static int grupo, sel_, medida;             // grupo: sesion del plan; el ultimo es el cuerpo
static Punto h[MAXP];
static float val[MAXP];
static int n, filas;
static char fila[16][80];
static float fila_v[16];
static float entra;
static const char *MED[3] = {"1RM", "Peso", "Volumen"};

static float medir(const Punto *p) { return medida == 0 ? p->rm : medida == 1 ? p->kg : p->vol; }
static int cuerpo(int que, Punto *v) {
    int c = 0;
    for (int d = hoy() - 90; d <= hoy(); d++) for (int i = 0; i < n_dias; i++) if (dias[i].dia == d) {
        float x = num(dias[i].v[que ? D_PASOS : D_PESO]);
        if (x <= 0) continue;
        if (c == MAXP) { memmove(v, v + 1, sizeof *v * (MAXP - 1)); c--; }
        v[c++] = (Punto){.dia = d, .rm = x, .kg = x, .vol = x};
    }
    return c;
}
static void elegir_fila(int i) {
    sel_ = i;
    entra = 0;
    n = grupo == n_sesiones ? cuerpo(i, h) : historia(fila[i], h, MAXP);
    for (int k = 0; k < n; k++) val[k] = medir(&h[k]);
}
static void llenar(void) {
    const Ejer *v[16];
    if (grupo == n_sesiones) { filas = 2; strcpy(fila[0], "Peso corporal"); strcpy(fila[1], "Pasos"); }
    else { filas = ejer_de_sesion(grupo, v, 16); for (int i = 0; i < filas; i++) snprintf(fila[i], sizeof fila[0], "%s", v[i]->ej); }
    for (int i = 0; i < filas; i++) {
        Punto p[MAXP];
        int c = grupo == n_sesiones ? cuerpo(i, p) : historia(fila[i], p, MAXP);
        fila_v[i] = c ? medir(&p[c - 1]) : NADA_F;
    }
    if (sel_ >= filas) sel_ = 0;
    elegir_fila(sel_);
}
static const char *cifra(float v, char *b) { return v >= 1000 ? miles(v, b) : fmt(roundf(v * 10) / 10, b); }
static void progreso_entrar(void) { llenar(); }
static void progreso_arriba(void) {
    char a[24], b[24], f[16];
    bool pasos = grupo == n_sesiones && sel_ == 1;
    const char *u = pasos ? "" : " kg";
    hud(fila[sel_], grupo == n_sesiones ? (pasos ? "PASOS" : "EN AYUNAS") : medida == 0 ? "1RM ESTIMADO" : medida == 1 ? "MEJOR PESO" : "VOLUMEN");
    if (!n) { letra(TIT, 200, 120, 30, GRIS, CEN, 0, "Aún sin datos"); letra(TXT, 200, 146, 15, GRIS, CEN, 0, "Saldrán aquí en cuanto lo hagas"); return; }
    letraf(TIT, 11, 64, 44, TIZA, IZQ, 180, "%s%s", cifra(val[n - 1], a), u);
    if (n > 1) {
        float d = val[n - 1] - val[0];
        fecha_corta(h[0].dia, f, sizeof f);
        letraf(DAT, 388, 60, 16, d == 0 || grupo == n_sesiones ? GRIS : d > 0 ? VERDE : ROSA, DER, 190, "%s%s%s desde el %s", d >= 0 ? "+" : "−", cifra(fabsf(d), b), u, f);
    }
    float mn = val[0], mx = val[0];
    for (int i = 1; i < n; i++) { mn = fminf(mn, val[i]); mx = fmaxf(mx, val[i]); }
    if (mx - mn < fabsf(mx) * 0.02f) { mx += fabsf(mx) * 0.02f + 0.5f; mn -= fabsf(mn) * 0.02f + 0.5f; }
    float r = mx - mn, p = powf(10, floorf(log10f(r / 3)));
    p *= r / 3 / p > 5 ? 10 : r / 3 / p > 2 ? 5 : r / 3 / p > 1 ? 2 : 1;
    float lo = floorf(mn / p) * p, hi = ceilf(mx / p) * p;
#define YY(v) (208 - ((v) - lo) / (hi - lo) * 122)
#define XX(i) (n > 1 ? 52 + (i) * 326.0f / (n - 1) : 215)
    for (float v = lo; v <= hi + p * 0.01f; v += p) { caja(48, YY(v), 340, 1, PANEL2); letra(TXT, 42, YY(v) + 4, 12, GRIS, DER, 38, cifra(v, a)); }
    entra += (1 - entra) * 0.1f;
    float tope = 1 + entra * (n - 1 + 0.02f);
    for (int i = 1; i < n && i < tope; i++) raya(XX(i - 1), YY(val[i - 1]), XX(i), YY(val[i]), 3, AMARILLO);
    for (int i = 0; i < n && i < tope; i++) {
        bool u_ = i == n - 1;
        circulo(XX(i), YY(val[i]), u_ ? 8 : 5, u_ ? TIZA : TINTA);
        circulo(XX(i), YY(val[i]), u_ ? 6 : 3.5f, AMARILLO);
    }
    fecha_corta(h[0].dia, f, sizeof f); letra(TXT, 52, 230, 12, GRIS, IZQ, 0, f);
    if (n > 1) { fecha_corta(h[n - 1].dia, f, sizeof f); letra(TXT, 388, 230, 12, GRIS, DER, 0, f); }
    if (n > 4) { fecha_corta(h[n / 2].dia, f, sizeof f); letra(TXT, XX(n / 2), 230, 12, GRIS, CEN, 0, f); }
}
static void progreso_abajo(void) {
    float q;
    char b[24];
    if (grupo < n_sesiones) for (int i = 0; i < 3; i++) if (ficha(10 + i * 102, 6, 96, 28, i == medida, false, 17, MED[i])) { medida = i; llenar(); return; }
    if (grupo == n_sesiones) letra(TIT, 12, 28, 22, TIZA, IZQ, 0, "CUERPO");
    int v = 5, ini = sel_ < 3 ? 0 : sel_ - 2;               // la lista se mueve con el elegido en medio
    if (ini > filas - v) ini = filas > v ? filas - v : 0;
    for (int k = 0; k < v && ini + k < filas; k++) {
        int i = ini + k;
        float y = 40 + k * 33;
        if (zona(10, y, 300, 29, &q)) { elegir_fila(i); return; }
        redondo(10 + q, y + q, 300 - 2 * q, 29 - 2 * q, 7, i == sel_ ? PANEL2 : PANEL);
        letra(i == sel_ ? DAT : TXT, 20, y + 20, 14.5f, TIZA, IZQ, 218, fila[i]);
        letra(DAT, 300, y + 20, 15.5f, fila_v[i] == NADA_F ? GRIS : TIZA, DER, 0, fila_v[i] == NADA_F ? "-" : cifra(fila_v[i], b));
    }
    cursor(9, 10, 40 + (sel_ - ini) * 33, 300, 29, 7);
    if (filas > v) { caja(314, 40, 3, 161, PANEL); caja(314, 40 + 161.0f * ini / filas, 3, 161.0f * v / filas, PANEL3); }
    letra(DAT, 160, 217, 13, AMARILLO, CEN, 0, grupo < n_sesiones ? sesiones[grupo] : "CUERPO");
    float x = 12; x += tecla(x, 235, "L / R", "Otra sesión"); x += tecla(x, 235, "A", "Medida"); tecla(x, 235, "B", "Salir");
    if (repite(KEY_UP) && filas) { sonido(S_TOQUE); elegir_fila((sel_ + filas - 1) % filas); }
    if (repite(KEY_DOWN) && filas) { sonido(S_TOQUE); elegir_fila((sel_ + 1) % filas); }
    if (pulsa(KEY_L | KEY_LEFT)) { grupo = (grupo + n_sesiones) % (n_sesiones + 1); sel_ = 0; llenar(); sonido(S_TOQUE); }
    if (pulsa(KEY_R | KEY_RIGHT)) { grupo = (grupo + 1) % (n_sesiones + 1); sel_ = 0; llenar(); sonido(S_TOQUE); }
    if (pulsa(KEY_A | KEY_X)) { medida = (medida + 1) % 3; llenar(); sonido(S_TOQUE); }
    if (pulsa(KEY_B)) ir(&P_INICIO);
}
const Pantalla P_PROGRESO = {progreso_arriba, progreso_abajo, progreso_entrar, 1, M_MENU};

// ---------- sincronizar ----------
bool sinc_al_entrar;
static int cola_sel, cola_ini;
static void sinc_entrar(void) { cola_sel = cola_ini = 0; if (!sinc_en_marcha()) sinc.fase = SC_QUIETO; if (sinc_al_entrar) { sinc_al_entrar = false; sinc_lanzar(); } }
static void sinc_arriba(void) {
    int p = pendientes();
    FaseSinc f = sinc.fase;
    bool va = sinc_en_marcha();
    char s[64], t[100], c[16];
    hud("SINCRONIZAR", va ? "EN MARCHA" : NULL);
    redondo(24, 62, 112, 84, 12, PANEL);
    letra(BOT, 80, 98, 17, TIZA, CEN, 0, "CONSOLA");
    letraf(DAT, 80, 124, 14, p ? AMARILLO : GRIS, CEN, 0, p == 1 ? "1 pendiente" : p ? "%d pendientes" : "Nada pendiente", p);
    redondo(264, 62, 112, 84, 12, f == SC_BIEN ? VERDE : f == SC_FALLO ? PANEL : f == SC_QUIETO ? PANEL : PANEL2);
    letra(BOT, 320, 98, 17, f == SC_BIEN ? TINTA : TIZA, CEN, 0, "TUS HOJAS");
    if (bajado_dia) { fecha_corta(bajado_dia, c, sizeof c); snprintf(s, sizeof s, bajado_dia == hoy() ? "Plan de hoy" : "Plan del %s", c); } else strcpy(s, "Sin bajar");
    letra(DAT, 320, 124, 14, f == SC_BIEN ? TINTA : GRIS, CEN, 0, s);
    for (int i = 0; i < 6; i++) {
        int k = (int)(cuadro / 6) % 6;
        bool on = f == SC_BIEN || (va && (f == SC_BAJANDO ? 5 - i == k || 5 - i == (k + 5) % 6 : i == k || i == (k + 5) % 6));
        circulo(154 + i * 18.4f, 104, on ? 6 : 5, on ? (f == SC_BIEN ? VERDE : AMARILLO) : f == SC_FALLO && (i == 2 || i == 3) ? ROJO : PANEL2);
    }
    const char *x = "Pulsa para empezar";
    snprintf(t, sizeof t, "%s", p ? "Sube lo apuntado y baja el plan de la semana" : "Baja el plan de la semana y tu historial");
    if (f == SC_CONECTANDO) { x = "Conectando"; strcpy(t, "Unos segundos"); }
    if (f == SC_SUBIENDO) { snprintf(s, sizeof s, "Subiendo %d de %d", sinc.hechos + 1 > sinc.total ? sinc.total : sinc.hechos + 1, sinc.total); x = s; strcpy(t, "Google tarda un poco, es normal"); }
    if (f == SC_BAJANDO) { x = "Bajando"; strcpy(t, "Plan, historial y diario"); }
    if (f == SC_BIEN) { x = sinc.con_error ? "Casi todo subido" : "Todo al día"; if (sinc.con_error) snprintf(t, sizeof t, "La hoja ha rechazado %d: míralo abajo", sinc.con_error); else if (sinc.subidos) snprintf(t, sizeof t, "Subido: %d · %d ejercicios en el plan", sinc.subidos, n_plan); else snprintf(t, sizeof t, "%d ejercicios en el plan", n_plan); }
    if (f == SC_FALLO) { x = sinc.error; snprintf(t, sizeof t, "%s", sinc.ayuda); }
    letra(TIT, 200, 188, 28, f == SC_FALLO ? ROSA : f == SC_BIEN ? VERDE : TIZA, CEN, 376, x);
    letra(TXT, 200, 212, 15, GRIS, CEN, 376, t);
}
static void descartar(int i) { if (i == 1) { cola_descartar(cola_sel); cola_sel = 0; aviso("Descartado"); } }
static void sinc_abajo(void) {
    int m = cJSON_GetArraySize(cola), i = 0, k = 0, va = -1;
    const cJSON *it;
    float q;
    char a[96], b[96];
    bool marcha = sinc_en_marcha();
    if (marcha) { int s = sinc.hechos; cola_ini = s > 1 ? s - 1 : 0; }
    if (cola_ini > m - 3) cola_ini = m > 3 ? m - 3 : 0;
    cJSON_ArrayForEach(it, cola) {
        if (i++ < cola_ini || k >= 3) continue;
        int ix = i - 1;
        float y = 10 + k++ * 50;
        const cJSON *e = cJSON_GetObjectItemCaseSensitive(it, "error");
        bool sub = cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(it, "subido"));
        int st = e ? 3 : sub || (marcha && ix < sinc.hechos) ? 2 : marcha && sinc.fase == SC_SUBIENDO && ix < sinc.hechos + 4 ? 1 : 0;
        static const u32 C[4] = {0x9AA3B2, 0xFFC629, 0x2FB865, 0xFF8A8C};
        static const char *T[4] = {"En cola", "Subiendo", "Subido", "Rechazado"};
        if (zona(10, y, 300, 44, &q) && !marcha) va = ix;
        redondo(10 + q, y + q, 300 - 2 * q, 44 - 2 * q, 9, PANEL);
        circulo(33, y + 22, 11 + (st == 1 ? sinf(cuadro * 0.2f) * 1.5f : 0), st ? RGB(C[st]) : PANEL2);
        if (st == 2) tick(33, y + 22, 1, TINTA);
        if (st == 3) letra(TIT, 33, y + 29, 20, TINTA, CEN, 0, "!");
        cola_nombre(it, a, sizeof a, b, sizeof b);
        letra(DAT, 54, y + 19, 16, TIZA, IZQ, 172, a);
        letra(TXT, 54, y + 36, 13, e ? ROSA : GRIS, IZQ, e ? 244 : 172, e ? e->valuestring : b);
        letra(DAT, 298, y + (e ? 19 : 26), 14, RGB(C[st]), DER, 0, T[st]);
    }
    if (!m) {
        letra(TIT, 160, 74, 26, VERDE, CEN, 0, "Nada pendiente");
        parrafo(TXT, 46, 102, 15, GRIS, 236, 20, 2, "Todo lo que has apuntado ya está en tus hojas.");
    }
    letra(TXT, 160, 178, 13.5f, GRIS, CEN, 300, m > 3 && !marcha ? "Cruceta: ver el resto · Todo está a salvo en la SD" : "Sin WiFi no pasa nada: todo queda en la SD");
    if (marcha) {
        if (boton(10, 188, 300, 38, (Estilo){PANEL2, TIZA, 22, BOT}, sinc.cancelar ? "CANCELANDO..." : "CANCELAR", "B") || pulsa(KEY_B)) sinc.cancelar = true;
        return;
    }
    bool ok = sinc.fase == SC_BIEN && !pendientes();
    if (ok) { if (boton(10, 188, 300, 38, (Estilo){VERDE, TINTA, 24, TIT}, "LISTO", "A") || pulsa(KEY_A | KEY_B)) ir(&P_INICIO); return; }
    if (repite(KEY_DOWN) && cola_ini < m - 3) cola_ini++;
    if (repite(KEY_UP) && cola_ini) cola_ini--;
    bool ya = boton(10, 188, 206, 38, (Estilo){AMARILLO, TINTA, 23, TIT}, sinc.fase == SC_FALLO ? "REPETIR" : "SINCRONIZAR", "A") || pulsa(KEY_A);
    bool no = boton(222, 188, 88, 38, (Estilo){PANEL2, TIZA, 17, BOT}, "Salir", "B") || pulsa(KEY_B);
    if (no) ir(&P_INICIO);
    else if (ya) sinc_lanzar();
    else if (va >= 0) {
        cola_sel = va;
        cola_nombre(cJSON_GetArrayItem(cola, va), a, sizeof a, b, sizeof b);
        static const char *O[2] = {"Dejarlo en la cola", "Descartarlo, no subirlo"};
        elegir(a, O, 2, 0, descartar);
    }
}
const Pantalla P_SINC = {sinc_arriba, sinc_abajo, sinc_entrar, 1, M_MENU};
