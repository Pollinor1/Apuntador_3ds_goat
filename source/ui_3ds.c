// Dibujo con citro2d y entrada de la consola.
#include "ui_3ds.h"
#include <math.h>
#include <string.h>

static C2D_Font fuentes[F_TOTAL];
static C2D_TextBuf bufer;
static float por_px[F_TOTAL];               // escala para que 1 = 1 pixel de cuerpo
static const char *RUTAS[F_TOTAL] = {"romfs:/titulo.bcfnt", "romfs:/boton.bcfnt", "romfs:/dato.bcfnt", "romfs:/texto.bcfnt"};
static const float CUERPO[F_TOTAL] = {40, 22.67f, 14.67f, 14.67f};     // los puntos de mkbcfnt, a 96 ppp

bool ui_iniciar(void) {
    bufer = C2D_TextBufNew(6000);
    for (int i = 0; i < F_TOTAL; i++) {
        if (!(fuentes[i] = C2D_FontLoad(RUTAS[i]))) return false;
        por_px[i] = C2D_FontGetInfo(fuentes[i])->tglp->cellHeight / 30.0f / CUERPO[i];
    }
    ptmuInit();
    hidSetRepeatParameters(16, 4);
    return bufer != NULL;
}
void ui_cerrar(void) {
    for (int i = 0; i < F_TOTAL; i++) if (fuentes[i]) C2D_FontFree(fuentes[i]);
    if (bufer) C2D_TextBufDelete(bufer);
    ptmuExit();
}
void ui_entrada(void) {
    hidScanInput();
    touchPosition t;
    hidTouchRead(&t);
    en.baja = hidKeysDown();
    en.queda = hidKeysHeld();
    en.repite = hidKeysDownRepeat();
    en.tocaba = en.toca;
    en.toca = en.queda & KEY_TOUCH;
    if (en.toca) { en.x = t.px; en.y = t.py; }
    C2D_TextBufClear(bufer);
}

void caja(float x, float y, float w, float h, u32 c) { if (w > 0 && h > 0) C2D_DrawRectSolid(x + ui_dx, y + ui_dy, 0.5f, w, h, c); }
void circulo(float x, float y, float r, u32 c) { if (r > 0) C2D_DrawCircleSolid(x + ui_dx, y + ui_dy, 0.5f, r, c); }
void triangulo(float a, float b, float c, float d, float e, float f, u32 k) {
    C2D_DrawTriangle(a + ui_dx, b + ui_dy, k, c + ui_dx, d + ui_dy, k, e + ui_dx, f + ui_dy, k, 0.5f);
}
void raya(float x0, float y0, float x1, float y1, float g, u32 c) {
    float dx = x1 - x0, dy = y1 - y0, n = sqrtf(dx * dx + dy * dy);
    if (n < 0.01f) return;
    dx *= g / 2 / n; dy *= g / 2 / n;
    triangulo(x0 - dy, y0 + dx, x0 + dy, y0 - dx, x1 + dy, y1 - dx, c);
    triangulo(x0 - dy, y0 + dx, x1 + dy, y1 - dx, x1 - dy, y1 + dx, c);
}
float ancho(Fuente f, float px, const char *s) {
    C2D_Text t;
    float w, h;
    C2D_TextFontParse(&t, fuentes[f], bufer, s);
    C2D_TextGetDimensions(&t, por_px[f] * px, por_px[f] * px, &w, &h);
    return w;
}
float letra(Fuente f, float x, float base, float px, u32 c, Lado l, float max, const char *s) {
    C2D_Text t;
    float w, h, e = por_px[f] * px;
    C2D_TextFontParse(&t, fuentes[f], bufer, s);
    C2D_TextOptimize(&t);
    C2D_TextGetDimensions(&t, e, e, &w, &h);
    if (max > 0 && w > max) { e *= max / w; w = max; }
    if (l == CEN) x -= w / 2;
    if (l == DER) x -= w;
    C2D_DrawText(&t, C2D_WithColor | C2D_AtBaseline, roundf(x + ui_dx), roundf(base + ui_dy - 1), 0.5f, e, e, c);
    return w;
}
u64 ahora_ms(void) { return osGetTime(); }
int bateria(void) {
    static u8 n;
    static u64 t;
    static bool ok;
    if (!t || osGetTime() - t > 20000) { t = osGetTime(); ok = R_SUCCEEDED(PTMU_GetBatteryLevel(&n)); }
    return ok ? n : -1;
}
bool teclado(const char *titulo, char *b, size_t n) {
    static SwkbdState k;
    char s[512] = "";
    swkbdInit(&k, SWKBD_TYPE_NORMAL, 2, (int)(n > 300 ? 300 : n - 1) / 2);
    swkbdSetHintText(&k, titulo);
    swkbdSetInitialText(&k, b);
    swkbdSetButton(&k, SWKBD_BUTTON_LEFT, "Cancelar", false);
    swkbdSetButton(&k, SWKBD_BUTTON_RIGHT, "Guardar", true);
    swkbdSetFeatures(&k, SWKBD_PREDICTIVE_INPUT);
    if (swkbdInputText(&k, s, sizeof s) != SWKBD_BUTTON_RIGHT) return false;
    strncpy(b, s, n - 1);
    b[n - 1] = 0;
    while (n > 1 && (b[strlen(b)] & 0xC0) == 0x80) b[strlen(b) - 1] = 0;
    for (size_t i = strlen(b); i && ((unsigned char)b[i - 1] >= 0xC0); ) b[--i] = 0;    // no dejar media letra
    return true;
}
