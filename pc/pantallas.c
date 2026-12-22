// Simulador: corre un guion y guarda capturas. guion: "fotogramas N", "toca x y", "arrastra x y x y", "tecla A", "foto nombre", "texto ...", "min N"
#include <cairo/cairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include "../include/app.h"
#include "../include/sinc.h"
extern cairo_t *cr; extern u64 reloj_pc; extern int hoy_pc, limite_w; extern char teclado_pc[256];
static cairo_surface_t *S;
void sonido(Sonido s) { static const char *N[] = {"toque", "disco0", "disco1", "disco2", "disco3", "disco4", "bien", "mal", "fin", "record"}; if (getenv("OIR")) printf("  son: %s\n", N[s]); }
void sonido_kit(int k) { (void)k; }
void musica(Musica m) { (void)m; }
static void cuadro_(void) {
    reloj_pc += 17;
    app_paso();
    if (sinc_recoger()) { }
    cairo_save(cr); cairo_rectangle(cr, 0, 0, 400, 240); cairo_clip(cr); limite_w = 400; ui_dx = ui_dy = 0; caja(0, 0, 400, 240, TINTA); app_arriba(); cairo_restore(cr);
    cairo_save(cr); cairo_rectangle(cr, 0, 240, 400, 240); cairo_set_source_rgb(cr, 0, 0, 0); cairo_fill(cr); cairo_translate(cr, 40, 240); cairo_rectangle(cr, 0, 0, 320, 240); cairo_clip(cr); limite_w = 320; caja(0, 0, 320, 240, TINTA); app_abajo(); cairo_restore(cr);
    app_tras_dibujar();
    en.tocaba = en.toca; en.baja = en.repite = 0;
}
static void n_cuadros(int n) { while (n--) cuadro_(); }
int main(int c, char **v) {
    char l[256], a[200]; int x, y, z, w;
    (void)c;
    curl_global_init(CURL_GLOBAL_ALL);
    snprintf(dir_app, sizeof dir_app, "%s", v[1]);
    S = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 400, 480); cr = cairo_create(S);
    hoy_pc = dia_de("2026-12-23"); reloj_pc = 18 * 3600000ull;
    red_lista = true;
    app_iniciar();
    FILE *g = fopen(v[2], "r");
    while (fgets(l, sizeof l, g)) {
        if (sscanf(l, "fotogramas %d", &x) == 1) n_cuadros(x);
        else if (sscanf(l, "min %d", &x) == 1) reloj_pc += x * 60000ull;
        else if (sscanf(l, "seg %d", &x) == 1) reloj_pc += x * 1000ull;
        else if (sscanf(l, "arrastra %d %d %d %d", &x, &y, &z, &w) == 4) { en.x = x; en.y = y; en.toca = true; n_cuadros(3); for (int i = 1; i < 9; i++) { en.x = x + (z - x) * i / 8; en.y = y + (w - y) * i / 8; cuadro_(); } if (strstr(l, "foto")) { cairo_surface_write_to_png(S, "arrastre.png"); } en.toca = false; n_cuadros(25); }
        else if (sscanf(l, "toca %d %d", &x, &y) == 2) { en.x = x; en.y = y; en.toca = true; n_cuadros(4); en.toca = false; n_cuadros(30); }
        else if (sscanf(l, "tecla %199s", a) == 1) { static const char *N[] = {"A", "B", "SELECT", "START", "DER", "IZQ", "ARR", "ABA", "R", "L", "X", "Y"}; for (int i = 0; i < 12; i++) if (!strcmp(a, N[i])) en.baja = 1u << i; n_cuadros(30); }
        else if (sscanf(l, "texto %199[^\n]", a) == 1) snprintf(teclado_pc, 256, "%s", a);
        else if (sscanf(l, "foto %199s", a) == 1) { char f[220]; snprintf(f, 220, "%s.png", a); cairo_surface_write_to_png(S, f); printf("[%s]\n", a); }
    }
    return 0;
}
