<p align="center">
  <img src="docs/img/portada.webp" width="100%" alt="Apuntador 3DS: tus entrenos en una consola de bolsillo, con las dos pantallas">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Nintendo-3DS-E5383B" alt="Nintendo 3DS">
  <img src="https://img.shields.io/badge/hecho_en-C-2F7BE8?logo=c&logoColor=white" alt="Hecho en C">
  <img src="https://img.shields.io/badge/Google_Sheets-34A853?logo=googlesheets&logoColor=white" alt="Google Sheets">
  <img src="https://img.shields.io/badge/licencia-no_comercial-FFC629" alt="Licencia no comercial">
</p>

<p align="center">
  <a href="docs/INSTALAR.md"><b>Instalar y usar</b></a> ·
  <a href="docs/COMPILAR.md"><b>Compilar</b></a>
</p>

Una libreta de entrenos con aire de juego. Se instala en el menú HOME, funciona sin WiFi y usa lo mejor de la consola: arriba ves la barra, abajo tocas los números.

### Los discos se cargan solos

<img src="docs/img/serie.png" align="right" width="35%" alt="Pantalla de una serie, con la barra cargada arriba y los números abajo">

Cambias el peso y los discos entran en la barra, cada uno con su golpe. Debajo pone cuáles van en cada lado, para no hacer cuentas entre series.

Peso, repeticiones y RIR se eligen con el dedo o con la cruceta. Pulsas **HECHA** y queda guardado en la tarjeta SD.

Siempre tienes a la vista tu última marca, y te avisa si has hecho **récord**.

En las máquinas de placas y con mancuernas el dibujo cambia, y el sonido también.

<br clear="all">

### Entiende las máquinas Prime

<img src="docs/img/pines.png" align="left" width="35%" alt="Reparto de discos entre los tres pines de una máquina Prime">

Tienen tres pines, y según dónde pongas el peso aprieta más al inicio, en medio o al final del recorrido.

La app reparte los discos sola. La primera serie carga más el centro, y las siguientes van pasando peso al inicio del recorrido.

¿Prefieres otra cosa? **Arrastra los discos de un pin a otro** con el lápiz. Recuerda tu reparto para la próxima vez.

El peso que ves es siempre el de cada brazo.

<br clear="all">

### Del primer ejercicio al resumen

<p align="center">
  <img src="docs/img/mapa.png" width="23%" alt="Mapa de la sesión">
  <img src="docs/img/descanso.png" width="23%" alt="Descanso">
  <img src="docs/img/record.png" width="23%" alt="Récord">
  <img src="docs/img/final.png" width="23%" alt="Resumen final">
</p>

<p align="center"><em>Mapa, descanso, récord y resumen</em></p>

### Más que entrenos

<img src="docs/img/diario.png" align="right" width="35%" alt="Diario con los datos de la mañana, el entreno y la noche">

**Diario a pocos.** El peso al levantarte, los pasos por la noche. Cada dato se guarda en cuanto lo pones.

**Revisión semanal.** Calcula las medias y prepara el texto para tu entrenador.

**Progreso.** Una gráfica por ejercicio: 1RM estimado, mejor peso y volumen.

**Música y sonidos propios**, sintetizados desde cero. Con SELECT quitas la música.

<br clear="all">

### Cómo viajan los datos

<p align="center">
  <img src="docs/img/flujo.png" width="100%" alt="La consola se comunica con Apps Script, y este con Google Sheets">
</p>

Solo hace falta WiFi para sincronizar. Si se corta a medias no se pierde ni se duplica nada: lo que falte se sube la próxima vez.

### Ponlo en tu consola

1. Necesitas una 3DS con custom firmware y [FBI](https://github.com/Steveice10/FBI).
2. [Instala el `.cia`](docs/INSTALAR.md) y copia tu `config.json` a la tarjeta SD.
3. Ábrelo desde el menú HOME y pulsa **SINCRONIZAR**.

> [!IMPORTANT]
> `config.json` lleva tu clave. Está en `.gitignore`: no lo subas nunca.

<details>
<summary><b>Créditos</b></summary>

- `source/cJSON.c`: Dave Gamble y colaboradores (MIT).
- `romfs/cacert.pem`: certificados raíz públicos de Google Trust Services y GlobalSign.
- Letra: Barlow (SIL Open Font), convertida al formato de la consola.
- Proyecto de aficionado, sin relación con Nintendo.

</details>

---

Es la versión de bolsillo del [Apuntador](https://github.com/Pollinor1/Apuntador_goat), hecho con una Raspberry Pi. Capturas con datos inventados.

Licencia [PolyForm Noncommercial 1.0.0](LICENSE.md): puedes usarlo, modificarlo y compartirlo sin fines comerciales si mantienes el aviso de autor. Las piezas de terceros conservan su propia licencia.
