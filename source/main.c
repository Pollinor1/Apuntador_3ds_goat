// APUNTADOR 3DS: apunta los entrenos y el diario, y los lleva a las hojas de Google.
#include <curl/curl.h>
#include <malloc.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "app.h"
#include "sinc.h"
#include "ui_3ds.h"

u32 __stacksize__ = 128 * 1024;

int main(void) {
    gfxInitDefault();
    romfsInit();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 2);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS * 2);
    C2D_Prepare();
    C3D_RenderTarget *arriba = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *abajo = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    bool ui = ui_iniciar();
    acInit();
    sslcInit(0);                                // azar del hardware para el cifrado
    u32 *soc = memalign(0x1000, 0x100000);
    red_lista = soc && R_SUCCEEDED(socInit(soc, 0x100000));
    curl_global_init(CURL_GLOBAL_ALL);
    mkdir("sdmc:/3ds", 0777);
    mkdir(dir_app, 0777);
    srand(svcGetSystemTick());
    app_iniciar();                              // antes que el sonido: lee los ajustes
    sonido_iniciar();

    while (ui && !salir_app && aptMainLoop()) {
        ui_entrada();
        bool subiendo = sinc_en_marcha();
        aptSetHomeAllowed(!subiendo);
        aptSetSleepAllowed(!subiendo);
        app_paso();
        sonido_paso();
        if (sinc_recoger()) sonido(sinc.fase == SC_BIEN ? S_BIEN : S_MAL);

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(arriba, TINTA);
        C2D_SceneBegin(arriba);
        app_arriba();
        C2D_TargetClear(abajo, TINTA);
        C2D_SceneBegin(abajo);
        app_abajo();
        C3D_FrameEnd(0);
        app_tras_dibujar();
    }
    sinc.cancelar = true;
    while (sinc_en_marcha()) { sinc_recoger(); svcSleepThread(20000000LL); }
    sonido_cerrar();
    curl_global_cleanup();
    if (red_lista) socExit();
    free(soc);
    sslcExit();
    acExit();
    ui_cerrar();
    C2D_Fini();
    C3D_Fini();
    romfsExit();
    gfxExit();
    return 0;
}
