#pragma once
typedef enum { S_TOQUE, S_DISCO0, S_DISCO1, S_DISCO2, S_DISCO3, S_DISCO4, S_BIEN, S_MAL, S_FIN, S_RECORD, S_TOTAL } Sonido;
typedef enum { M_NADA, M_MENU, M_ENTRENO } Musica;
void sonido_iniciar(void);
void sonido_cerrar(void);
void sonido_paso(void);                 // en cada fotograma: carga poco a poco y funde la musica
void sonido(Sonido s);
void sonido_kit(int kit);               // 0 discos de hierro, 1 maquina de placas
void musica(Musica m);
