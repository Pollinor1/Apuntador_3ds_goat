#pragma once
// Todo lo que sabe la app: lo ultimo que bajo de la hoja (datos.json) y, encima,
// lo apuntado aqui que aun no se ha subido (pendiente.json).
#include <stdbool.h>
#include <stddef.h>
#include "cJSON.h"
#define NADA_F (-1e9f)

typedef struct { char ses[32], ej[80], det[96], reps[5][12], notas[32]; int n, series, nreps; bool prime; } Ejer;
typedef struct { int dia; short ses, ej, serie, reps, rir; float kg; char *nota; } Serie;     // rir -1 = sin dato
typedef enum { D_PESO, D_CARDIO, D_RECUP, D_TIPO, D_ENTRENO, D_SENS_E, D_PASOS, D_AGUA, D_SENS_D, D_LIBRE, D_SUPL, D_NOTAS, D_TOTAL } Campo;
typedef struct { int dia, semana; char v[D_TOTAL][160]; } Dia;                                  // vacio = sin rellenar
typedef struct { int semana, del; char fotos[8], reporte[16], ajustes[400], texto[3][200]; } Semana;

extern char dir_app[128], coach[40];                       // coach: "coach" de config.json
extern Ejer *plan; extern int n_plan;
extern Serie *series; extern int n_series;
extern Dia *dias; extern int n_dias;
extern Semana *semanas; extern int n_semanas;
extern cJSON *cola;                                         // lo pendiente de subir
extern char sesiones[8][32]; extern int n_sesiones;
extern int bajado_dia;                                      // dia en que se bajo el plan, 0 = nunca
extern const char *CAMPO_ID[D_TOTAL], *CAMPO[D_TOTAL];

bool datos_cargar(void);                                    // false si aun no hay plan
int pendientes(void);

// fechas como numero de dias
int dia_de(const char *iso);
void iso_de(int dia, char *b);                              // b[11]
int hoy(void);
int dia_semana(int dia);                                    // 0 = lunes
void fecha_corta(int dia, char *b, size_t n);               // "23 dic"
void fecha_larga(int dia, char *b, size_t n);               // "MIÉRCOLES 23 DIC"
int semana_de(int dia);
float num(const char *s);                                   // NADA_F si no es un numero
const char *fmt(float v, char *b);                          // "82,5"
const char *miles(float v, char *b);                        // "12.310"
void titulo(const char *in, char *out, size_t n);           // "PIERNA A" -> "Pierna A"

// entreno
int nombre_de(const char *ej, bool crear);                  // indice de un ejercicio en la tabla de nombres
const char *nombre(int i);
int sesion_sugerida(int dia);                               // la de hoy si ya empezo; si no, la siguiente a la ultima
int ultimo_dia_sesion(const char *ses, int antes);          // 0 si nunca
int ejer_de_sesion(int ses, const Ejer **v, int max);
int series_de(int dia, const char *ej, Serie *v, int max);
int ultima_vez(const char *ej, int antes, Serie *v, int max);       // devuelve cuantas; v[0].dia es la fecha
float rm1(float kg, int reps);
float mejor_rm(const char *ej, int antes);                  // 0 si no hay historial
void guardar_series(int dia, const char *ses, const char *ej, Serie *v, int n, const char *nota);
float volumen(int dia, const char *ses, int *n);
typedef struct { int dia; float rm, kg, vol; int reps; } Punto;
int historia(const char *ej, Punto *v, int max);            // los ultimos max, del mas viejo al mas nuevo

// diario y semana
Dia *dia_diario(int dia);                                   // lo crea si no esta
void guardar_campo(int dia, Campo c, const char *v);
int campos_hechos(const Dia *d, int *total);             // sin contar las notas, que son opcionales
bool campo_sobra(const Dia *d, Campo c);                    // en descanso no hay entreno que apuntar
Semana *semana(int n);
void guardar_semana(int n);
typedef struct { float peso, delta, pasos, agua, sens_e, sens_d, recup, pesos[7]; int d12, entrenos, cardio, libres, series; float vol; } Media;
void media_semana(int n, Media *m);
void reporte_coach(int n, char *b, size_t t);

// cola
bool cola_guardar(void);
void cola_acuse(const cJSON *resultados);                   // [{id,ok,error}]
bool datos_guardar(const char *json, size_t n);             // lo recien bajado: quita de la cola lo ya subido y recarga
void cola_descartar(int i);
void cola_nombre(const cJSON *it, char *a, size_t n, char *b, size_t m);

// ajustes y reparto de pines
typedef struct { int musica, efectos, descanso; } Ajustes;  // musica 0..3
extern Ajustes aj;
void ajustes_guardar(void);
bool pines_leer(const char *ej, int serie, float total, float p[3]);   // p[0] pin 1, p[1] pin 2, p[2] pin 3
void pines_guardar(const char *ej, int serie, const float p[3]);
void prime_reparto(const char *ej, int serie, float total, float p[3]);
int discos(float kg, float *v, int max);                    // devuelve cuantos; lo que no cabe se queda fuera
