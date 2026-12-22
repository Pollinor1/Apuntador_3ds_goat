# Compilar y probar

**En GitHub:** cada `push` lo compila. Pestaña **Actions** → último trabajo.

**En tu PC:** instala [devkitPro](https://devkitpro.org/wiki/Getting_Started) con soporte de 3DS y, en su terminal:

```
pacman -S 3ds-dev 3ds-curl 3ds-mbedtls 3ds-zlib
make
make cia MAKEROM=/ruta/a/makerom
```

`make` crea el `.3dsx`. Para el `.cia` hace falta [makerom](https://github.com/3DSGuy/Project_CTR/releases).

| Archivo | Qué hace |
|---|---|
| `source/datos.c` | Plan, historial, diario y cola de subida |
| `source/sinc.c`, `red.c`, `hoja.c` | Sincronización por HTTPS |
| `source/entreno.c` | Mapa, serie, pines, descanso, récord y final |
| `source/inicio.c`, `diario.c`, `progreso.c` | El resto de pantallas |
| `source/comun.c`, `ui.c` | Navegación, barra, listas y botones |
| `source/ui_3ds.c`, `sonido.c` | Lo que habla con la consola |

**Probar sin consola** (Linux, con Node, Python, cairo y libcurl):

```
pc/probar.sh ../apuntador/tests
```

Ejecuta los datos y la sincronización contra el `Code.gs` real con hojas simuladas. `pc/pantallas.c` dibuja las pantallas en el PC siguiendo un guion.

**Cambiar sonidos o música:** edita `herramientas/`, y desde la raíz (Python con `numpy` y `scipy`):

```
python3 herramientas/sonidos.py
python3 herramientas/musica.py
bannertool makebanner -i marca/cartel.png -a marca/sonido.wav -o marca/cartel.bnr
```
