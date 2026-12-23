# Instalar y usar

**Necesitas:** una 3DS con custom firmware y [FBI](https://github.com/Steveice10/FBI), WiFi de 2,4 GHz con WPA2 y una cuenta de Google.

> [!TIP]
> ¿Ya usas el [Apuntador de Raspberry](https://github.com/Pollinor1/Apuntador_goat)? Salta a la parte C y pon la misma URL y la misma clave.

## A · La hoja de Google

1. Descarga **[Plantilla_Apuntador.xlsx](../plantilla/Plantilla_Apuntador.xlsx)** (botón de descarga, arriba a la derecha).
2. Súbela a tu [Google Drive](https://drive.google.com) y ábrela.
3. **Archivo → Guardar como hoja de cálculo de Google.** Se crea una copia: usa esa y borra el `.xlsx`.
4. En la pestaña `INICIO`, pon el lunes en que empiezas (celda amarilla).
5. En la pestaña `PLAN`, cambia los ejercicios de ejemplo por los tuyos.
6. Copia el ID de la hoja. Es el texto largo de la dirección, entre `/d/` y `/edit`.

> [!IMPORTANT]
> No cambies el nombre de las pestañas ni el orden de las columnas. El script las busca por su posición.

<details>
<summary><b>Qué hay en cada pestaña</b></summary>

| Pestaña | Quién la rellena | Columnas |
|:--|:--|:--|
| `INICIO` | **Tú** | C8: el lunes en que empiezas |
| `PLAN` | **Tú** | A sesión, B n.º, C ejercicio, D detalle, E series, F-H reps de cada serie, I nota (`RIR 1-2`), J Prime (`Sí`) |
| `REGISTRO` | El apuntador | A fecha, B sesión, C ejercicio, D serie, E kg, F reps, G RIR, H nota |
| `REGISTRO DIARIO` | El apuntador | D tipo, E entreno, F peso, G pasos, I cardio, J agua, K-M sensaciones, N comida libre, O suplementos, P notas |
| `REVISIÓN SEMANAL` | El apuntador | R fotos, S reporte, T sensaciones, U ajustes |

Las columnas grises son cálculos. Los datos empiezan en la fila 4.

</details>

## B · El puente (Apps Script)

1. Entra en <https://script.google.com> → **Nuevo proyecto** → llámalo `Apuntador`.
2. Borra lo que haya y pega **[Code.gs](../apps_script/Code.gs)**.
3. En `SHEET_ENTRENO`, arriba del todo, pon el ID de tu hoja.
4. ⚙ **Configuración del proyecto** → **Propiedades del script** → **Añadir propiedad**. Nombre `TOKEN`, valor una clave larga inventada por ti.
5. **Implementar → Nueva implementación → Aplicación web**. Ejecutar como **Yo**, acceso **Cualquier persona**. Acepta los permisos.
6. Copia la URL que acaba en `/exec` y ábrela en el navegador. Debe salir `{"ok":true,...}`.

Si cambias el código: **Gestionar implementaciones → ✏ → Versión nueva**.

## C · La consola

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
