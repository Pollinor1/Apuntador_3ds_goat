# Instalar y usar

**Necesitas:** una 3DS con custom firmware y [FBI](https://github.com/Steveice10/FBI), WiFi de 2,4 GHz con WPA2 y el Apps Script del apuntador ya publicado.

1. Consigue `apuntador-3ds.cia`: en GitHub, pestaña **Actions** → último trabajo → `apuntador-3ds`. También puedes [compilarlo](COMPILAR.md).
2. Copia el `.cia` en la carpeta `cias` de la SD.
3. Crea `3ds/apuntador`, copia ahí `config.ejemplo.json`, renómbralo a `config.json` y pon tu URL y tu clave.
4. En la consola: **FBI → SD → cias → apuntador-3ds.cia → Install CIA**.
5. Abre la app desde el menú HOME y pulsa **SINCRONIZAR**. Solo hace falta WiFi para sincronizar.

Para actualizar, instala el `.cia` nuevo encima. Tus datos se conservan.

## Entrenar

1. **ENTRENAR** → elige la sesión → elige el ejercicio en el mapa.
2. Ajusta peso, reps y RIR y pulsa **HECHA**. Se guarda en la SD al momento.
3. Descansa. Suena una campana al acabar.
4. Al final, puntúa el entreno y pulsa **GUARDAR Y SINCRONIZAR**, o B para subirlo otro día.

| Pantalla | Botón | Qué hace |
|---|---|---|
| Todas | SELECT | Quitar o poner la música |
| Elegir | X | Cambiar la fecha |
| Mapa | Y / X | Terminar / nota del ejercicio |
| Serie | Cruceta | Elegir y cambiar peso, reps o RIR |
| Serie | Tocar el peso | Escribirlo con números |
| Serie | L / R | Serie anterior o siguiente, para corregir |
| Serie | X | Mover pines (Prime) |
| Descanso | L / R | 30 segundos menos o más |
| Diario y semana | L / R | Otro día u otra semana |

## Si falla la sincronización

Lo apuntado sigue en la SD y se sube la próxima vez.

| Qué pone | Qué hacer |
|---|---|
| `Falta el archivo config.json` | No está en `3ds/apuntador` o se llama `config.json.txt` |
| `Sin WiFi` | Conéctala en Configuración de la consola |
| `Google no se fía de la fecha` | Corrige la fecha y la hora |
| `Clave incorrecta` | `token` no coincide con la propiedad `TOKEN` del script |
| `Rechazado` en rojo | Toca esa línea para ver el motivo y dejarlo o descartarlo |

## Archivos en la SD (`3ds/apuntador`)

| Archivo | Qué es |
|---|---|
| `pendiente.json` | Lo que falta por subir. **No lo borres** |
| `datos.json` | Lo último que se bajó de la hoja |
| `historial_consola.csv` | Copia de cada serie guardada en la consola |
| `reporte_semana_N.txt` | El texto para tu coach |
