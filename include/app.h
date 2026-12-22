#pragma once
#include "datos.h"
#include "sonido.h"
#include "ui.h"

typedef struct Pantalla { void (*arriba)(void); void (*abajo)(void); void (*entrar)(void); int fondo; Musica musica; } Pantalla;
extern const Pantalla P_INICIO, P_ELEGIR, P_MAPA, P_SERIE, P_PINES, P_DESCANSO, P_RECORD, P_FIN, P_DIARIO, P_SEMANA, P_PROGRESO, P_SINC, P_AJUSTES;

extern const Pantalla *pant;
extern u32 cuadro;
extern bool salir_app;
void ir(const Pantalla *p);                 // con deslizamiento; "fondo" dice si se entra o se sale
bool pulsa(u32 k);                          // tecla recien pulsada, si la pantalla atiende
bool repite(u32 k);                         // igual, y se repite al mantenerla

// Capas: tapan la pantalla de abajo hasta que se contesta
typedef void (*AlElegir)(int i);
typedef void (*AlNumero)(float v);
typedef void (*AlTexto)(const char *s);
void elegir(const char *titulo, const char *const *op, int n, int puesta, AlElegir f);
void pedir_numero(const char *titulo, const char *unidad, float v, bool decimales, float min, float max, AlNumero f);
void pedir_texto(const char *titulo, const char *inicial, AlTexto f);
void aviso(const char *s);                  // mensaje breve
bool hay_capa(void);

// bucle
void app_iniciar(void);
void app_paso(void);                        // logica del fotograma
void app_arriba(void);
void app_abajo(void);
void app_tras_dibujar(void);                // lo que no puede ir dentro del dibujo (teclado)

// piezas
void hud(const char *izq, const char *der);
void trozos(float x, float y, float w, float h, int n, int hechos, u32 c);
void discos_barra(float cx, float cy, const float *kg, int n, float k, float medio, float agarre, bool viva);
void barra_poner(const float *kg, int n);   // cambia los discos de la barra viva: los nuevos entran con golpe
void golpe(float fuerza);
void polvo(float x, float y, int n, float fuerza, bool color);
void dibujar_polvo(void);
float azar(float a, float b);
int sonido_disco(float kg);
u32 color_disco(float kg);
typedef enum { T_BARRA, T_PRIME, T_MANCUERNA, T_PLACAS } Tipo;
Tipo tipo_de(const Ejer *e);
void dibujar_carga(Tipo t, float kg, float cx, float cy, float k, bool viva);
void mini_reloj(void);                      // lo que queda de descanso, si hay

// sesion en curso
extern int ses_i, ses_dia, ej_i, serie_i, n_ejs;
extern const Ejer *ejs[24];
int hechas(int ej);                         // series ya apuntadas de ese ejercicio
int siguiente_ej(int desde);                // -1 si esta todo
void sesion_abrir(int ses, int dia);
extern u64 descanso_fin, descanso_ini, sesion_t0;
extern int descanso_seg;
extern bool sinc_al_entrar;                // la pantalla de sincronizar empieza sola
