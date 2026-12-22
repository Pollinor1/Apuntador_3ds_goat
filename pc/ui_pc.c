// Las mismas primitivas con cairo, para probar las pantallas en el PC.
#include "../include/ui.h"
#include <cairo/cairo.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
cairo_t *cr;
u64 reloj_pc;
int limite_w = 400;
char teclado_pc[256];
static const char *FAM[F_TOTAL] = {"BCx", "BCb", "BSb", "BSm"};
static void col(u32 c) { cairo_set_source_rgba(cr, (c & 255) / 255.0, ((c >> 8) & 255) / 255.0, ((c >> 16) & 255) / 255.0, (c >> 24) / 255.0); }
void caja(float x, float y, float w, float h, u32 c) { if (w <= 0 || h <= 0) return; col(c); cairo_set_antialias(cr, CAIRO_ANTIALIAS_NONE); cairo_rectangle(cr, x + ui_dx, y + ui_dy, w, h); cairo_fill(cr); cairo_set_antialias(cr, CAIRO_ANTIALIAS_DEFAULT); }
void circulo(float x, float y, float r, u32 c) { if (r <= 0) return; col(c); cairo_new_path(cr); cairo_arc(cr, x + ui_dx, y + ui_dy, r, 0, 7); cairo_fill(cr); }
void triangulo(float a, float b, float c, float d, float e, float f, u32 k) { col(k); cairo_set_antialias(cr, CAIRO_ANTIALIAS_NONE); cairo_move_to(cr, a + ui_dx, b + ui_dy); cairo_line_to(cr, c + ui_dx, d + ui_dy); cairo_line_to(cr, e + ui_dx, f + ui_dy); cairo_fill(cr); cairo_set_antialias(cr, CAIRO_ANTIALIAS_DEFAULT); }
void raya(float x0, float y0, float x1, float y1, float g, u32 c) { col(c); cairo_set_line_width(cr, g); cairo_move_to(cr, x0 + ui_dx, y0 + ui_dy); cairo_line_to(cr, x1 + ui_dx, y1 + ui_dy); cairo_stroke(cr); }
static float mide(Fuente f, float px, const char *s) { cairo_text_extents_t e; cairo_select_font_face(cr, FAM[f], 0, 0); cairo_set_font_size(cr, px); cairo_text_extents(cr, s, &e); return e.x_advance; }
float ancho(Fuente f, float px, const char *s) { return mide(f, px, s); }
float letra(Fuente f, float x, float b, float px, u32 c, Lado l, float max, const char *s) {
    float w = mide(f, px, s);
    if (max > 0 && w > max) { if (max / w < 0.72f) printf("  [encoge %.2f] %s\n", max / w, s); px *= max / w; w = mide(f, px, s); }
    if (l == CEN) x -= w / 2;
    if (l == DER) x -= w;
    if (ui_dx == 0 && (x < -1 || x + w > limite_w + 1)) printf("  [FUERA] %s x=%.0f w=%.0f\n", s, x, w);
    col(c); cairo_move_to(cr, roundf(x + ui_dx), roundf(b + ui_dy)); cairo_show_text(cr, s); cairo_new_path(cr);
    return w;
}
u64 ahora_ms(void) { return reloj_pc; }
int bateria(void) { return 4; }
bool teclado(const char *t, char *b, size_t n) { (void)t; snprintf(b, n, "%s", teclado_pc); return teclado_pc[0]; }
