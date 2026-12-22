#include "ui.h"
#include "sonido.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

Entrada en;
float ui_dx, ui_dy;
bool ui_quieto;
static u32 paso;

void redondo(float x, float y, float w, float h, float r, u32 c) {
    if (w <= 0 || h <= 0) return;
    if (r * 2 > h) r = h / 2;
    if (r * 2 > w) r = w / 2;
    caja(x + r, y, w - 2 * r, h, c);
    caja(x, y + r, r, h - 2 * r, c);
    caja(x + w - r, y + r, r, h - 2 * r, c);
    circulo(x + r, y + r, r, c);
    circulo(x + w - r, y + r, r, c);
    circulo(x + r, y + h - r, r, c);
    circulo(x + w - r, y + h - r, r, c);
}
void tarjeta(float x, float y, float w, float h, float r, u32 fondo, u32 borde, float g) {
    if (borde) { redondo(x, y, w, h, r, borde); redondo(x + g, y + g, w - 2 * g, h - 2 * g, r - g, fondo); }
    else redondo(x, y, w, h, r, fondo);
}
void linea(float x0, float y0, float x1, float y1, float g, u32 c) {
    raya(x0, y0, x1, y1, g, c);
    circulo(x0, y0, g / 2, c);
    circulo(x1, y1, g / 2, c);
}
void anillo(float x, float y, float r, float g, float a0, float a1, u32 c) {
    int n = (int)ceilf((a1 - a0) / 7.5f);
    float in = r - g / 2, ex = r + g / 2;
    for (int i = 0; i < n; i++) {
        float p = (a0 + (a1 - a0) * i / n) * 0.0174533f, q = (a0 + (a1 - a0) * (i + 1) / n) * 0.0174533f;
        float sp = sinf(p), cp = -cosf(p), sq = sinf(q), cq = -cosf(q);
        triangulo(x + in * sp, y + in * cp, x + ex * sp, y + ex * cp, x + ex * sq, y + ex * cq, c);
        triangulo(x + in * sp, y + in * cp, x + ex * sq, y + ex * cq, x + in * sq, y + in * cq, c);
    }
}
void tick(float x, float y, float k, u32 c) {
    linea(x - 4 * k, y, x - k, y + 3.4f * k, 2.4f * k, c);
    linea(x - k, y + 3.4f * k, x + 5 * k, y - 4 * k, 2.4f * k, c);
}
void letraf(Fuente f, float x, float base, float px, u32 c, Lado l, float max, const char *fmt, ...) {
    char b[256];
    va_list v;
    va_start(v, fmt);
    vsnprintf(b, sizeof b, fmt, v);
    va_end(v);
    letra(f, x, base, px, c, l, max, b);
}
float parrafo(Fuente f, float x, float base, float px, u32 c, float max, float salto, int lineas, const char *s) {
    char l[256] = "";
    while (*s) {
        while (*s == ' ') s++;
        size_t n = strcspn(s, " \n");
        char p[256];
        snprintf(p, sizeof p, "%s%s%.*s", l, l[0] ? " " : "", (int)(n > 120 ? 120 : n), s);
        bool cabe = !l[0] || ancho(f, px, p) <= max;
        if (!cabe && lineas > 1) {
            letra(f, x, base, px, c, IZQ, max, l);
            base += salto; lineas--; l[0] = 0;
            continue;
        }
        memcpy(l, p, sizeof l);
        s += n;
        if (*s == '\n') {
            s++;
            if (lineas > 1) { letra(f, x, base, px, c, IZQ, max, l); base += salto; lineas--; l[0] = 0; }
        }
    }
    if (l[0]) letra(f, x, base, px, c, IZQ, max, l);
    return base;
}

void muelle(Muelle *m, float rigidez, float freno) {
    m->vel = (m->vel + (m->meta - m->v) * rigidez) * freno;
    m->v += m->vel;
}

// ---- botones ----
typedef struct { u32 id, visto; Muelle m; } Vivo;
static Vivo vivos[96];
static u32 agarre;                          // boton que tiene el dedo encima
static int aguanta;
static Vivo *vivo(float x, float y, float w) {
    u32 id = ((u32)(x + 512) << 20) ^ ((u32)(y + 512) << 8) ^ (u32)w;
    Vivo *viejo = &vivos[0];
    for (int i = 0; i < 96; i++) {
        if (vivos[i].id == id) { vivos[i].visto = paso; return &vivos[i]; }
        if (vivos[i].visto < viejo->visto) viejo = &vivos[i];
    }
    *viejo = (Vivo){.id = id, .visto = paso};
    return viejo;
}
void ui_paso(void) {
    paso++;
    if (!en.toca && !en.tocaba) agarre = 0;
    aguanta = en.toca && agarre ? aguanta + 1 : 0;
}
static bool dentro(float x, float y, float w, float h) { return en.x >= x && en.x < x + w && en.y >= y && en.y < y + h; }
static bool tocar(float x, float y, float w, float h, float *hundido, bool rep) {
    Vivo *v = vivo(x, y, w);
    bool hecho = false, d = dentro(x, y, w, h);
    if (!ui_quieto) {
        if (en.toca && !en.tocaba && d) { agarre = v->id; aguanta = 0; sonido(S_TOQUE); if (rep) hecho = true; }
        if (agarre == v->id) {
            if (!en.toca) { agarre = 0; if (d && !rep) hecho = true; }      // al soltar, en.x/en.y son los ultimos
            else if (!d) agarre = 0;                                        // sacar el dedo cancela
            else if (rep && aguanta > 24 && aguanta % (aguanta > 90 ? 2 : 5) == 0) hecho = true;
        }
    }
    v->m.meta = agarre == v->id && agarre ? 1 : 0;
    muelle(&v->m, 0.35f, 0.62f);
    if (hundido) *hundido = v->m.v;
    return hecho;
}
bool zona(float x, float y, float w, float h, float *q) { return tocar(x, y, w, h, q, false); }
bool zona_repite(float x, float y, float w, float h, float *q) { return tocar(x, y, w, h, q, true); }
static float pulsa_x = -1, pulsa_y;
void pulsar_en(float x, float y) { pulsa_x = x; pulsa_y = y; sonido(S_TOQUE); }
static void pulsado(float x, float y, float w, float h) {
    if (pulsa_x >= x && pulsa_x < x + w && pulsa_y >= y && pulsa_y < y + h) { vivo(x, y, w)->m.v = 1; pulsa_x = -1; }
}

bool boton(float x, float y, float w, float h, Estilo e, const char *s, const char *k) {
    float q;
    pulsado(x, y, w, h);
    bool r = zona(x, y, w, h, &q);
    float d = q * 3.5f, rd = h > 40 ? 11 : 9;
    redondo(x, y + 3, w, h, rd, RGBA(0, 90));
    redondo(x + d / 2, y + d, w - d, h, rd, e.fondo);
    float cx = x + w / 2, cy = y + d + h / 2, hueco = k ? 13 : 0;
    float m = letra(e.f, cx - hueco, cy + e.px * 0.35f, e.px, e.letra, CEN, w - 20 - hueco * 2, s);
    if (k) { circulo(cx - hueco + m / 2 + 18, cy, 11, e.letra); letra(DAT, cx - hueco + m / 2 + 18, cy + 5, 14, e.fondo, CEN, 0, k); }
    return r;
}
bool ficha(float x, float y, float w, float h, bool puesta, bool marca, float px, const char *s) {
    float q;
    pulsado(x, y, w, h);
    bool r = zona(x, y, w, h, &q);
    float d = q * 3;
    tarjeta(x + d / 2, y + d / 2, w - d, h - d, 7, puesta ? AMARILLO : PANEL, marca && !puesta ? RGB(0x6B5A22) : 0, 1.5f);
    letra(BOT, x + w / 2, y + h / 2 + px * 0.35f, px, puesta ? TINTA : TIZA, CEN, w - 8, s);
    return r;
}
float tecla(float x, float base, const char *k, const char *que) {
    float w = ancho(DAT, 11, k) + 9;
    if (w < 16) w = 16;
    redondo(x, base - 12, w, 16, 8, TIZA);
    letra(DAT, x + w / 2, base, 11, TINTA, CEN, 0, k);
    return w + 5 + letra(TXT, x + w + 5, base, 12.5f, GRIS, IZQ, 0, que) + 12;
}

void cursor(int sitio, float x, float y, float w, float h, float r) {
    static int antes = -1;
    static u32 ultimo;
    static Muelle m[4];
    float v[4] = {x, y, w, h};
    bool salta = antes != sitio || paso > ultimo + 2;
    antes = sitio; ultimo = paso;
    for (int i = 0; i < 4; i++) {
        m[i].meta = v[i];
        if (salta) { m[i].v = v[i]; m[i].vel = 0; } else muelle(&m[i], 0.32f, 0.6f);
    }
    float px = m[0].v, py = m[1].v, pw = m[2].v, ph = m[3].v, g = 2;
    caja(px + r, py, pw - 2 * r, g, AMARILLO); caja(px + r, py + ph - g, pw - 2 * r, g, AMARILLO);
    caja(px, py + r, g, ph - 2 * r, AMARILLO); caja(px + pw - g, py + r, g, ph - 2 * r, AMARILLO);
    anillo(px + r, py + r, r - g / 2, g, 270, 360, AMARILLO); anillo(px + pw - r, py + r, r - g / 2, g, 0, 90, AMARILLO);
    anillo(px + pw - r, py + ph - r, r - g / 2, g, 90, 180, AMARILLO); anillo(px + r, py + ph - r, r - g / 2, g, 180, 270, AMARILLO);
}
