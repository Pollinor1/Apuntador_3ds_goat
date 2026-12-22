#include "app.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const Pantalla *pant;
static const Pantalla *vieja;
static Muelle paso_p;                       // 0 = recien entrada, 1 = en su sitio
static float sentido = 1;
u32 cuadro;
bool salir_app;
static float temblor;


static struct { char titulo[64]; char op[9][64]; int n, sel; AlElegir f; } sel;
static struct { char titulo[64], unidad[12], t[12]; bool dec, nuevo; float min, max; AlNumero f; } num_;
static struct { char titulo[64]; char b[200]; AlTexto f; } txt_;
static enum { C_NADA, C_ELEGIR, C_NUMERO, C_TEXTO } capa;
static Muelle capa_m;
static char aviso_s[96];
static int aviso_t;

float azar(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }

// ---------- navegacion ----------
void ir(const Pantalla *p) {
    if (p == pant) { if (p->entrar) p->entrar(); return; }
    vieja = pant;
    sentido = pant && p->fondo < pant->fondo ? -1 : 1;
    pant = p;
    paso_p = (Muelle){0, 0, 1};
    musica(p->musica);
    if (p->entrar) p->entrar();
}
bool pulsa(u32 k) { return !ui_quieto && (en.baja & k); }
bool repite(u32 k) { return !ui_quieto && ((en.baja | en.repite) & k); }
bool hay_capa(void) { return capa != C_NADA; }

// ---------- polvo y golpes ----------
static struct { float x, y, vx, vy, vida; u32 c; } mota[64];
void polvo(float x, float y, int n, float fuerza, bool color) {
    static const u32 C[4] = {0xFFC629, 0x2F7BE8, 0x2FB865, 0xF4F1E8};
    for (int i = 0; i < 64 && n; i++) if (mota[i].vida <= 0) {
        mota[i].x = x; mota[i].y = y;
        mota[i].vx = azar(-1.6f, 1.6f) * fuerza; mota[i].vy = azar(-2.2f, -0.4f) * fuerza;
        mota[i].vida = azar(0.6f, 1.0f);
        mota[i].c = color ? C[rand() & 3] : 0xF4F1E8;
        n--;
    }
}
void dibujar_polvo(void) {
    for (int i = 0; i < 64; i++) if (mota[i].vida > 0) circulo(mota[i].x, mota[i].y, 2.4f * mota[i].vida + 0.4f, RGBA(mota[i].c, (int)(mota[i].vida * 230)));
}
void golpe(float f) { if (f > temblor) temblor = f; }

// ---------- barra viva ----------
#define MAXD 12
static float viva_kg[MAXD], viva_x[MAXD];   // viva_x: lo que le falta al disco para llegar a su sitio
static bool viva_suena[MAXD];
static int viva_n;
static Muelle viva_b;
u32 color_disco(float kg) { return kg >= 20 ? 0x2F7BE8 : kg >= 10 ? 0x2FB865 : kg >= 5 ? 0xF4F1E8 : kg >= 2.5f ? 0xE5383B : 0x8B93A1; }
int sonido_disco(float kg) { return kg >= 20 ? S_DISCO0 : kg >= 10 ? S_DISCO1 : kg >= 5 ? S_DISCO2 : kg >= 2.5f ? S_DISCO3 : S_DISCO4; }
static float alto(float kg) { return kg >= 20 ? 46 : kg >= 10 ? 36 : kg >= 5 ? 28 : kg >= 2.5f ? 22 : 17; }
static float grueso(float kg) { return kg >= 10 ? 13 : 9; }
void barra_poner(const float *kg, int n) {
    if (n > MAXD) n = MAXD;
    int igual = 0, nuevos = 0;
    while (igual < n && igual < viva_n && viva_kg[igual] == kg[igual]) igual++;
    if (n < viva_n && igual == n) viva_b.vel -= 1.5f;       // se ha quitado un disco: la barra sube
    for (int i = igual; i < n; i++) { viva_kg[i] = kg[i]; viva_x[i] = 46 + 26 * nuevos++; viva_suena[i] = true; }
    viva_n = n;
}
static void barra_paso(void) {
    for (int i = 0; i < viva_n; i++) if (viva_x[i] > 0) {
        viva_x[i] -= 7;
        if (viva_x[i] <= 0) {
            viva_x[i] = 0;
            if (viva_suena[i]) { sonido(sonido_disco(viva_kg[i])); viva_b.vel += 0.6f + viva_kg[i] * 0.09f; golpe(viva_kg[i] >= 20 ? 1.6f : 0.6f); viva_suena[i] = false; }
        }
    }
    muelle(&viva_b, 0.16f, 0.82f);
}
void discos_barra(float cx, float cy, const float *kg, int n, float k, float medio, float agarre, bool viva) {
    if (viva) { kg = viva_kg; n = viva_n; cy += viva_b.v; }
    float total = 0;
    for (int i = 0; i < n; i++) total += grueso(kg[i]) + 2;
    float sitio = medio - agarre * k - 14 * k, kd = total * k > sitio ? sitio / total : k;  // si hay muchos, mas finos
    redondo(cx - medio, cy - 3 * k, 2 * medio, 6 * k, 3 * k, ACERO);
    for (int d = -1; d <= 1; d += 2) {
        float x = cx + d * agarre * k;
        redondo(d > 0 ? x : x - 6 * k, cy - 9 * k, 6 * k, 18 * k, 2, HIERRO);
        x += d * 8 * k;
        for (int i = 0; i < n; i++) {
            float w = grueso(kg[i]) * kd, h = alto(kg[i]) * k, q = x + d * (viva ? viva_x[i] : 0) - (d < 0 ? w : 0);
            redondo(q, cy - h, w, 2 * h, 3 * k, RGB(color_disco(kg[i])));
            caja(q + (d > 0 ? w * 0.62f : w * 0.1f), cy - h + 3 * k, w * 0.28f, 2 * h - 6 * k, RGBA(0, 55));
            x += d * (w + 2 * kd);
        }
        redondo(d > 0 ? x : x - 6 * k, cy - 7 * k, 6 * k, 14 * k, 2, HIERRO);
    }
}

// ---------- que se carga en cada ejercicio ----------
static bool tiene(const char *s, const char *q) {           // sin mirar mayusculas (solo ASCII)
    size_t n = strlen(q);
    for (; *s; s++) {
        size_t i = 0;
        while (i < n && s[i] && ((s[i] | 32) == (q[i] | 32))) i++;
        if (i == n) return true;
    }
    return false;
}
Tipo tipo_de(const Ejer *e) {
    if (e->prime) return T_PRIME;
    if (tiene(e->ej, "multipower") || tiene(e->ej, "peso muerto") || tiene(e->ej, "hack") || tiene(e->ej, "prensa horizontal") || tiene(e->ej, "remo t ") || tiene(e->ej, "(barra")) return T_BARRA;
    if (!strncmp(e->det, "Mancuerna", 9)) return T_MANCUERNA;
    return T_PLACAS;
}
static void mancuerna(float cx, float cy, float kg, float k) {
    float h = (20 + fminf(kg, 50) * 0.5f) * k, w = (16 + fminf(kg, 50) * 0.28f) * k, m = 34 * k;
    redondo(cx - m, cy - 5 * k, 2 * m, 10 * k, 3, ACERO);
    for (int d = -1; d <= 1; d += 2) {
        float x = d > 0 ? cx + m - 4 : cx - m + 4 - w;
        redondo(x, cy - h, w, 2 * h, 6 * k, PANEL3);
        redondo(d > 0 ? x + w - 3 : x - 5 * k, cy - h * 0.72f, 8 * k, 1.44f * h, 4 * k, RGB(0x434B58));
        caja(x + 3 * k, cy - h + 6 * k, 3 * k, 2 * h - 12 * k, RGBA(0xFFFFFF, 30));
    }
}
static float placas_v;                      // cuantas placas estan marcadas, con suavidad
static void placas(float cx, float cy, float kg, float k, bool viva) {
    int n = 14;
    float q = kg <= 0 ? 0 : fminf(n, fmaxf(1, kg / 7.0f));
    if (viva) { placas_v += (q - placas_v) * 0.25f; q = placas_v; }
    float w = 92 * k, h = 6.2f * k, y0 = cy - (n * (h + 1.4f * k)) / 2, sube = viva ? viva_b.v * 0.6f : 0;
    caja(cx - w / 2 - 9 * k, y0 - 9 * k, 4 * k, n * (h + 1.4f * k) + 13 * k, PANEL3);
    caja(cx + w / 2 + 5 * k, y0 - 9 * k, 4 * k, n * (h + 1.4f * k) + 13 * k, PANEL3);
    caja(cx - w / 2 - 9 * k, y0 - 11 * k, w + 18 * k, 4 * k, PANEL3);
    caja(cx - 1.5f * k, y0 - 8 * k, 3 * k, 9 * k, ACERO);
    for (int i = 0; i < n; i++) {
        bool on = i < (int)(q + 0.5f);
        float y = y0 + i * (h + 1.4f * k) + (on ? sube : 0);
        redondo(cx - w / 2, y, w, h, 1.5f * k, on ? AMARILLO : PANEL2);
        if (on && i == (int)(q + 0.5f) - 1) { circulo(cx + w / 2 - 12 * k, y + h / 2, 4 * k, ROJO); caja(cx + w / 2 - 12 * k, y + h / 2 - 1.2f * k, 26 * k, 2.4f * k, ROJO); }
    }
}
void dibujar_carga(Tipo t, float kg, float cx, float cy, float k, bool viva) {
    float d[MAXD];
    if (t == T_MANCUERNA) mancuerna(cx, cy + (viva ? viva_b.v : 0), kg, k * 1.25f);
    else if (t == T_PLACAS) placas(cx, cy, kg, k, viva);
    else {
        int n = discos(kg / 2, d, MAXD);
        discos_barra(cx, cy, d, n, k, 150 * k, 46, viva);
    }
}

// ---------- piezas ----------
void hud(const char *i, const char *d) {
    float w = d ? letra(DAT, 388, 20, 13, GRIS, DER, 0, d) : 0;
    letra(DAT, 12, 20, 13, GRIS, IZQ, 366 - w, i);
}
void trozos(float x, float y, float w, float h, int n, int hechos, u32 c) {
    float g = 3, a = (w - g * (n - 1)) / n;
    for (int i = 0; i < n; i++) redondo(x + i * (a + g), y, a, h, 3, i < hechos ? c : PANEL2);
}
void aviso(const char *s) { snprintf(aviso_s, sizeof aviso_s, "%s", s); aviso_t = 100; }

// ---------- capas ----------
static void abrir(int c) { capa = c; capa_m = (Muelle){0, 0, 1}; }
void elegir(const char *t, const char *const *op, int n, int puesta, AlElegir f) {
    snprintf(sel.titulo, sizeof sel.titulo, "%s", t);
    sel.n = n > 9 ? 9 : n;
    for (int i = 0; i < sel.n; i++) snprintf(sel.op[i], sizeof sel.op[0], "%s", op[i]);
    sel.sel = puesta >= 0 && puesta < sel.n ? puesta : 0;
    sel.f = f;
    abrir(C_ELEGIR);
}
void pedir_numero(const char *t, const char *u, float v, bool dec, float min, float max, AlNumero f) {
    snprintf(num_.titulo, sizeof num_.titulo, "%s", t);
    snprintf(num_.unidad, sizeof num_.unidad, "%s", u);
    num_.t[0] = 0;
    if (v != NADA_F) { char b[24]; snprintf(num_.t, sizeof num_.t, "%s", fmt(v, b)); }
    num_.dec = dec; num_.nuevo = true; num_.min = min; num_.max = max; num_.f = f;
    abrir(C_NUMERO);
}
void pedir_texto(const char *t, const char *i, AlTexto f) {
    snprintf(txt_.titulo, sizeof txt_.titulo, "%s", t);
    snprintf(txt_.b, sizeof txt_.b, "%s", i ? i : "");
    txt_.f = f;
    abrir(C_TEXTO);
}
void app_tras_dibujar(void) {
    if (capa != C_TEXTO) return;
    AlTexto f = txt_.f;
    capa = C_NADA;
    if (teclado(txt_.titulo, txt_.b, sizeof txt_.b)) f(txt_.b);
}
static void capa_elegir(void) {
    int n = sel.n, col = n == 5 && strlen(sel.op[0]) <= 2 ? 5 : 1;
    letra(TIT, 12, 34, 24, TIZA, IZQ, 296, sel.titulo);
    int hecho = -1;
    if (col == 5) {
        for (int i = 0; i < n; i++) if (ficha(10 + i * 61, 66, 56, 92, i == sel.sel, false, 40, sel.op[i])) hecho = i;
        letra(TXT, 12, 182, 14, GRIS, IZQ, 0, "Mal");
        letra(TXT, 308, 182, 14, GRIS, DER, 0, "Genial");
        if (repite(KEY_LEFT) && sel.sel) sel.sel--;
        if (repite(KEY_RIGHT) && sel.sel < n - 1) sel.sel++;
    } else {
        float a = n > 6 ? 158.0f / ((n + 1) / 2) : 164.0f / n, w = n > 6 ? 147 : 300;
        if (a > 48) a = 48;
        for (int i = 0; i < n; i++) {
            float x = n > 6 ? 10 + (i % 2) * 153 : 10, y = 46 + (n > 6 ? i / 2 : i) * a;
            if (ficha(x, y, w, a - 5, i == sel.sel, false, fminf(20, a * 0.52f), sel.op[i])) hecho = i;
        }
        int s = n > 6 ? 2 : 1;
        if (repite(KEY_UP) && sel.sel >= s) sel.sel -= s;
        if (repite(KEY_DOWN) && sel.sel + s < n) sel.sel += s;
        if (s == 2 && repite(KEY_LEFT) && sel.sel % 2) sel.sel--;
        if (s == 2 && repite(KEY_RIGHT) && sel.sel % 2 == 0 && sel.sel + 1 < n) sel.sel++;
    }
    tecla(12, 230, "A", "Elegir");
    tecla(236, 230, "B", "Cancelar");
    if (pulsa(KEY_A)) { hecho = sel.sel; sonido(S_TOQUE); }
    if (hecho >= 0) { AlElegir f = sel.f; capa = C_NADA; f(hecho); }
    else if (pulsa(KEY_B)) capa = C_NADA;
}
static void capa_numero(void) {
    static const char *T[12] = {"7", "8", "9", "4", "5", "6", "1", "2", "3", ",", "0", "<"};
    static const Estilo gris = {PANEL2, TIZA, 26, BOT};
    letra(DAT, 12, 24, 14, GRIS, IZQ, 114, num_.titulo);
    tarjeta(8, 34, 118, 74, 11, PANEL, 0, 0);
    float w = letra(TIT, 66 - (num_.unidad[0] ? 10 : 0), 84, 40, num_.nuevo ? GRIS : TIZA, CEN, 78, num_.t[0] ? num_.t : "-");
    letra(DAT, 66 - 6 + w / 2, 84, 15, GRIS, IZQ, 0, num_.unidad);
    float v = num(num_.t);
    bool vale = v != NADA_F && v >= num_.min && v <= num_.max;
    char a[24], b[24];
    letraf(TXT, 67, 128, 12.5f, vale || !num_.t[0] ? GRIS : ROSA, CEN, 112, "de %s a %s", fmt(num_.min, a), fmt(num_.max, b));
    for (int i = 0; i < 12; i++) {
        if (i == 9 && !num_.dec) continue;
        float x = 134 + (i % 3) * 60, y = 8 + (i / 3) * 49;
        if (!boton(x, y, 56, 43, gris, i == 11 ? "" : T[i], NULL)) { if (i == 11) { linea(x + 22, y + 21, x + 36, y + 21, 3, TIZA); linea(x + 22, y + 21, x + 28, y + 15, 3, TIZA); linea(x + 22, y + 21, x + 28, y + 27, 3, TIZA); } continue; }
        size_t n = strlen(num_.t);
        if (i == 11) { if (num_.nuevo) num_.t[0] = 0; else if (n) num_.t[n - 1] = 0; }
        else {
            if (num_.nuevo) { num_.t[0] = 0; n = 0; }
            char *c = strchr(num_.t, ',');
            if (n < 6 && !(i == 9 && (c || !n)) && !(c && strlen(c) > 2)) { num_.t[n] = T[i][0]; num_.t[n + 1] = 0; }
        }
        num_.nuevo = false;
    }
    bool ok = boton(134, 206, 176, 30, vale ? (Estilo){VERDE, TINTA, 20, TIT} : (Estilo){PANEL2, GRIS, 20, TIT}, "GUARDAR", "A") || pulsa(KEY_A);
    bool no = boton(8, 206, 118, 30, (Estilo){PANEL, TIZA, 17, BOT}, "Cancelar", "B") || pulsa(KEY_B);
    if (ok && vale) { AlNumero f = num_.f; capa = C_NADA; sonido(S_TOQUE); f(v); }
    else if (ok) sonido(S_MAL);
    else if (no) capa = C_NADA;
}

// ---------- fotograma ----------
extern void reloj_paso(void);
void app_iniciar(void) { datos_cargar(); ir(&P_INICIO); vieja = NULL; paso_p.v = 1; }
void app_paso(void) {
    cuadro++;
    ui_paso();
    muelle(&paso_p, 0.2f, 0.66f);
    muelle(&capa_m, 0.24f, 0.66f);
    if (vieja && paso_p.v > 0.995f && fabsf(paso_p.vel) < 0.004f) vieja = NULL;
    temblor *= 0.84f;
    barra_paso();
    for (int i = 0; i < 64; i++) if (mota[i].vida > 0) { mota[i].x += mota[i].vx; mota[i].y += mota[i].vy; mota[i].vy += 0.09f; mota[i].vida -= 0.018f; }
    if (aviso_t) aviso_t--;
    reloj_paso();
    if (en.baja & KEY_SELECT) { static int antes = 2; if (aj.musica) { antes = aj.musica; aj.musica = 0; } else aj.musica = antes; ajustes_guardar(); aviso(aj.musica ? "Música puesta" : "Música quitada"); }
}
static void con_paso(void (*vieja_f)(void), void (*f)(void), float w) {
    float t = paso_p.v;
    if (vieja) { ui_dx = -sentido * w * t; ui_quieto = true; vieja_f(); }
    ui_dx = sentido * w * (1 - t);
    ui_quieto = capa != C_NADA || t < 0.9f;
    f();
    ui_dx = 0;
}
void app_arriba(void) {
    float tx = temblor > 0.3f ? azar(-temblor, temblor) : 0, ty = temblor > 0.3f ? azar(-temblor, temblor) * 0.5f : 0;
    ui_dy = ty;
    con_paso(vieja ? vieja->arriba : NULL, pant->arriba, 400 + tx * 0);
    ui_dy = 0;
    dibujar_polvo();
    if (aviso_t) {
        float k = fminf(1, fminf(aviso_t, 100 - aviso_t) / 10.0f), w = ancho(DAT, 15, aviso_s) + 28;
        redondo(200 - w / 2, 240 - 36 * k, w, 28, 9, VERDE);
        letra(DAT, 200, 240 - 36 * k + 19, 15, TINTA, CEN, 0, aviso_s);
    }
}
void app_abajo(void) {
    bool habia = capa != C_NADA;            // la capa que se abra ahora no debe leer esta misma pulsacion

    con_paso(vieja ? vieja->abajo : NULL, pant->abajo, 320);
    if (habia && capa != C_NADA && capa != C_TEXTO) {
        ui_dy = 240 * (1 - capa_m.v);
        caja(0, 0, 320, 260, TINTA);
        caja(0, 0, 320, 2, PANEL3);
        ui_quieto = capa_m.v < 0.85f;
        if (capa == C_ELEGIR) capa_elegir(); else capa_numero();
        ui_dy = 0;
    }
    ui_quieto = false;
}
