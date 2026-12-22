#pragma once
// Dibujo y entrada. Las pantallas solo usan esto, asi que corren igual en la
// consola (ui_3ds.c) y en el simulador del PC (pc/ui_pc.c).
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#ifdef __3DS__
#include <3ds.h>
#else
typedef uint8_t u8; typedef int8_t s8; typedef int16_t s16; typedef uint32_t u32; typedef int32_t s32; typedef uint64_t u64; typedef int64_t s64;
enum { KEY_A = 1, KEY_B = 2, KEY_SELECT = 4, KEY_START = 8, KEY_DRIGHT = 16, KEY_DLEFT = 32, KEY_DUP = 64, KEY_DDOWN = 128,
       KEY_R = 256, KEY_L = 512, KEY_X = 1024, KEY_Y = 2048 };
#define KEY_UP KEY_DUP
#define KEY_DOWN KEY_DDOWN
#define KEY_LEFT KEY_DLEFT
#define KEY_RIGHT KEY_DRIGHT
#endif

#define RGBA(h, a) ((u32)((((h) >> 16) & 255) | ((h) & 0xFF00) | (((h) & 255) << 16) | ((u32)(a) << 24)))
#define RGB(h) RGBA(h, 255)
#define TINTA RGB(0x12151B)
#define PANEL RGB(0x1E232C)
#define PANEL2 RGB(0x2B323E)
#define PANEL3 RGB(0x59616F)
#define TIZA RGB(0xF4F1E8)
#define GRIS RGB(0x9AA3B2)
#define AMARILLO RGB(0xFFC629)
#define ROJO RGB(0xE5383B)
#define ROSA RGB(0xFF8A8C)
#define AZUL RGB(0x2F7BE8)
#define VERDE RGB(0x2FB865)
#define ACERO RGB(0xB9C0CB)
#define HIERRO RGB(0x7E8796)

typedef enum { TIT, BOT, DAT, TXT, F_TOTAL } Fuente;
typedef enum { IZQ, CEN, DER } Lado;
typedef struct { u32 baja, queda, repite; bool toca, tocaba; int x, y; } Entrada;
extern Entrada en;

// --- lo pone cada plataforma ---
void caja(float x, float y, float w, float h, u32 c);
void circulo(float x, float y, float r, u32 c);
void triangulo(float x0, float y0, float x1, float y1, float x2, float y2, u32 c);
void raya(float x0, float y0, float x1, float y1, float g, u32 c);          // sin puntas
float ancho(Fuente f, float px, const char *s);
float letra(Fuente f, float x, float base, float px, u32 c, Lado l, float max, const char *s);  // devuelve el ancho
u64 ahora_ms(void);
int bateria(void);                                                          // 0..5, -1 si no se sabe
bool teclado(const char *titulo, char *b, size_t n);                        // solo fuera del dibujo

// --- comun ---
extern float ui_dx, ui_dy;                  // desplazamiento de todo lo que se dibuja
void redondo(float x, float y, float w, float h, float r, u32 c);
void tarjeta(float x, float y, float w, float h, float r, u32 fondo, u32 borde, float g);
void linea(float x0, float y0, float x1, float y1, float g, u32 c);
void anillo(float x, float y, float r, float g, float a0, float a1, u32 c); // grados, 0 = arriba
void tick(float x, float y, float k, u32 c);
void letraf(Fuente f, float x, float base, float px, u32 c, Lado l, float max, const char *fmt, ...) __attribute__((format(printf, 8, 9)));
float parrafo(Fuente f, float x, float base, float px, u32 c, float max, float salto, int lineas, const char *s); // devuelve la base de la ultima linea

typedef struct { float v, vel, meta; } Muelle;
void muelle(Muelle *m, float rigidez, float freno);

// Botones: se dibujan y contestan a la vez. true al soltar el dedo dentro.
extern bool ui_quieto;                      // true: se dibuja pero no hace caso
void ui_paso(void);                         // una vez por fotograma, tras leer la entrada
bool zona(float x, float y, float w, float h, float *hundido);
bool zona_repite(float x, float y, float w, float h, float *hundido);       // y sigue si se mantiene
void pulsar_en(float x, float y);           // que se hunda como si lo tocaran (al usar un boton fisico)
typedef struct { u32 fondo, letra; float px; Fuente f; } Estilo;
bool boton(float x, float y, float w, float h, Estilo e, const char *s, const char *tecla);
bool ficha(float x, float y, float w, float h, bool puesta, bool marca, float px, const char *s);
float tecla(float x, float base, const char *k, const char *que);           // ayuda de boton fisico; devuelve el ancho
void cursor(int sitio, float x, float y, float w, float h, float r);        // marco amarillo que se desliza
