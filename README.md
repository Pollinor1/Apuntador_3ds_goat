<p align="center">
  <img src="docs/img/portada.webp" width="100%" alt="Apuntador 3DS: registro de entrenos en C para Nintendo 3DS">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Nintendo-3DS-E5383B" alt="Nintendo 3DS">
  <img src="https://img.shields.io/badge/hecho_en-C-2F7BE8?logo=c&logoColor=white" alt="Hecho en C">
  <img src="https://img.shields.io/badge/Google_Sheets-34A853?logo=googlesheets&logoColor=white" alt="Google Sheets">
  <img src="https://img.shields.io/badge/licencia-no_comercial-FFC629" alt="Licencia no comercial">
</p>

<p align="center">
  <a href="docs/INSTALAR.md"><b>Instalar y usar</b></a> &nbsp;&nbsp;│&nbsp;&nbsp;
  <a href="docs/COMPILAR.md"><b>Compilar</b></a>
</p>

**Aplicación homebrew en C para Nintendo 3DS que registra entrenos y los sincroniza con Google Sheets.** Se instala como título en el menú HOME, funciona sin conexión y guarda todo en la tarjeta SD.

| | |
|:--|:--|
| **Gráficos** | citro2d / citro3d, dibujo vectorial en las dos pantallas |
| **Red** | libcurl + mbedTLS, TLS 1.2 |
| **Audio** | NDSP, o CSND si falta el firmware del DSP |
| **Formato** | `.cia` (menú HOME) y `.3dsx` (Homebrew Launcher) |

<br>

<img src="docs/img/barra.png" width="100%" alt="">

## <img src="docs/img/disco20.png" width="28" align="top" alt=""> Registro de series

<img src="docs/img/serie.png" align="right" width="36%" alt="Pantalla de una serie, con la barra cargada arriba y los números abajo">

La pantalla de arriba muestra **la carga**. La de abajo, **los controles**.

- **Desglose por lado** con discos de 20, 10, 5, 2,5 y 1,25 kg.
- **Dibujo según el ejercicio:** barra, mancuerna, placas o Prime.
- **Récord** cuando sube el 1RM estimado: `kg × (1 + reps / 30)`.

| Control | Acción |
|:--|:--|
| <kbd>▲</kbd> <kbd>▼</kbd> | Elegir peso, reps o RIR |
| <kbd>◀</kbd> <kbd>▶</kbd> | Cambiar el valor |
| <kbd>A</kbd> | Guardar la serie |
| <kbd>L</kbd> <kbd>R</kbd> | Serie anterior o siguiente |

<br clear="all">

<br>

<img src="docs/img/barra.png" width="100%" alt="">

## <img src="docs/img/disco10.png" width="28" align="top" alt=""> Máquinas Prime

<img src="docs/img/pines.png" align="right" width="36%" alt="Reparto de discos entre los tres pines de una máquina Prime">

Máquinas de discos con **tres pines**. Cada uno cambia dónde aprieta más el ejercicio:

| Pin | Aprieta | S1 | S2 | S3 |
|:--|:--|:-:|:-:|:-:|
| **1** · centro | En medio | 75 % | 50 % | 25 % |
| **2** · abajo | Al final | — | — | — |
| **3** · arriba | Al inicio | 25 % | 50 % | 75 % |

El reparto es automático, en pasos de 2,5 kg. También se pueden **arrastrar los discos** entre pines, y se recuerda por ejercicio y serie.

<br clear="all">

<br>

<img src="docs/img/barra.png" width="100%" alt="">

## <img src="docs/img/disco5.png" width="28" align="top" alt=""> Sesión completa

<p align="center">
  <img src="docs/img/mapa.png" width="23%" alt="Mapa de la sesión">
  <img src="docs/img/descanso.png" width="23%" alt="Descanso">
  <img src="docs/img/record.png" width="23%" alt="Récord">
  <img src="docs/img/final.png" width="23%" alt="Resumen final">
</p>

<p align="center"><b>Mapa</b> &nbsp;│&nbsp; <b>Descanso</b> &nbsp;│&nbsp; <b>Récord</b> &nbsp;│&nbsp; <b>Resumen</b></p>

<br>

<img src="docs/img/barra.png" width="100%" alt="">

## <img src="docs/img/disco2.png" width="28" align="top" alt=""> Diario y métricas

<img src="docs/img/diario.png" align="right" width="36%" alt="Diario con los datos de la mañana, el entreno y la noche">

**Diario**<br>
12 campos en tres bloques. Cada dato se guarda por separado, y al subir **solo se envían los campos cambiados**.

**Revisión semanal**<br>
Medias de peso, pasos, agua y sensaciones, con la diferencia respecto a la semana anterior.

**Progreso**<br>
Gráfica por ejercicio de 1RM, peso máximo o volumen, con las últimas 24 sesiones.

**Reporte**<br>
Genera un `.txt` en la SD para el entrenador.

<br clear="all">

<br>

<img src="docs/img/barra.png" width="100%" alt="">

## <img src="docs/img/disco20.png" width="28" align="top" alt=""> Sincronización

<p align="center">
  <img src="docs/img/flujo.png" width="100%" alt="La consola se comunica con Apps Script, y este con Google Sheets">
</p>

- **TLS propio:** no usa el cifrado del sistema, que es antiguo. Lleva sus certificados raíz en `romfs` y valida el servidor.
- **En otro hilo:** la interfaz sigue respondiendo y se puede cancelar.
- **Por lotes de 4** y con confirmación por elemento. Repetir una subida **no duplica filas**.
- **Mismo protocolo** que el [Apuntador de Raspberry](https://github.com/Pollinor1/Apuntador_goat): `ping`, `push` y `pull` en JSON.

> [!TIP]
> La fecha de la consola tiene que estar bien. Si no, los certificados se rechazan y los entrenos se guardan en otro día.

<br>

<img src="docs/img/barra.png" width="100%" alt="">

## <img src="docs/img/disco10.png" width="28" align="top" alt=""> Almacenamiento

En `sdmc:/3ds/apuntador/`:

| Archivo | Contenido |
|:--|:--|
| `config.json` | URL y clave |
| `datos.json` | Última descarga: plan, historial y diario |
| `pendiente.json` | Cola de cambios sin subir |
| `pines.json`, `ajustes.json` | Reparto de discos y ajustes |
| `historial_consola.csv` | Cada serie guardada. **Nunca se borra** |
| `registro.txt` | Detalle de la última sincronización |

Cada JSON se escribe primero en `.tmp` y conserva una copia `.bak`. Si uno se corrompe, se recupera el anterior.

<br>

<img src="docs/img/barra.png" width="100%" alt="">

## <img src="docs/img/disco5.png" width="28" align="top" alt=""> Audio

Efectos y música **sintetizados por código** en Python, sin muestras de terceros:

| | Formato | Generador |
|:--|:--|:--|
| **Efectos** | PCM16 mono, 32 kHz | `herramientas/sonidos.py` |
| **Música** | PCM16 mono, 22,05 kHz, en bucle | `herramientas/musica.py` |

<kbd>SELECT</kbd> quita la música en cualquier pantalla.

<br>

<img src="docs/img/barra.png" width="100%" alt="">

## <img src="docs/img/disco2.png" width="28" align="top" alt=""> Instalar y compilar

> [!TIP]
> **Incluye la hoja lista para usar:** [Plantilla_Apuntador.xlsx](plantilla/Plantilla_Apuntador.xlsx). Súbela a tu Google Drive, conviértela en hoja de Google y rellena tu plan. Pasos en **[INSTALAR.md](docs/INSTALAR.md)**.

**Instalar:** con custom firmware y [FBI](https://github.com/Steveice10/FBI), copia el `.cia` a la SD e instálalo. Pasos en **[INSTALAR.md](docs/INSTALAR.md)**.

**Compilar:** con [devkitPro](https://devkitpro.org/wiki/Getting_Started) y [makerom](https://github.com/3DSGuy/Project_CTR/releases):

```bash
pacman -S 3ds-dev 3ds-curl 3ds-mbedtls 3ds-zlib
make                                  # .3dsx
make cia MAKEROM=/ruta/a/makerom      # .cia
```

Detalles en **[COMPILAR.md](docs/COMPILAR.md)**.

> [!IMPORTANT]
> `config.json` lleva tu clave. Está en `.gitignore`: **no lo subas nunca**.

<details>
<summary><b>Estructura del código y pruebas</b></summary>

| Ruta | Contenido |
|:--|:--|
| `source/datos.c` | Plan, historial, diario y cola |
| `source/sinc.c`, `hoja.c`, `red.c` | Sincronización, protocolo y HTTPS |
| `source/entreno.c` | Mapa, serie, pines, descanso, récord y resumen |
| `source/inicio.c`, `diario.c`, `progreso.c` | Resto de pantallas |
| `source/comun.c`, `ui.c` | Navegación, animaciones y botones |
| `source/ui_3ds.c`, `sonido.c` | Capa de la consola |
| `apps_script/Code.gs` | Puente con Google Sheets |
| `plantilla/` | Hoja de ejemplo para Google Sheets |
| `pc/` | Simulador y pruebas en el PC |

`pc/probar.sh` compila los datos y la red con AddressSanitizer y los prueba contra el `Code.gs` real, con hojas simuladas.

</details>

<details>
<summary><b>Créditos</b></summary>

- `source/cJSON.c`: Dave Gamble y colaboradores (MIT).
- `romfs/cacert.pem`: certificados raíz públicos de Google Trust Services y GlobalSign.
- Letra: Barlow (SIL Open Font), convertida al formato de la consola.
- Proyecto de aficionado, sin relación con Nintendo ni con Prime Fitness.

</details>

---

Las capturas llevan datos inventados.

**Licencia:** [PolyForm Noncommercial 1.0.0](LICENSE.md). Puedes usarlo, modificarlo y compartirlo sin fines comerciales si mantienes el aviso de autor. Las piezas de terceros conservan su propia licencia.
