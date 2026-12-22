// Efectos (PCM16 mono, 32000 Hz) y musica en bucle (PCM16 mono, 22050 Hz). Usa el DSP si la
// consola tiene volcado su firmware (dspfirm.cdc); si no, el chip CSND, que no lo necesita.
#include "sonido.h"
#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include "datos.h"

#define FREC 32000
#define FREC_MUS 22050
#define KITS 2
#define CANALES 7                       // el 0 es de la musica
#define VOLUMEN 0.66f                   // deja margen para que varios golpes a la vez no saturen
#define TROZO (96 * 1024)               // lo que se lee de musica en cada fotograma
static const char *KIT[KITS] = {"hierro/", "placas/"};
static const char *RUTA[S_TOTAL] = {"toque", "disco0", "disco1", "disco2", "disco3", "disco4", "bien", "mal", "fin", "record"};
static const char *PISTA[3] = {NULL, "romfs:/menu.pcm", "romfs:/entreno.pcm"};
static s16 *datos[KITS][S_TOTAL];
static u32 bytes[KITS][S_TOTAL];
static int kit, canal;
static ndspWaveBuf olas[CANALES + 1];
static enum { NADA, NDSP, CSND } modo;

static struct { s16 *d; u32 n, leido; FILE *f; bool lista; } pista[3];
static Musica pide, suena;
static float vol;
static aptHookCookie gancho;

static void cargar(int k, int i, const char *dir) {
    char r[48];
    snprintf(r, sizeof r, "romfs:/%s%s.pcm", dir, RUTA[i]);
    FILE *f = fopen(r, "rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    s16 *d = n > 0 ? linearAlloc(n) : NULL;
    if (d) {
        bytes[k][i] = fread(d, 1, n, f);
        DSP_FlushDataCache(d, bytes[k][i]);
        GSPGPU_FlushDataCache(d, bytes[k][i]);
    }
    datos[k][i] = d;
    fclose(f);
}

static void volumen_musica(float v) {
    if (modo == NDSP) { float m[12] = {v, v}; ndspChnSetMix(0, m); }
    else if (modo == CSND && suena) { CSND_SetVol(8, CSND_VOL(v, 0.0f), CSND_VOL(v, 0.0f)); csndExecCmds(false); }
}
static void parar(void) {
    if (modo == NDSP) ndspChnWaveBufClear(0);
    else if (modo == CSND) { CSND_SetPlayState(8, 0); csndExecCmds(true); }
    suena = M_NADA;
}
static void arrancar(Musica m) {
    if (modo == NDSP) {
        volumen_musica(0);
        memset(&olas[0], 0, sizeof olas[0]);
        olas[0].data_vaddr = pista[m].d;
        olas[0].nsamples = pista[m].n / 2;
        olas[0].looping = true;
        ndspChnWaveBufAdd(0, &olas[0]);
    } else if (modo == CSND)
        csndPlaySound(8, SOUND_REPEAT | SOUND_FORMAT_16BIT, FREC_MUS, 0.0f, 0.0f, pista[m].d, pista[m].d, pista[m].n);
    suena = m;
    vol = 0;
}
// El CSND sigue sonando solo aunque se salga al menu HOME: hay que callarlo a mano
static void al_salir(APT_HookType t, void *x) {
    (void)x;
    if (modo == CSND && suena && (t == APTHOOK_ONSUSPEND || t == APTHOOK_ONSLEEP)) parar();
}

void sonido_iniciar(void) {
    if (R_SUCCEEDED(ndspInit())) {
        modo = NDSP;
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);
        for (int c = 0; c <= CANALES; c++) {
            ndspChnReset(c);
            ndspChnSetInterp(c, NDSP_INTERP_LINEAR);
            ndspChnSetRate(c, c ? FREC : FREC_MUS);
            ndspChnSetFormat(c, NDSP_FORMAT_MONO_PCM16);
            float m[12] = {c ? VOLUMEN : 0, c ? VOLUMEN : 0};
            ndspChnSetMix(c, m);
        }
    } else if (R_SUCCEEDED(csndInit())) modo = CSND;
    for (int k = 0; k < KITS; k++) for (int i = 0; i <= S_MAL; i++) cargar(k, i, KIT[k]);
    cargar(0, S_FIN, "");
    cargar(0, S_RECORD, "");
    aptHook(&gancho, al_salir, NULL);
}

void sonido_paso(void) {
    if (modo == NADA) return;
    Musica m = aj.musica ? pide : M_NADA;
    if (m && !pista[m].lista) {                             // leer la que toca, un trozo cada vez
        if (!pista[m].f && !pista[m].d) {
            pista[m].f = fopen(PISTA[m], "rb");
            if (pista[m].f) {
                fseek(pista[m].f, 0, SEEK_END);
                pista[m].n = ftell(pista[m].f) & ~1u;
                rewind(pista[m].f);
                pista[m].d = linearAlloc(pista[m].n);
            }
        }
        if (pista[m].f && pista[m].d) {
            u32 q = pista[m].n - pista[m].leido;
            size_t l = fread((u8 *)pista[m].d + pista[m].leido, 1, q > TROZO ? TROZO : q, pista[m].f);
            pista[m].leido += l;
            if (pista[m].leido >= pista[m].n) {
                DSP_FlushDataCache(pista[m].d, pista[m].n);
                GSPGPU_FlushDataCache(pista[m].d, pista[m].n);
                pista[m].lista = true;
            }
            if (!l || pista[m].lista) { fclose(pista[m].f); pista[m].f = NULL; }
        }
    }
    static const float NIVEL[4] = {0, 0.16f, 0.30f, 0.50f};
    float meta = suena && suena == m ? NIVEL[aj.musica & 3] : 0;
    if (suena) {
        float antes = vol;
        vol += meta > vol ? 0.008f : -0.02f;
        if ((meta > antes && vol > meta) || (meta <= antes && vol < meta)) vol = meta;
        if (vol != antes) volumen_musica(vol);
        if (suena != m && vol <= 0) parar();
    } else if (m && pista[m].lista) arrancar(m);
}

void musica(Musica m) { pide = m; }
void sonido_kit(int k) { kit = k != 0; }
void sonido(Sonido s) {
    int k = s >= S_FIN ? 0 : kit;
    if (!aj.efectos || !datos[k][s] || !bytes[k][s]) return;
    s16 *d = datos[k][s];
    u32 n = bytes[k][s];
    int c = 1 + canal;
    canal = (canal + 1) % CANALES;
    if (modo == NDSP) {
        ndspChnWaveBufClear(c);
        memset(&olas[c], 0, sizeof olas[c]);
        olas[c].data_vaddr = d;
        olas[c].nsamples = n / 2;
        ndspChnWaveBufAdd(c, &olas[c]);
    } else if (modo == CSND)
        csndPlaySound(8 + c, SOUND_ONE_SHOT | SOUND_FORMAT_16BIT, FREC, VOLUMEN, 0.0f, d, NULL, n);
}

void sonido_cerrar(void) {
    aptUnhook(&gancho);
    if (modo == CSND) parar();
    if (modo == NDSP) ndspExit();
    if (modo == CSND) csndExit();
    modo = NADA;
    for (int k = 0; k < KITS; k++) for (int i = 0; i < S_TOTAL; i++) if (datos[k][i]) { linearFree(datos[k][i]); datos[k][i] = NULL; }
    for (int i = 1; i < 3; i++) { if (pista[i].f) fclose(pista[i].f); if (pista[i].d) linearFree(pista[i].d); }
}
