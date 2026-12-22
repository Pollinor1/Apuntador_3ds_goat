#pragma once
#include <stdbool.h>
// Sube lo pendiente y baja plan, historial y diario. En otro hilo: la pantalla sigue viva.
// Repetir una subida no duplica nada en la hoja, asi que cortarla a medias no pasa nada.
typedef enum { SC_QUIETO, SC_CONECTANDO, SC_SUBIENDO, SC_BAJANDO, SC_BIEN, SC_FALLO } FaseSinc;
typedef struct {
    volatile FaseSinc fase;
    volatile int hechos, total;         // de los que se suben
    volatile bool cancelar, acabado;
    char error[96], ayuda[96];
    int subidos, con_error;
} Sinc;
extern Sinc sinc;
extern bool red_lista;
void sinc_lanzar(void);
bool sinc_en_marcha(void);
bool sinc_recoger(void);                // llamar en cada fotograma; true una vez, al terminar
