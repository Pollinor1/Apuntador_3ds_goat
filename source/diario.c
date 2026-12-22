// Diario a pocos y revision semanal. Cada dato se guarda en cuanto se pone.
#include "app.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int dia, pest, foco, seguido = -1;   // seguido: rellenando los que faltan, uno detras de otro
static Campo campo;
static const Campo GRUPO[3][6] = {{D_PESO, D_CARDIO, D_RECUP}, {D_TIPO, D_ENTRENO, D_SENS_E}, {D_PASOS, D_AGUA, D_SENS_D, D_LIBRE, D_SUPL, D_NOTAS}};
static const int CUANTOS[3] = {3, 3, 6};
static const char *PEST[3] = {"MAÑANA", "ENTRENO", "NOCHE"};
static const char *CINCO[5] = {"1", "2", "3", "4", "5"}, *SINO[2] = {"Sí", "No"}, *TIPOS[2] = {"Entreno", "Descanso"};
static const char *AYUDA[D_TOTAL] = {"Al levantarte", "Al terminarlo", "Del 1 al 5", "Entreno o descanso", "Qué has hecho", "Del 1 al 5", "Al acostarte", "Litros", "Del 1 al 5", "Sí o no", "Sí o no", "Opcional"};
static char ses_t[8][32];

static void preguntar(Campo c);
static void valor_de(const Dia *d, Campo c, char *b, size_t n) {
    char t[24];
    float v = num(d->v[c]);
    if (!d->v[c][0]) b[0] = 0;
    else if (c == D_PESO && v != NADA_F) snprintf(b, n, "%s kg", fmt(v, t));
    else if (c == D_AGUA && v != NADA_F) snprintf(b, n, "%s L", fmt(v, t));
    else if (c == D_PASOS && v != NADA_F) snprintf(b, n, "%s", miles(v, t));
    else if ((c == D_RECUP || c == D_SENS_E || c == D_SENS_D) && v != NADA_F) snprintf(b, n, "%s de 5", fmt(v, t));
    else snprintf(b, n, "%s", d->v[c]);
}
static bool falta(Campo c) { const Dia *d = dia_diario(dia); return !d->v[c][0] && !campo_sobra(d, c) && c != D_NOTAS; }
static int siguiente(int g) { for (int i = 0; i < CUANTOS[g]; i++) if (falta(GRUPO[g][i])) return i; return -1; }
static void puesto(const char *v) {
    guardar_campo(dia, campo, v);
    sonido(S_DISCO2);
    golpe(1);
    int s = siguiente(pest), tot;
    if (campos_hechos(dia_diario(dia), &tot) == tot) { sonido(S_BIEN); polvo(200, 60, 36, 2.2f, true); aviso("¡Diario completo!"); seguido = -1; return; }
    if (s >= 0) foco = s;
    if (seguido >= 0) { if (s >= 0) preguntar(GRUPO[pest][s]); else seguido = -1; }
}
static void de_lista(int i) { puesto(campo == D_TIPO ? TIPOS[i] : campo == D_ENTRENO ? ses_t[i] : campo == D_CARDIO || campo == D_LIBRE || campo == D_SUPL ? SINO[i] : CINCO[i]); }
static void de_numero(float v) { char b[24]; puesto(fmt(v, b)); }
static void de_texto(const char *s) { puesto(s); }
static float ultimo_peso(void) {
    float p = NADA_F;
    int m = 0;
    for (int i = 0; i < n_dias; i++) if (dias[i].dia <= dia && dias[i].dia > m && num(dias[i].v[D_PESO]) > 0) { m = dias[i].dia; p = num(dias[i].v[D_PESO]); }
    return p;
}
static void preguntar(Campo c) {
    const Dia *d = dia_diario(dia);
    float v = num(d->v[c]);
    campo = c;
    if (campo_sobra(d, c)) { aviso("Hoy es descanso"); return; }
    switch (c) {
        case D_PESO: pedir_numero("Peso en ayunas", "kg", v != NADA_F ? v : ultimo_peso(), true, 30, 200, de_numero); break;
        case D_PASOS: pedir_numero("Pasos del día", "", v, false, 0, 60000, de_numero); break;
        case D_AGUA: pedir_numero("Agua", "L", v, true, 0, 12, de_numero); break;
        case D_NOTAS: pedir_texto("Notas del día", d->v[c], de_texto); break;
        case D_TIPO: elegir("¿Qué día es?", TIPOS, 2, !strcmp(d->v[c], TIPOS[1]), de_lista); break;
        case D_ENTRENO: {
            const char *o[8];
            int p = -1;
            for (int i = 0; i < n_sesiones; i++) { titulo(sesiones[i], ses_t[i], sizeof ses_t[0]); o[i] = ses_t[i]; if (!strcmp(d->v[c], ses_t[i])) p = i; }
            for (int i = 0; i < n_sesiones && p < 0; i++) if (volumen(dia, sesiones[i], NULL) > 0) p = i;
            elegir("¿Qué has entrenado?", o, n_sesiones, p < 0 ? sesion_sugerida(dia) : p, de_lista);
            break;
        }
        case D_CARDIO: elegir("¿Cardio de 30 minutos?", SINO, 2, !strcmp(d->v[c], "No"), de_lista); break;
        case D_LIBRE: elegir("¿Comida libre?", SINO, 2, strcmp(d->v[c], "Sí") != 0, de_lista); break;
        case D_SUPL: elegir("¿Suplementos completos?", SINO, 2, !strcmp(d->v[c], "No"), de_lista); break;
        default: elegir(c == D_RECUP ? "¿Cómo has dormido?" : c == D_SENS_E ? "¿Qué tal el entreno?" : "¿Qué tal la dieta?", CINCO, 5, v != NADA_F ? (int)v - 1 : 2, de_lista);
    }
}
static int hora(void) { return (int)(ahora_ms() / 3600000 % 24); }
static void diario_entrar(void) {
    dia = hoy();
    seguido = -1;
    pest = hora() < 12 ? 0 : 2;
    if (hora() >= 4 && siguiente(0) < 0 && hora() < 19) pest = siguiente(1) >= 0 ? 1 : 2;
    int s = siguiente(pest);
    foco = s < 0 ? 0 : s;
}
static void diario_arriba(void) {
    const Dia *d = dia_diario(dia);
    char f[40], b[64], v[176];
    int tot, h = campos_hechos(d, &tot);
    fecha_larga(dia, f, sizeof f);
    snprintf(b, sizeof b, "DIARIO · %s", f);
    hud(b, dia == hoy() ? "HOY" : dia == hoy() - 1 ? "AYER" : NULL);
    if (h == tot) strcpy(b, "¡Todo hecho!");
    else if (!h) strcpy(b, dia != hoy() ? "Sin rellenar" : hora() < 14 ? "Buenos días" : "Aún sin empezar");
    else snprintf(b, sizeof b, tot - h == 1 ? "Te falta %d" : "Te faltan %d", tot - h);
    letra(TIT, 12, 52, 24, h == tot ? VERDE : TIZA, IZQ, 0, b);
    letraf(TIT, 388, 52, 24, h == tot ? VERDE : AMARILLO, DER, 0, "%d de %d", h, tot);
    trozos(12, 60, 376, 8, tot, h, h == tot ? VERDE : AMARILLO);
    for (int g = 0; g < 3; g++) {
        float x = 12 + g * 127;
        tarjeta(x, 78, 122, 154, 10, PANEL, g == pest ? AMARILLO : 0, 2);
        letra(DAT, x + 10, 96, 13, g == pest ? AMARILLO : GRIS, IZQ, 0, PEST[g]);
        for (int j = 0; j < CUANTOS[g]; j++) {
            Campo c = GRUPO[g][j];
            float y = g < 2 ? 116 + j * 38 : 115 + j * 21;
            bool sobra = campo_sobra(d, c), ok = d->v[c][0] && !sobra;
            if (ok) { circulo(x + 16, y - 4, 7, VERDE); tick(x + 16, y - 4, 0.75f, TINTA); }
            else { circulo(x + 16, y - 4, 7, sobra ? PANEL2 : RGB(0x5B6473)); circulo(x + 16, y - 4, 5, PANEL); }
            letra(ok ? DAT : TXT, x + 28, y, 14, ok ? TIZA : sobra ? PANEL3 : GRIS, IZQ, 90, CAMPO[c]);
            if (!ok) continue;
            valor_de(d, c, v, sizeof v);
            if (g < 2) letra(DAT, x + 28, y + 16, 14, VERDE, IZQ, 86, v);
            else if (c != D_NOTAS) letra(DAT, x + 116, y, 12, VERDE, DER, 0, c == D_SENS_D ? d->v[c] : v);
        }
    }
}
static void diario_abajo(void) {
    const Dia *d = dia_diario(dia);
    char v[176];
    float q;
    int va = -1, n = CUANTOS[pest];
    for (int g = 0; g < 3; g++) if (ficha(10 + g * 102, 8, 96, 30, g == pest, false, 17, PEST[g])) { pest = g; int s = siguiente(g); foco = s < 0 ? 0 : s; return; }
    for (int i = 0; i < n; i++) {
        Campo c = GRUPO[pest][i];
        bool g = pest < 2, sobra = campo_sobra(d, c), ok = d->v[c][0] && !sobra;
        float x = g ? 10 : 10 + (i % 2) * 153, y = 46 + (g ? i * 50 : (i / 2) * 48), w = g ? 300 : 147, h = g ? 45 : 43;
        if (zona(x, y, w, h, &q)) { foco = i; va = i; }
        redondo(x + q * 1.5f, y + q, w - 3 * q, h - 2 * q, 9, PANEL);
        valor_de(d, c, v, sizeof v);
        if (g) {
            if (ok) { circulo(x + 22, y + h / 2, 10, VERDE); tick(x + 22, y + h / 2, 1, TINTA); }
            else { circulo(x + 22, y + h / 2, 10, RGB(0x5B6473)); circulo(x + 22, y + h / 2, 8, PANEL); }
            letra(DAT, x + 42, y + 29, 17, sobra ? GRIS : TIZA, IZQ, 130, CAMPO[c]);
            if (ok) letra(TIT, x + w - 12, y + 31, 23, TIZA, DER, 130, v);
            else letra(TXT, x + w - 12, y + 28, 14, GRIS, DER, 0, sobra ? "Descanso" : AYUDA[c]);
        } else {
            letra(DAT, x + 12, y + 18, 16, TIZA, IZQ, 0, CAMPO[c]);
            letra(ok ? DAT : TXT, x + 12, y + 35, 13.5f, ok ? VERDE : GRIS, IZQ, 126, ok ? v : AYUDA[c]);
            if (ok) { circulo(x + w - 18, y + 16, 7, VERDE); tick(x + w - 18, y + 16, 0.75f, TINTA); }
        }
    }
    if (foco >= n) foco = 0;
    if (pest < 2) cursor(5 + pest, 10, 46 + foco * 50, 300, 45, 9); else cursor(7, 10 + (foco % 2) * 153, 46 + (foco / 2) * 48, 147, 43, 9);
    int f = 0;
    for (int i = 0; i < n; i++) f += falta(GRUPO[pest][i]);
    char s[40];
    if (f > 1) {
        snprintf(s, sizeof s, "Rellenar los %d seguidos", f);
        if (boton(10, 194, 300, 23, (Estilo){PANEL2, TIZA, 16, BOT}, s, NULL) || pulsa(KEY_X)) { seguido = 1; preguntar(GRUPO[pest][siguiente(pest)]); return; }
    } else letra(DAT, 160, 211, 14, VERDE, CEN, 0, "Guardado. Puedes cerrar y seguir luego");
    float x = 12; x += tecla(x, 235, "A", "Rellenar"); x += tecla(x, 235, "L / R", "Otro día"); tecla(x, 235, "B", "Salir");
    if (pest < 2) {
        if (repite(KEY_UP) && foco) foco--;
        if (repite(KEY_DOWN) && foco < n - 1) foco++;
        if (repite(KEY_RIGHT)) { pest++; foco = 0; return; }
        if (repite(KEY_LEFT) && pest) { pest--; foco = 0; return; }
    } else {
        if (repite(KEY_UP) && foco > 1) foco -= 2;
        if (repite(KEY_DOWN) && foco + 2 < n) foco += 2;
        if (repite(KEY_RIGHT) && foco % 2 == 0) foco++;
        else if (repite(KEY_LEFT)) { if (foco % 2) foco--; else { pest = 1; foco = 0; return; } }
    }
    if (pulsa(KEY_L)) { dia--; sonido(S_TOQUE); }
    if (pulsa(KEY_R) && dia < hoy()) { dia++; sonido(S_TOQUE); }
    if (pulsa(KEY_A)) { va = foco; sonido(S_TOQUE); }
    if (pulsa(KEY_B)) ir(&P_INICIO);
    else if (va >= 0) { seguido = -1; preguntar(GRUPO[pest][va]); }
}
const Pantalla P_DIARIO = {diario_arriba, diario_abajo, diario_entrar, 1, M_MENU};

// ---------- revision semanal ----------
static int sem, sfoco, tema;
static Media md;
static float entra;
static const char *TEMAS[3] = {"Dieta", "Entreno", "Recuperación"};
static const char *FRASE[3][8] = {
    {"Muy bien", "Bien", "Regular", "Más hambre", "Un día de comida libre", "Digestiones pesadas", "Enfermo, como he podido", "Escribir..."},
    {"Muy buenas", "Bien", "Más fuerte", "Regular, falta foco", "Fatal pero cumpliendo", "Me salté un día", "Enfermo", "Escribir..."},
    {"Buena", "Normal", "Durmiendo mal", "Fatal", "Mucho trabajo", "Mucho estrés", "Enfermo, insomnio", "Escribir..."}};
static void semana_poner(int n) { sem = n; media_semana(n, &md); entra = 0; }
static void semana_entrar(void) {
    int n = semana_de(hoy());
    Media m;
    media_semana(n, &m);                                    // el lunes o el martes aun toca la que acaba de cerrar
    if (n > 1 && dia_semana(hoy()) < 2 && m.peso == NADA_F) n--;
    semana_poner(n);
    sfoco = 0;
}
static void dato(int i, const char *t, const char *v, const char *s, bool bien) {
    float x = 12 + (i % 3) * 127, y = 30 + (i / 3) * 68;
    redondo(x, y, 122, 62, 9, PANEL);
    letra(DAT, x + 10, y + 18, 12, GRIS, IZQ, 0, t);
    letra(TIT, x + 10, y + (s ? 42 : 47), 25, TIZA, IZQ, 104, v);
    if (s) letra(DAT, x + 10, y + 57, 12, bien ? VERDE : GRIS, IZQ, 104, s);
}
static const char *dec1(float v, const char *u, char *b, size_t n) {
    char t[24];
    if (v == NADA_F) snprintf(b, n, "-"); else snprintf(b, n, "%s%s", fmt(roundf(v * 10) / 10, t), u);
    return b;
}
static void semana_arriba(void) {
    char a[24], b[24], s[56], v[56], t[24];
    const Semana *w = semana(sem);
    if (w && w->del) { fecha_corta(w->del, a, sizeof a); fecha_corta(w->del + 6, b, sizeof b); snprintf(s, sizeof s, "%s – %s", a, b); } else s[0] = 0;
    snprintf(v, sizeof v, "SEMANA %d", sem);
    hud(v, s);
    if (md.delta != NADA_F) snprintf(s, sizeof s, "%s%s kg", md.delta > 0 ? "+" : "", fmt(roundf(md.delta * 10) / 10, t));
    dato(0, "PESO MEDIO", dec1(md.peso, " kg", v, sizeof v), md.delta != NADA_F ? s : NULL, true);
    snprintf(s, sizeof s, "%d día%s de 12.000", md.d12, md.d12 == 1 ? "" : "s");
    dato(1, "PASOS / DÍA", md.pasos == NADA_F ? "-" : miles(md.pasos, v), s, md.d12 >= 5);
    snprintf(v, sizeof v, "%d de %d", md.entrenos, n_sesiones);
    dato(2, "ENTRENOS", v, NULL, false);
    snprintf(v, sizeof v, "%d día%s", md.cardio, md.cardio == 1 ? "" : "s");
    dato(3, "CARDIO", v, NULL, false);
    dato(4, "AGUA", dec1(md.agua, " L", v, sizeof v), NULL, false);
    snprintf(v, sizeof v, "%d", md.libres);
    dato(5, "COMIDAS LIBRES", v, NULL, false);
    letra(DAT, 12, 186, 12, GRIS, IZQ, 0, "PESO");
    float mn = 1e9f, mx = -1e9f, px = 0, py = 0;
    for (int i = 0; i < 7; i++) if (md.pesos[i] != NADA_F) { mn = fminf(mn, md.pesos[i]); mx = fmaxf(mx, md.pesos[i]); }
    if (mx - mn < 0.6f) { float c = (mx + mn) / 2; mn = c - 0.3f; mx = c + 0.3f; }
    entra += (1 - entra) * 0.12f;
    bool hay = false;
    static const char *L[7] = {"L", "M", "X", "J", "V", "S", "D"};
    for (int i = 0; i < 7; i++) {
        float x = 60 + i * 54;
        letra(TXT, x, 236, 12, GRIS, CEN, 0, L[i]);
        if (md.pesos[i] == NADA_F) { caja(x - 3, 210, 6, 2, PANEL3); continue; }
        float y = 216 - (md.pesos[i] - mn) / (mx - mn) * 26 * entra;
        if (hay) raya(px, py, x, y, 3, AMARILLO);
        px = x; py = y; hay = true;
    }
    for (int i = 0; i < 7; i++) if (md.pesos[i] != NADA_F) circulo(60 + i * 54, 216 - (md.pesos[i] - mn) / (mx - mn) * 26 * entra, 4, AMARILLO);
}
static void tema_puesto(const char *s) {
    Semana *w = semana(sem);
    if (!w) return;
    snprintf(w->texto[tema], sizeof w->texto[tema], "%s", s);
    guardar_semana(sem);
    sonido(S_DISCO2);
    if (sfoco < 3) sfoco++;
}
static void tema_frase(int i) {
    Semana *w = semana(sem);
    if (i == 7) pedir_texto(TEMAS[tema], w ? w->texto[tema] : "", tema_puesto); else tema_puesto(FRASE[tema][i]);
}
static void reporte_a(int i) { static const char *R[3] = {"Pendiente", "Enviado", "Revisado"}; Semana *w = semana(sem); if (w) { snprintf(w->reporte, sizeof w->reporte, "%s", R[i]); guardar_semana(sem); sonido(S_DISCO2); } }
static void semana_abajo(void) {
    Semana *w = semana(sem);
    float q;
    int va = -1;
    if (!w) { parrafo(TXT, 20, 90, 16, GRIS, 280, 21, 3, "Esta semana no está en tu hoja. Sincroniza o cambia de semana con L y R."); }
    else {
        for (int i = 0; i < 3; i++) {
            float y = 8 + i * 50;
            if (zona(10, y, 300, 45, &q)) { sfoco = i; va = i; }
            redondo(10 + q * 1.5f, y + q, 300 - 3 * q, 45 - 2 * q, 9, PANEL);
            letra(DAT, 22, y + 17, 13, AMARILLO, IZQ, 0, TEMAS[i]);
            char l[60];                                     // primera linea, recortada
            size_t n = strcspn(w->texto[i], "\n");
            if (n > 44) { n = 44; while (n && (w->texto[i][n] & 0xC0) == 0x80) n--; snprintf(l, sizeof l, "%.*s…", (int)n, w->texto[i]); } else snprintf(l, sizeof l, "%.*s", (int)n, w->texto[i]);
            letra(TXT, 22, y + 36, 15.5f, l[0] ? TIZA : GRIS, IZQ, 276, l[0] ? l : "Toca para poner");
        }
        bool f = !strcmp(w->fotos, "Sí");
        if (zona(10, 160, 147, 40, &q)) { sfoco = 3; va = 3; }
        redondo(10 + q, 160 + q, 147 - 2 * q, 40 - 2 * q, 9, PANEL);
        letra(TXT, 22, 185, 15, TIZA, IZQ, 0, "Fotos hechas");
        redondo(127, 169, 22, 22, 5, f ? VERDE : PANEL2);
        if (f) tick(138, 180, 1.1f, TINTA);
        if (zona(163, 160, 147, 40, &q)) { sfoco = 4; va = 4; }
        redondo(163 + q, 160 + q, 147 - 2 * q, 40 - 2 * q, 9, PANEL);
        letraf(TXT, 175, 177, 12.5f, GRIS, IZQ, 124, "Reporte a %s", coach[0] ? coach : "tu coach");
        letra(DAT, 175, 193, 14, !strcmp(w->reporte, "Pendiente") || !w->reporte[0] ? AMARILLO : VERDE, IZQ, 0, w->reporte[0] ? w->reporte : "Pendiente");
        if (sfoco < 3) cursor(8, 10, 8 + sfoco * 50, 300, 45, 9); else cursor(8, sfoco == 3 ? 10 : 163, 160, 147, 40, 9);
    }
    letra(TXT, 160, 216, 12.5f, GRIS, CEN, 300, "El texto para mandar se guarda en la SD: reporte_semana_N.txt");
    float x = 12; x += tecla(x, 235, "A", "Cambiar"); x += tecla(x, 235, "L / R", "Otra semana"); tecla(x, 235, "B", "Salir");
    if (repite(KEY_UP)) sfoco = sfoco >= 3 ? 2 : sfoco ? sfoco - 1 : 0;
    if (repite(KEY_DOWN) && sfoco < 3) sfoco++;
    if (repite(KEY_RIGHT) && sfoco == 3) sfoco = 4;
    if (repite(KEY_LEFT) && sfoco == 4) sfoco = 3;
    if (pulsa(KEY_L) && sem > 1) { semana_poner(sem - 1); sonido(S_TOQUE); }
    if (pulsa(KEY_R) && sem < semana_de(hoy())) { semana_poner(sem + 1); sonido(S_TOQUE); }
    if (pulsa(KEY_A)) { va = sfoco; sonido(S_TOQUE); }
    if (pulsa(KEY_B)) { ir(&P_INICIO); return; }
    if (!w || va < 0) return;
    if (va < 3) { tema = va; elegir(TEMAS[va], FRASE[va], 8, -1, tema_frase); }
    else if (va == 3) { strcpy(w->fotos, !strcmp(w->fotos, "Sí") ? "No" : "Sí"); guardar_semana(sem); sonido(S_DISCO2); }
    else { static const char *R[3] = {"Pendiente", "Enviado", "Revisado"}; elegir("¿Has mandado el reporte?", R, 3, !strcmp(w->reporte, R[2]) ? 2 : !strcmp(w->reporte, R[1]), reporte_a); }
}
const Pantalla P_SEMANA = {semana_arriba, semana_abajo, semana_entrar, 1, M_MENU};
