// La sesion: mapa, serie, pines de la Prime, descanso, record y final
#include "app.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int ses_i, ses_dia, ej_i, serie_i, n_ejs;
const Ejer *ejs[24];
u64 descanso_fin, descanso_ini, sesion_t0;
int descanso_seg = 180;
static bool campana_dada;
static int guardada_ej, guardada_serie;     // la ultima serie apuntada, para "Editar"
static float record_kg, record_antes; static char record_ej[80], record_txt[32];

int hechas(int i) { Serie s[8]; return series_de(ses_dia, ejs[i]->ej, s, 8); }
int siguiente_ej(int desde) {
    for (int k = 0; k < n_ejs; k++) { int i = (desde + k) % n_ejs; if (hechas(i) < ejs[i]->series) return i; }
    return -1;
}
void sesion_abrir(int s, int dia) {
    if (s != ses_i || dia != ses_dia) sesion_t0 = 0;
    ses_i = s; ses_dia = dia;
    n_ejs = ejer_de_sesion(s, ejs, 24);
    ej_i = siguiente_ej(0);
    if (ej_i < 0) ej_i = 0;
    descanso_fin = 0;
}
static int falta(void) { return descanso_fin ? (int)(((s64)descanso_fin - (s64)ahora_ms() + 999) / 1000) : 0; }
void reloj_paso(void) {
    if (!descanso_fin) return;
    if (!campana_dada && ahora_ms() >= descanso_fin) { campana_dada = true; sonido(S_FIN); golpe(5); if (pant == &P_DESCANSO) polvo(104, 132, 24, 2, true); }
    if (ahora_ms() > descanso_fin + 600000) descanso_fin = 0;
}
void mini_reloj(void) {
    if (!descanso_fin) return;
    int f = falta();
    redondo(322, 6, 66, 20, 6, f > 0 ? PANEL2 : AMARILLO);
    if (f > 0) letraf(DAT, 355, 21, 14, AMARILLO, CEN, 0, "%d:%02d", f / 60, f % 60);
    else letra(DAT, 355, 21, 14, TINTA, CEN, 0, "¡YA!");
}
static void ultima_txt(const Ejer *e, int serie, char *b, size_t n) {
    Serie s[8];
    char k[24];
    int c = ultima_vez(e->ej, ses_dia, s, 8);
    b[0] = 0;
    for (int i = 0; i < c; i++) if (s[i].serie == serie) snprintf(b, n, "%s × %d", fmt(s[i].kg, k), s[i].reps);
}
static const char *reps_de(const Ejer *e, int i) { return e->nreps ? e->reps[i < e->nreps ? i : e->nreps - 1] : ""; }

// ---------- mapa ----------
static void corto(const char *s, char *o, size_t n) {       // "Elevaciones laterales" -> "Eleva. later."
    size_t j = 0;
    int pal = 0;
    bool uni = strstr(s, "unilateral") != NULL;
    o[0] = 0;
    while (*s && pal < (uni ? 1 : 2)) {
        while (*s == ' ' || *s == '(') s++;
        size_t l = strcspn(s, " )"), c = 0;
        for (size_t i = 0; i < l; i++) if ((s[i] & 0xC0) != 0x80) c++;
        if (c > 2 && !(c == 3 && (!strncmp(s, "del", 3) || !strncmp(s, "con", 3)))) {
            size_t t = l;
            bool sola = !strchr(s, ' ');
            if (c > 7 && !(pal == 0 && sola)) { t = 0; for (int k = 0; t < l; t++) if ((s[t] & 0xC0) != 0x80 && k++ == 5) break; }
            j += snprintf(o + j, j < n ? n - j : 0, "%s%.*s%s", pal ? " " : "", (int)t, s, t < l ? "." : "");
            pal++;
        }
        s += l;
        if (*s == ')') s++;
    }
    if (uni && j < n) snprintf(o + j, n - j, " unilat.");
}
static void nodo(int i, float *x, float *y) {
    int c = n_ejs > 9 ? 5 : 4, f = i / c, k = i % c;
    float p = c == 4 ? 81 : 62;
    *x = 38 + (f == 1 ? c - 1 - k : k) * p;
    *y = 40 + f * 68;
}
static void mapa_entrar(void) { const Ejer *e = ejs[ej_i]; sonido_kit(tipo_de(e) == T_PLACAS); }
static void mapa_arriba(void) {
    const Ejer *e = ejs[ej_i];
    char a[64], b[24], f[16];
    snprintf(a, sizeof a, "%s · %d DE %d", sesiones[ses_i], ej_i + 1, n_ejs);
    hud(a, NULL);
    mini_reloj();
    bool dos = ancho(TIT, 32, e->ej) > 376;
    float y = parrafo(TIT, 12, 54, dos ? 28 : 32, TIZA, 376, 29, 2, e->ej);
    letra(TXT, 12, y + 21, 15, GRIS, IZQ, 376, e->det);
    Serie s[8];
    int n = series_de(ses_dia, e->ej, s, 8);
    bool ya = n > 0;
    if (!ya) n = ultima_vez(e->ej, ses_dia, s, 8);
    if (n) fecha_corta(s[0].dia, f, sizeof f);
    if (ya) letra(DAT, 12, 140, 13, VERDE, IZQ, 0, "HOY LLEVAS");
    else if (n) letraf(DAT, 12, 140, 13, AMARILLO, IZQ, 0, "LA ÚLTIMA VEZ · %s", f);
    else letra(DAT, 12, 140, 13, AMARILLO, IZQ, 0, "PRIMERA VEZ CON ESTE EJERCICIO");
    int m = n > 3 ? 3 : n;
    for (int i = 0; i < m; i++) {
        float x = 12 + i * 98, w = 93;
        redondo(x, 150, w, 50, 9, PANEL);
        letraf(TIT, x + 10, 174, 22, TIZA, IZQ, w - 18, "%s × %d", fmt(s[i].kg, b), s[i].reps);
        if (s[i].rir >= 0) letraf(DAT, x + 10, 192, 13, GRIS, IZQ, 0, "RIR %d", s[i].rir);
    }
    if (n > 3) letraf(DAT, 306, 180, 14, GRIS, IZQ, 0, "y %d más", n - 3);
    else if (n) dibujar_carga(tipo_de(e) == T_PRIME ? T_BARRA : tipo_de(e), tipo_de(e) == T_PRIME ? s[0].kg * 2 : s[0].kg, 348, 174, 0.33f, false);
    letraf(DAT, 12, 226, 15, TIZA, IZQ, 376, "HOY: %d series de %s%s%s", e->series, reps_de(e, 0), e->notas[0] ? ", para en " : "", e->notas);
}
static void nota_puesta(const char *s) {
    Serie v[8];
    int n = series_de(ses_dia, ejs[ej_i]->ej, v, 8);
    if (n) { char b[200]; snprintf(b, sizeof b, "%s", s); guardar_series(ses_dia, sesiones[ses_i], ejs[ej_i]->ej, v, n, b); aviso("Nota guardada"); }
}
static void mapa_abajo(void) {
    float x0, y0, x, y, q;
    int va = -1, toca = siguiente_ej(ej_i);
    for (int i = 1; i < n_ejs; i++) {
        nodo(i - 1, &x0, &y0); nodo(i, &x, &y);
        raya(x0, y0, x, y, 6, hechas(i - 1) >= ejs[i - 1]->series && hechas(i) >= ejs[i]->series ? VERDE : PANEL2);
    }
    for (int i = 0; i < n_ejs; i++) {
        nodo(i, &x, &y);
        if (y > 150 && x > 100) continue;
        if (zona(x - 28, y - 24, 56, 62, &q)) { if (i == ej_i) va = i; ej_i = i; mapa_entrar(); }
        int h = hechas(i), t = ejs[i]->series;
        bool on = i == ej_i;
        float r = (on ? 22 + sinf(cuadro * 0.09f) * 1.2f : 19) - q * 3;
        char s[40];
        circulo(x, y, r + (on ? 2.5f : 1.5f), on ? TIZA : h >= t ? VERDE : PANEL3);
        circulo(x, y, r, on ? AMARILLO : h >= t ? VERDE : PANEL);
        if (h >= t) tick(x - 0.5f, y, on ? 1.8f : 1.6f, TINTA);
        else letraf(BOT, x, y + 8, on ? 25 : 20, on ? TINTA : TIZA, CEN, 0, "%d", i + 1);
        if (h && h < t) anillo(x, y, r + 1, 3, 0, 360.0f * h / t, VERDE);
        corto(ejs[i]->ej, s, sizeof s);
        redondo(x - 30, y + 25, 60, 13, 0, TINTA);
        letra(on ? DAT : TXT, x, y + 36, 11.5f, on ? TIZA : GRIS, CEN, n_ejs > 9 ? 60 : 78, s);
    }
    bool fin = toca < 0;
    char s[24];
    if (fin) strcpy(s, "TERMINAR"); else snprintf(s, sizeof s, "%s EL %d", hechas(ej_i) >= ejs[ej_i]->series ? "REPASAR" : "HACER", ej_i + 1);
    if (boton(100, 160, 210, 40, (Estilo){fin ? VERDE : AMARILLO, TINTA, 23, TIT}, s, "A")) va = ej_i;
    x = 100; x += tecla(x, 220, "Y", "Terminar"); x += tecla(x, 220, "X", "Nota"); tecla(x, 220, "B", "Salir");
    int c = n_ejs > 9 ? 5 : 4;
    if (repite(KEY_RIGHT)) { ej_i = (ej_i + 1) % n_ejs; sonido(S_TOQUE); mapa_entrar(); }
    if (repite(KEY_LEFT)) { ej_i = (ej_i + n_ejs - 1) % n_ejs; sonido(S_TOQUE); mapa_entrar(); }
    if (repite(KEY_DOWN)) { int k = 2 * c * (ej_i / c + 1) - 1 - ej_i; if (ej_i / c == 1) k = 2 * c + (c - 1 - ej_i % c); if (k < n_ejs) { ej_i = k; sonido(S_TOQUE); mapa_entrar(); } }
    if (repite(KEY_UP) && ej_i >= c) { ej_i = ej_i / c == 1 ? 2 * c - 1 - ej_i : 2 * c - 1 - ej_i % c; if (ej_i >= n_ejs) ej_i = n_ejs - 1; sonido(S_TOQUE); mapa_entrar(); }
    if (pulsa(KEY_A)) { va = ej_i; pulsar_en(200, 180); }
    int nada = 0;
    volumen(ses_dia, sesiones[ses_i], &nada);
    if (pulsa(KEY_B)) ir(&P_ELEGIR);
    else if (pulsa(KEY_Y)) { if (nada) ir(&P_FIN); else { aviso("Aún no has apuntado nada"); sonido(S_MAL); } }
    else if (pulsa(KEY_X)) {
        Serie v[8];
        if (series_de(ses_dia, ejs[ej_i]->ej, v, 8)) pedir_texto("Nota de este ejercicio", v[0].nota ? v[0].nota : "", nota_puesta);
        else aviso("Apunta antes una serie");
    }
    else if (va >= 0) {
        if (fin) ir(&P_FIN);
        else { int h = hechas(ej_i); serie_i = h < ejs[ej_i]->series ? h : 0; ir(&P_SERIE); }
    }
}
const Pantalla P_MAPA = {mapa_arriba, mapa_abajo, mapa_entrar, 2, M_ENTRENO};

// ---------- serie ----------
static float kg, pin[3];
static int reps, rir, foco;
static bool pin_mano;                       // los discos de la Prime estan puestos a mano
static Muelle pin_m[3];
static const char *NPIN[3] = {"DURO EN MEDIO", "DURO AL FINAL", "DURO AL INICIO"};

static void poner_pines(void) {
    float a[3] = {pin[0], pin[1], pin[2]};
    pin_mano = pines_leer(ejs[ej_i]->ej, serie_i + 1, kg, pin);
    if (!pin_mano) prime_reparto(ejs[ej_i]->ej, serie_i + 1, kg, pin);
    for (int i = 0; i < 3; i++) if (a[i] != pin[i]) pin_m[i].vel += 0.35f;
}
static void cargar_visual(bool ruido) {
    const Ejer *e = ejs[ej_i];
    Tipo t = tipo_de(e);
    static u64 ult;
    if (t == T_BARRA) { float d[12]; barra_poner(d, discos(kg / 2, d, 12)); }
    else {
        if (t == T_PRIME) poner_pines();
        if (ruido && ahora_ms() - ult > 90) { ult = ahora_ms(); sonido(t == T_PRIME ? S_DISCO2 : t == T_PLACAS ? S_DISCO0 + rand() % 3 : S_DISCO4); }
        golpe(0.5f);
    }
}
static bool no_recargar;                    // al volver de los pines se conserva lo que se estaba poniendo
static void serie_entrar(void) {
    if (no_recargar) { no_recargar = false; return; }
    const Ejer *e = ejs[ej_i];
    Serie s[8], u[8];
    int n = series_de(ses_dia, e->ej, s, 8), m = ultima_vez(e->ej, ses_dia, u, 8);
    if (serie_i > n) serie_i = n;
    const Serie *b = serie_i < n ? &s[serie_i] : NULL;
    for (int i = 0; i < m && !b; i++) if (u[i].serie == serie_i + 1) b = &u[i];
    int lo = atoi(reps_de(e, serie_i));
    const char *r = strstr(e->notas, "RIR ");
    int obj = r ? atoi(r + 4) : 0;
    if (b) { kg = b->kg; reps = b->reps; rir = b->rir >= 0 ? b->rir : obj; }
    else {
        const Serie *p = n ? &s[n - 1] : m ? &u[m - 1] : NULL;     // serie de mas, o sin historial
        kg = !p ? 0 : m ? p->kg : roundf(p->kg * 0.725f / 2.5f) * 2.5f;
        reps = lo ? lo : 8;
        rir = obj;
    }
    foco = 0;
    sonido_kit(tipo_de(e) == T_PLACAS);
    barra_poner(NULL, 0);
    pin[0] = pin[1] = pin[2] = -1;
    cargar_visual(false);
}
static void brazo_prime(void) {                             // la palanca de lado, con los tres pines
    static const float PX[3] = {136, 112, 112}, PY[3] = {143, 194, 92};
    raya(40, 143, PX[0], PY[0], 13, PANEL3);
    raya(PX[2], PY[2], PX[0], PY[0], 13, PANEL3); raya(PX[0], PY[0], PX[1], PY[1], 13, PANEL3);
    circulo(40, 143, 15, TINTA); circulo(40, 143, 12, HIERRO); circulo(40, 143, 4, TINTA);
    static const int ORD[3] = {1, 0, 2};
    for (int q = 0; q < 3; q++) {
        int i = ORD[q];
        pin_m[i].meta = 1;
        muelle(&pin_m[i], 0.25f, 0.7f);
        float d[8], x = PX[i], y = PY[i];
        int n = discos(pin[i] > 0 ? pin[i] : 0, d, 8);
        if (!n) { circulo(x, y, 10, HIERRO); circulo(x, y, 8, PANEL2); continue; }
        float ant = 0;
        for (int k = 0; k < n; k++) {
            float r = (d[k] >= 20 ? 33 : d[k] >= 10 ? 26 : d[k] >= 5 ? 20 : d[k] >= 2.5f ? 16 : 12) * pin_m[i].v;
            if (d[k] == ant) r -= 3;                        // el segundo igual se ve por el borde
            ant = d[k];
            circulo(x, y, r + 1.5f, TINTA); circulo(x, y, r, RGB(color_disco(d[k])));
            anillo(x, y, r * 0.72f, 1, 0, 360, RGBA(0, 90));
        }
        circulo(x, y, 6, TINTA); circulo(x, y, 4.5f, ACERO);
    }
}
static void lista_discos(float v, char *b, size_t n) {
    float d[12];
    char t[16];
    int c = discos(v, d, 12);
    size_t j = 0;
    b[0] = 0;
    for (int i = 0; i < c; i++) {
        int r = 1;
        while (i + 1 < c && d[i + 1] == d[i]) { i++; r++; }
        if (r > 2) j += snprintf(b + j, j < n ? n - j : 0, "%s%d de %s", j ? " + " : "", r, fmt(d[i], t));
        else for (int k = 0; k < r; k++) j += snprintf(b + j, j < n ? n - j : 0, "%s%s", j ? " + " : "", fmt(d[i], t));
    }
}
static float letraf_ancho_kg(float v, float x, float y) { char b[24], t[24]; snprintf(b, sizeof b, "%s kg", fmt(v, t)); return letra(TIT, x, y, 24, TIZA, DER, 0, b); }
static void serie_arriba(void) {
    const Ejer *e = ejs[ej_i];
    char a[128], b[96], u[40], t[24];
    int n = hechas(ej_i), tot = e->series > n ? e->series : n;
    if (serie_i + 1 > tot) tot = serie_i + 1;
    snprintf(a, sizeof a, "%d/%d · %s", ej_i + 1, n_ejs, e->ej);
    snprintf(b, sizeof b, "SERIE %d DE %d", serie_i + 1, tot);
    if (descanso_fin) { letra(DAT, 12, 20, 13, GRIS, IZQ, 214, a); letra(DAT, 312, 20, 13, TIZA, DER, 0, b); mini_reloj(); }
    else { letra(DAT, 388, 20, 13, serie_i < n ? VERDE : TIZA, DER, 0, b); letra(DAT, 12, 20, 13, GRIS, IZQ, 280, a); }
    Tipo tp = tipo_de(e);
    ultima_txt(e, serie_i + 1, u, sizeof u);
    float py = tp == T_PRIME ? 54 : 62, ps = tp == T_PRIME ? 34 : 40;
    letraf(TIT, 12, py, ps, TIZA, IZQ, 180, "%s REPS", reps_de(e, serie_i));
    if (e->notas[0]) letraf(TIT, 388, py, tp == T_PRIME ? 24 : 26, AMARILLO, DER, 200, strncmp(e->notas, "RIR", 3) ? "%s" : "PARA EN %s", e->notas);
    if (tp == T_PRIME) {
        brazo_prime();
        static const int ORD[3] = {2, 0, 1}, NUM[3] = {1, 2, 3};
        for (int k = 0; k < 3; k++) {
            int i = ORD[k];
            float y = 66 + k * 51;
            bool on = pin[i] > 0;
            redondo(188, y, 200, 46, 9, PANEL);
            letraf(DAT, 200, y + 18, 12.5f, on ? AMARILLO : GRIS, IZQ, 0, "PIN %d · %s", NUM[i], NPIN[i]);
            if (on) {
                lista_discos(pin[i], b, sizeof b);
                float w = letraf_ancho_kg(pin[i], 378, y + 34);
                letra(DAT, 200, y + 38, 18, TIZA, IZQ, 170 - w, b);
            } else letra(TXT, 200, y + 38, 15, GRIS, IZQ, 0, "Vacío");
        }
        float x = 12;
        static const char *L[3] = {"medio", "final", "inicio"};
        x += letra(TXT, x, 232, 13, GRIS, IZQ, 0, "Aprieta:") + 7;
        for (int k = 0; k < 3; k++) {
            int i = ORD[k];
            float p = kg > 0 && pin[i] > 0 ? pin[i] / kg : 0;
            x += letra(p > 0 ? DAT : TXT, x, 232, 13, p > 0 ? TIZA : GRIS, IZQ, 0, L[i]) + 5;
            redondo(x, 223, 34, 9, 3, PANEL2);
            if (p > 0) redondo(x, 223, fmaxf(6, 34 * p), 9, 3, AMARILLO);
            x += 43;
        }
        if (u[0]) letraf(TXT, 388, 232, 13, GRIS, DER, 0, "Última: %s", u);
        return;
    }
    dibujar_carga(tp, kg, 200, tp == T_BARRA ? 132 : tp == T_PLACAS ? 136 : 130, tp == T_BARRA ? 1.05f : tp == T_PLACAS ? 0.88f : 1.1f, true);
    if (tp == T_BARRA) {
        float d[12], s = 0, lado = kg / 2;
        int c = discos(lado, d, 12);
        for (int i = 0; i < c; i++) s += d[i];
        lista_discos(lado, a, sizeof a);
        if (kg <= 0) letra(DAT, 200, 206, 17, GRIS, CEN, 0, "Pon el peso");
        else if (lado - s > 0.01f) letraf(DAT, 200, 206, 17, TIZA, CEN, 376, "%s kg por lado: %s y un poco más", fmt(lado, t), a);
        else letraf(DAT, 200, 206, 17, TIZA, CEN, 376, "%s kg por lado: %s", fmt(lado, t), a);
    } else if (kg > 0) letraf(DAT, 200, 206, 17, TIZA, CEN, 376, "%s kg", fmt(kg, t));
    else letra(DAT, 200, 206, 17, GRIS, CEN, 0, "Pon el peso");
    if (u[0]) letraf(TXT, 200, 227, 14, GRIS, CEN, 0, "Última vez: %s", u);
    else letra(TXT, 200, 227, 14, GRIS, CEN, 0, "Sin marca anterior en esta serie");
}

static void empezar_descanso(void) {
    descanso_seg = aj.descanso;
    descanso_ini = ahora_ms();
    descanso_fin = descanso_ini + descanso_seg * 1000ull;
    campana_dada = false;
}
static void tras_guardar(void) {                            // adonde se va despues de una serie
    int s = serie_i + 1 < ejs[ej_i]->series ? ej_i : siguiente_ej(ej_i);
    if (s < 0) { descanso_fin = 0; ir(&P_FIN); return; }
    empezar_descanso();
    ej_i = s;
    serie_i = hechas(s);
    ir(&P_DESCANSO);
}
static void guardar(void) {
    const Ejer *e = ejs[ej_i];
    if (kg <= 0 || reps <= 0) { aviso(kg <= 0 ? "Falta el peso" : "Faltan las reps"); sonido(S_MAL); return; }
    Serie s[8];
    int n = series_de(ses_dia, e->ej, s, 8);
    bool nueva = serie_i >= n;
    float antes = mejor_rm(e->ej, ses_dia), hoy_ = 0;
    for (int i = 0; i < n; i++) if (i != serie_i) hoy_ = fmaxf(hoy_, rm1(s[i].kg, s[i].reps));
    char nota[200] = "";
    if (n && s[0].nota) snprintf(nota, sizeof nota, "%s", s[0].nota);
    if (nueva) serie_i = n++;
    s[serie_i].kg = kg; s[serie_i].reps = reps; s[serie_i].rir = rir;
    guardar_series(ses_dia, sesiones[ses_i], e->ej, s, n, nota);
    if (tipo_de(e) == T_PRIME && !pin_mano) pines_guardar(e->ej, serie_i + 1, NULL);
    if (!sesion_t0 && ses_dia == hoy()) sesion_t0 = ahora_ms();
    guardada_ej = ej_i; guardada_serie = serie_i;
    if (!nueva) {
        aviso("Serie corregida");
        sonido(S_BIEN);
        serie_i = hechas(ej_i);
        if (serie_i < e->series) ir(&P_SERIE); else ir(&P_MAPA);
        return;
    }
    float r = rm1(kg, reps);
    if (antes > 0 && r > antes && r > hoy_) {
        char b[24];
        record_kg = r; record_antes = antes;
        snprintf(record_ej, sizeof record_ej, "%s", e->ej);
        snprintf(record_txt, sizeof record_txt, "%s × %d", fmt(kg, b), reps);
        ir(&P_RECORD);
        return;
    }
    sonido(S_BIEN);
    polvo(200, 130, 16, 1.6f, true);
    tras_guardar();
}
static void cambia_kg(float v) {
    if (v < 0) v = 0;
    if (v > 999) v = 999;
    v = roundf(v * 100) / 100;
    if (v == kg) return;
    kg = v;
    cargar_visual(true);
}
static void kg_escrito(float v) { cambia_kg(v); }
static void borrar_ok(int i) {
    if (i != 1) return;
    Serie s[8];
    int n = series_de(ses_dia, ejs[ej_i]->ej, s, 8);
    char nota[200];
    snprintf(nota, sizeof nota, "%s", s[0].nota ? s[0].nota : "");
    guardar_series(ses_dia, sesiones[ses_i], ejs[ej_i]->ej, s, n - 1, nota);
    aviso("Serie borrada");
    ir(&P_MAPA);
}
static void serie_abajo(void) {
    const Ejer *e = ejs[ej_i];
    float q, paso = tipo_de(e) == T_MANCUERNA ? 1 : 2.5f;
    bool prime = e->prime;
    char t[24], pt[24];
    int n = hechas(ej_i);
    redondo(8, 6, 304, 72, 11, PANEL);
    for (int d = -1; d <= 1; d += 2) {
        float x = d < 0 ? 14 : 244;
        if (zona_repite(x, 11, 62, 62, &q)) { cambia_kg(kg + d * paso); foco = 0; }
        redondo(x + q * 1.5f, 11 + q * 1.5f, 62 - q * 3, 62 - q * 3, 9, q > 0.3f ? PANEL3 : PANEL2);
        letra(TIT, x + 31, 41, 30, TIZA, CEN, 0, d < 0 ? "−" : "+");
        letra(DAT, x + 31, 63, 14, GRIS, CEN, 0, fmt(paso, pt));
    }
    if (zona(80, 8, 160, 68, &q)) pedir_numero("Peso", "kg", kg > 0 ? kg : NADA_F, true, 0.5f, 999, kg_escrito);
    float yy = (prime ? 57 : 62) + q * 2, w = letra(TIT, 150, yy, 56, kg > 0 ? TIZA : GRIS, CEN, 132, fmt(kg, t));
    letra(DAT, 154 + w / 2, yy, 17, GRIS, IZQ, 0, "kg");
    if (prime) letra(DAT, 160, 73, 12.5f, AMARILLO, CEN, 0, "en cada brazo");

    letra(DAT, 12, 97, 13, GRIS, IZQ, 0, "REPS");
    if (prime) tecla(222, 97, "X", "Mover pines");
    else if (n > 1 && serie_i == n - 1) tecla(222, 97, "Y", "Borrar serie");
    int lo = atoi(reps_de(e, serie_i)), hi = strchr(reps_de(e, serie_i), '-') ? atoi(strchr(reps_de(e, serie_i), '-') + 1) : lo, b0 = lo > 3 ? lo - 3 : 1;
    if (reps < b0) b0 = reps < 1 ? 1 : reps;
    if (reps > b0 + 9) b0 = reps - 9;
    for (int i = 0; i < 10; i++) {
        int r = b0 + i;
        snprintf(t, sizeof t, "%d", r);
        if (ficha(10 + (i % 5) * 61, 103 + (i / 5) * 34, 56, 30, r == reps, r >= lo && r <= hi, 21, t)) { reps = r; foco = 1; }
    }
    letra(DAT, 12, 183, 13, GRIS, IZQ, 0, "RIR");
    for (int i = 0; i < 5; i++) {
        snprintf(t, sizeof t, i < 4 ? "%d" : "4+", i);
        if (ficha(10 + i * 33, 187, 29, 30, i == rir, false, 19, t)) { rir = i; foco = 2; }
    }
    bool ok = boton(180, 176, 132, 41, (Estilo){VERDE, TINTA, 28, TIT}, serie_i < n ? "CORREGIR" : "HECHA", serie_i < n ? NULL : "A");
    static const float F[3][4] = {{8, 6, 304, 72}, {6, 99, 308, 71}, {6, 183, 170, 38}};
    cursor(3, F[foco][0], F[foco][1], F[foco][2], F[foco][3], 10);
    { float x = 12; x += tecla(x, 234, "L / R", "Otra serie"); tecla(x, 234, "B", "Mapa"); };

    if (repite(KEY_UP)) foco = foco ? foco - 1 : 0;
    if (repite(KEY_DOWN)) foco = foco < 2 ? foco + 1 : 2;
    int d = repite(KEY_RIGHT) ? 1 : repite(KEY_LEFT) ? -1 : 0;
    if (d) {
        if (foco == 0) cambia_kg(kg + d * paso);
        else { if (foco == 1) reps = reps + d < 1 ? 1 : reps + d > 50 ? 50 : reps + d; else rir = (rir + d + 5) % 5; sonido(S_TOQUE); }
    }
    if (pulsa(KEY_A)) { ok = true; pulsar_en(240, 200); }
    if (pulsa(KEY_L) && serie_i > 0) { serie_i--; ir(&P_SERIE); }
    else if (pulsa(KEY_R)) { if (serie_i < n && serie_i < 7) { serie_i++; ir(&P_SERIE); } else { aviso("Primero apunta esta serie"); } }
    else if (pulsa(KEY_X) && prime) ir(&P_PINES);
    else if (pulsa(KEY_Y) && n > 1 && serie_i == n - 1) { static const char *O[2] = {"No, dejarla", "Sí, borrarla"}; elegir("¿Borrar esta serie?", O, 2, 0, borrar_ok); }
    else if (pulsa(KEY_B)) ir(&P_MAPA);
    else if (ok) guardar();
}
const Pantalla P_SERIE = {serie_arriba, serie_abajo, serie_entrar, 3, M_ENTRENO};

// ---------- mover pines ----------
static float alto_pin(float v) { return v >= 20 ? 27 : v >= 10 ? 21 : v >= 5 ? 16 : v >= 2.5f ? 13 : 10; }
static int psel = 1;                        // pin elegido (indice en pin[])
static struct { bool va; float kg; int de; } mano; // disco cogido con el lapiz; de: pin del que sale, -1 si es nuevo
static const int PORD[3] = {2, 0, 1};
static void pines_cambio(void) {
    kg = pin[0] + pin[1] + pin[2];
    pin_mano = true;
    float p[3] = {pin[0], pin[1], pin[2]};
    pines_guardar(ejs[ej_i]->ej, serie_i + 1, p);
}
static void meter(int i, float v) { pin[i] += v; pin_m[i].vel += 0.35f; sonido(sonido_disco(v)); golpe(1); pines_cambio(); }
static void sacar(int i, float v) { pin[i] = fmaxf(0, pin[i] - v); pin_m[i].vel -= 0.2f; sonido(S_TOQUE); pines_cambio(); }
static void pines_entrar(void) { mano.va = false; for (int i = 0; i < 3; i++) if (pin[i] < 0) pin[i] = 0; }
static void pines_abajo(void) {
    static const char *N[3] = {"MEDIO", "FINAL", "INICIO"};
    static const float D[4] = {20, 10, 5, 2.5f}, RD[4] = {21, 19, 17, 15};
    char t[24];
    letra(BOT, 12, 22, 16, TIZA, IZQ, 0, "MOVER PINES");
    letraf(DAT, 308, 22, 14, AMARILLO, DER, 0, "%s kg en cada brazo", fmt(kg, t));
    bool toca = en.toca && !en.tocaba && !ui_quieto, suelta = !en.toca && en.tocaba && !ui_quieto;
    int encima = -1;
    for (int k = 0; k < 3; k++) {
        int i = PORD[k];
        float x = 10 + k * 102;
        bool d = en.x >= x && en.x < x + 96 && en.y >= 32 && en.y < 136;
        if (d) encima = i;
        tarjeta(x, 32, 96, 104, 10, mano.va && d ? PANEL2 : PANEL, i == psel ? AMARILLO : 0, 2.5f);
        letraf(DAT, x + 48, 50, 12.5f, i == psel ? AMARILLO : GRIS, CEN, 0, "PIN %d · %s", i + 1, N[i]);
        redondo(x + 14, 80, 70, 5, 2, ACERO);
        float v[8], xx = x + 20;
        int n = discos(pin[i], v, 8);
        float f = n > 4 ? 4.0f / n : 1;
        for (int q = 0; q < n; q++) { float w = (v[q] >= 10 ? 13 : 9) * 0.8f * f, h = alto_pin(v[q]); redondo(xx, 82.5f - h, w, 2 * h, 2, RGB(color_disco(v[q]))); xx += w + 1.5f; }
        letraf(BOT, x + 48, 128, 19, pin[i] > 0 ? TIZA : GRIS, CEN, 0, "%s kg", fmt(pin[i], t));
        if (toca && d) { psel = i; if (n) mano = (typeof(mano)){true, v[n - 1], i}; sonido(S_TOQUE); }
    }
    letra(TXT, 12, 154, 13, GRIS, IZQ, 196, "Toca o arrastra un disco a su pin");
    for (int i = 0; i < 4; i++) {
        float x = 34 + i * 49;
        circulo(x, 181, RD[i], RGB(color_disco(D[i])));
        letra(DAT, x, 187, 16, D[i] == 5 ? TINTA : TIZA, CEN, 0, fmt(D[i], t));
        if (toca && fabsf(en.x - x) < 24 && fabsf(en.y - 181.0f) < 24) { mano = (typeof(mano)){true, D[i], -1}; sonido(S_TOQUE); }
    }
    if (suelta && mano.va) {
        bool quieto = mano.de < 0 && en.y > 150;            // solo lo ha tocado: va al pin elegido
        if (mano.de < 0) { if (encima >= 0) { psel = encima; meter(encima, mano.kg); } else if (quieto) meter(psel, mano.kg); }
        else if (encima != mano.de) { sacar(mano.de, mano.kg); if (encima >= 0) { psel = encima; meter(encima, mano.kg); } }
        mano.va = false;
    }
    if (!en.toca) mano.va = false;
    float p[3], q;
    prime_reparto(ejs[ej_i]->ej, serie_i + 1, kg, p);
    bool volver = zona(212, 142, 98, 56, &q);
    redondo(212 + q, 142 + q * 2, 98 - 2 * q, 56 - 2 * q, 9, PANEL2);
    letra(TXT, 261, 164, 14, TIZA, CEN, 0, "Reparto normal");
    int m = kg > 0 ? (int)lroundf(p[0] * 100 / kg) : 0;
    letraf(BOT, 261, 185, 18, pin_mano ? AMARILLO : GRIS, CEN, 0, "%d / %d", m, kg > 0 ? 100 - m : 0);
    bool listo = boton(10, 205, 300, 28, (Estilo){VERDE, TINTA, 21, TIT}, "LISTO", "A") || pulsa(KEY_A | KEY_B | KEY_X);
    if (volver || pulsa(KEY_Y)) { pines_guardar(ejs[ej_i]->ej, serie_i + 1, NULL); poner_pines(); sonido(S_DISCO2); }
    if (repite(KEY_RIGHT)) psel = psel == 2 ? 0 : 1;
    if (repite(KEY_LEFT)) psel = psel == 1 ? 0 : 2;
    if (repite(KEY_UP)) meter(psel, 2.5f);
    if (repite(KEY_DOWN) && pin[psel] > 0) sacar(psel, 2.5f);
    if (mano.va) { int i = mano.kg >= 20 ? 0 : mano.kg >= 10 ? 1 : mano.kg >= 5 ? 2 : 3; circulo(en.x, en.y, RD[i] + 4, RGBA(0, 90)); circulo(en.x, en.y, RD[i] + 2, RGB(color_disco(mano.kg))); letra(DAT, en.x, en.y + 6, 16, mano.kg == 5 ? TINTA : TIZA, CEN, 0, fmt(mano.kg, t)); }
    if (listo) { no_recargar = true; ir(&P_SERIE); }
}
const Pantalla P_PINES = {serie_arriba, pines_abajo, pines_entrar, 4, M_ENTRENO};

// ---------- descanso ----------
static void descanso_arriba(void) {
    const Ejer *e = ejs[ej_i];
    int f = falta(), t = descanso_seg;
    char a[40], b[96], u[40];
    snprintf(a, sizeof a, "%d/%d", ej_i + 1, n_ejs);
    bool ya = f <= 0;
    hud(ya ? "¡A POR ELLA!" : "DESCANSO", a);
    float p = t > 0 ? fminf(1, fmaxf(0, ((s64)descanso_fin - (s64)ahora_ms()) / (t * 1000.0f))) : 0;
    float r = 76 + (ya ? sinf(cuadro * 0.2f) * 3 : 0);
    if (ya) circulo(104, 132, r + 8, AMARILLO);
    anillo(104, 132, r, 15, 0, 360, ya ? AMARILLO : PANEL2);
    if (!ya) anillo(104, 132, r, 15, 0, 360 * p, f <= 10 ? ROJO : AMARILLO);
    if (ya) { letra(TIT, 104, 146, 46, TINTA, CEN, 0, "¡YA!"); letraf(DAT, 104, 168, 14, TINTA, CEN, 0, "+%d:%02d", -f / 60, -f % 60); }
    else { letraf(TIT, 104, 148, f <= 10 ? 56 : 50, TIZA, CEN, 0, "%d:%02d", f / 60, f % 60); letraf(TXT, 104, 168, 14, GRIS, CEN, 0, "de %d:%02d", t / 60, t % 60); }
    letra(DAT, 206, 62, 13, AMARILLO, IZQ, 0, "SIGUE");
    float y = 0;
    if (ej_i != guardada_ej) y = parrafo(TIT, 206, 88, 21, TIZA, 184, 22, 2, e->ej) - 88;
    else letraf(TIT, 206, 94, 30, TIZA, IZQ, 184, "Serie %d de %d", serie_i + 1, e->series);
    ultima_txt(e, serie_i + 1, u, sizeof u);
    Serie s[8];
    int n = ultima_vez(e->ej, ses_dia, s, 8);
    float k = 0;
    for (int i = 0; i < n; i++) if (s[i].serie == serie_i + 1) k = s[i].kg;
    letraf(BOT, 206, 118 + y, 19, TIZA, IZQ, 184, "%s reps%s%s", reps_de(e, serie_i), e->notas[0] ? " · " : "", e->notas);
    if (u[0]) letraf(TXT, 206, 138 + y, 14, GRIS, IZQ, 184, "Última vez: %s", u);
    Tipo tp = tipo_de(e);
    if (k > 0 && tp == T_BARRA) { lista_discos(k / 2, b, sizeof b); if (y < 10) letraf(TXT, 206, 156, 13, GRIS, IZQ, 184, "Por lado: %s", b); }
    if (k > 0) dibujar_carga(tp == T_PRIME ? T_BARRA : tp, tp == T_PRIME ? k * 2 : k, 292, 196, 0.5f, false);
}
static void mas_tiempo(int d) {
    s64 f = (s64)descanso_fin + d * 1000;
    if (f < (s64)ahora_ms()) f = ahora_ms();
    descanso_fin = f;
    descanso_seg += d;
    if (descanso_seg < 30) descanso_seg = 30;
    if (descanso_seg > 600) descanso_seg = 600;
    aj.descanso = descanso_seg;                             // la proxima vez, lo mismo
    ajustes_guardar();
    if (f > (s64)ahora_ms()) campana_dada = false;
}
static void descanso_abajo(void) {
    Serie s[8];
    char t[24];
    int n = series_de(ses_dia, ejs[guardada_ej]->ej, s, 8), d = 0;
    redondo(10, 10, 300, 64, 11, PANEL);
    letraf(DAT, 24, 34, 13, VERDE, IZQ, 0, "SERIE %d GUARDADA", guardada_serie + 1);
    if (guardada_serie < n) {
        const Serie *g = &s[guardada_serie];
        letraf(BOT, 24, 61, 24, TIZA, IZQ, 200, g->rir >= 0 ? "%s kg × %d · RIR %d" : "%s kg × %d", fmt(g->kg, t), g->reps, g->rir);
    }
    bool editar = boton(232, 20, 68, 40, (Estilo){PANEL2, TIZA, 16, DAT}, "Editar", NULL);
    if (boton(10, 84, 147, 50, (Estilo){PANEL, TIZA, 25, BOT}, "− 30 s", NULL)) d = -30;
    if (boton(163, 84, 147, 50, (Estilo){PANEL, TIZA, 25, BOT}, "+ 30 s", NULL)) d = 30;
    bool ya = boton(10, 146, 300, 58, (Estilo){VERDE, TINTA, 32, TIT}, "EMPEZAR YA", "A");
    float x = 12; x += tecla(x, 229, "L / R", "± 30 s"); x += tecla(x, 229, "Y", "Editar"); tecla(x, 229, "B", "Mapa");
    if (pulsa(KEY_L)) d = -30;
    if (pulsa(KEY_R)) d = 30;
    if (d) { mas_tiempo(d); sonido(S_DISCO4); }
    if (pulsa(KEY_A)) { ya = true; pulsar_en(160, 170); }
    if (editar || pulsa(KEY_Y)) { ej_i = guardada_ej; serie_i = guardada_serie; ir(&P_SERIE); }
    else if (ya) { descanso_fin = 0; ir(&P_SERIE); }
    else if (pulsa(KEY_B)) ir(&P_MAPA);
}
const Pantalla P_DESCANSO = {descanso_arriba, descanso_abajo, NULL, 4, M_ENTRENO};

// ---------- record ----------
static u32 rec_ini;
static void record_entrar(void) { rec_ini = cuadro; sonido(S_RECORD); golpe(6); empezar_descanso(); }
static void record_arriba(void) {
    u32 c = cuadro - rec_ini;
    caja(-8, -8, 416, 256, AMARILLO);
    for (int i = 0; i < 16; i++) {
        float a = i * 0.3927f + c * 0.006f;
        triangulo(200, 120, 200 + 420 * cosf(a), 120 + 420 * sinf(a), 200 + 420 * cosf(a + 0.2f), 120 + 420 * sinf(a + 0.2f), RGB(0xFFD65C));
    }
    float k = c < 14 ? 1 + (14 - c) * 0.05f : 1 + sinf(c * 0.12f) * 0.015f;
    letra(TIT, 200, 84, 82 * k, TINTA, CEN, 0, "¡RÉCORD!");
    float d[3] = {20, 10, 5};
    discos_barra(200, 146 - fabsf(sinf(c * 0.09f)) * 7, d, 3, 0.8f, 150, 46, false);
    letra(BOT, 200, 221, 21, TINTA, CEN, 376, record_ej);
    if (c % 14 == 4 && c < 90) polvo(azar(60, 340), 60, 8, 2, true);
}
static void record_abajo(void) {
    char a[24], b[24];
    letra(DAT, 160, 32, 14, GRIS, CEN, 0, "1RM ESTIMADO");
    letraf(TIT, 160, 88, 58, TIZA, CEN, 300, "%s kg", fmt(record_kg, a));
    redondo(10, 110, 147, 66, 11, PANEL);
    letra(DAT, 22, 132, 13, GRIS, IZQ, 0, "TU MEJOR 1RM");
    letraf(TIT, 22, 164, 28, TIZA, IZQ, 126, "%s kg", fmt(record_antes, b));
    redondo(163, 110, 147, 66, 11, PANEL);
    letra(DAT, 175, 132, 13, AMARILLO, IZQ, 0, "HOY");
    letra(TIT, 175, 164, 28, TIZA, IZQ, 126, record_txt);
    if (boton(10, 188, 300, 42, (Estilo){VERDE, TINTA, 25, TIT}, "SEGUIR", "A") || pulsa(KEY_A | KEY_B)) {
        u64 i = descanso_ini, f = descanso_fin;
        tras_guardar();
        if (descanso_fin) { descanso_ini = i; descanso_fin = f; }   // el descanso cuenta desde la serie
    }
}
const Pantalla P_RECORD = {record_arriba, record_abajo, record_entrar, 4, M_ENTRENO};

// ---------- fin ----------
static float vols[6], sube[6];
static int n_vols, sens_e, sens_r, fin_series, fin_min;
static float fin_vol, fin_dif;
static bool hay_dif;
static void fin_entrar(void) {
    const char *s = sesiones[ses_i];
    int d = ses_dia;
    n_vols = 0;
    fin_vol = volumen(d, s, &fin_series);
    fin_min = sesion_t0 ? (int)((ahora_ms() - sesion_t0) / 60000) + 1 : 0;
    float v[6];
    for (int k = 0; k < 6 && d; k++) { v[n_vols++] = volumen(d, s, NULL); d = ultimo_dia_sesion(s, d); }
    for (int i = 0; i < n_vols; i++) { vols[i] = v[n_vols - 1 - i]; sube[i] = 0; }
    hay_dif = n_vols > 1 && v[1] > 0 && siguiente_ej(0) < 0;     // a medias no es justo comparar
    fin_dif = hay_dif ? (v[0] - v[1]) * 100 / v[1] : 0;
    const Dia *x = dia_diario(ses_dia);
    float a = num(x->v[D_SENS_E]), b = num(x->v[D_RECUP]);
    sens_e = a > 0 ? (int)a : 0;
    sens_r = b > 0 ? (int)b : 0;
    descanso_fin = 0;
    sonido_kit(0);
    sonido(S_BIEN);
    polvo(200, 90, 40, 2.4f, true);
}
static void fin_arriba(void) {
    char a[48], b[32], t[24];
    snprintf(a, sizeof a, "%s TERMINADO", sesiones[ses_i]);
    if (fin_min) { if (fin_min >= 60) snprintf(b, sizeof b, "%d H %02d MIN", fin_min / 60, fin_min % 60); else snprintf(b, sizeof b, "%d MIN", fin_min); }
    else snprintf(b, sizeof b, "%d SERIES", fin_series);
    hud(a, b);
    static float cuenta;
    cuenta += (fin_vol - cuenta) * 0.12f;
    if (fabsf(fin_vol - cuenta) < 2) cuenta = fin_vol;
    letraf(TIT, 11, 84, 62, TIZA, IZQ, 240, "%s kg", miles(cuenta, t));
    letraf(TXT, 12, 106, 15, GRIS, IZQ, 0, "movidos en %d series", fin_series);
    if (hay_dif) {
        redondo(262, 46, 126, 34, 8, fin_dif >= 0 ? VERDE : PANEL2);
        letraf(BOT, 325, 70, 19, fin_dif >= 0 ? TINTA : TIZA, CEN, 116, "%s%d %% volumen", fin_dif >= 0 ? "+" : "−", (int)lroundf(fabsf(fin_dif)));
    }
    letraf(DAT, 12, 146, 13, GRIS, IZQ, 376, "ÚLTIMOS %d %s", n_vols, sesiones[ses_i]);
    float m = 1;
    for (int i = 0; i < n_vols; i++) m = fmaxf(m, vols[i]);
    for (int i = 0; i < n_vols; i++) {
        sube[i] += (vols[i] / m * 68 - sube[i]) * (0.1f + 0.02f * i);
        redondo(12 + i * 64, 226 - sube[i], 56, sube[i], 5, i == n_vols - 1 ? AMARILLO : PANEL2);
    }
}
static void fin_guardar(void) {
    char e[32], b[8];
    if (!fin_series) return;
    const Dia *d = dia_diario(ses_dia);
    titulo(sesiones[ses_i], e, sizeof e);
    if (strcmp(d->v[D_TIPO], "Entreno")) guardar_campo(ses_dia, D_TIPO, "Entreno");
    if (strcmp(dia_diario(ses_dia)->v[D_ENTRENO], e)) guardar_campo(ses_dia, D_ENTRENO, e);
    snprintf(b, sizeof b, "%d", sens_e);
    if (sens_e && strcmp(dia_diario(ses_dia)->v[D_SENS_E], b)) guardar_campo(ses_dia, D_SENS_E, b);
    snprintf(b, sizeof b, "%d", sens_r);
    if (sens_r && strcmp(dia_diario(ses_dia)->v[D_RECUP], b)) guardar_campo(ses_dia, D_RECUP, b);
}
static void fin_abajo(void) {
    char t[4] = "1";
    static int f;
    letra(TIT, 12, 28, 22, TIZA, IZQ, 0, "¿CÓMO HA IDO?");
    for (int j = 0; j < 2; j++) {
        float y = 38 + j * 62;
        int *v = j ? &sens_r : &sens_e;
        letra(DAT, 12, y + 10, 14, GRIS, IZQ, 0, j ? "Recuperación / sueño" : "Entreno");
        for (int i = 1; i <= 5; i++) { t[0] = '0' + i; if (ficha(10 + (i - 1) * 61, y + 18, 56, 36, *v == i, false, 23, t)) { *v = i; f = j; } }
    }
    cursor(4, 6, 38 + f * 62 + 14, 308, 44, 9);
    bool a = boton(10, 166, 300, 44, (Estilo){VERDE, TINTA, 24, TIT}, "GUARDAR Y SINCRONIZAR", "A");
    float x = 12; x += tecla(x, 232, "B", "Guardar sin subir"); tecla(x, 232, "X", "Volver al mapa");
    if (repite(KEY_UP)) f = 0;
    if (repite(KEY_DOWN)) f = 1;
    int *v = f ? &sens_r : &sens_e, d = repite(KEY_RIGHT) ? 1 : repite(KEY_LEFT) ? -1 : 0;
    if (d) { *v = *v + d < 1 ? 1 : *v + d > 5 ? 5 : *v + d; sonido(S_TOQUE); }
    if (pulsa(KEY_A)) { a = true; sonido(S_TOQUE); }
    if (pulsa(KEY_X)) ir(&P_MAPA);
    else if (a) { fin_guardar(); sinc_al_entrar = true; ir(&P_SINC); }
    else if (pulsa(KEY_B)) { fin_guardar(); aviso("Guardado en la SD"); ir(&P_INICIO); }
}
const Pantalla P_FIN = {fin_arriba, fin_abajo, fin_entrar, 5, M_MENU};
