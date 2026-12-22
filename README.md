# Apuntador 3DS

Apunta entrenos y diario en una Nintendo 3DS con custom firmware, y lo sincroniza con las mismas hojas de Google que el apuntador de la Raspberry. Se instala en el menú HOME, funciona sin WiFi y usa las dos pantallas, el táctil y los botones.

![Pantallas](docs/img/todas.png)

*Capturas con datos inventados.*

## Qué hace

- **Entrenar:** propone la sesión que toca, enseña tu última marca y apunta peso, reps y RIR. Los discos se cargan solos en la barra.
- **Máquinas Prime:** reparte el peso entre los pines (75/25, 50/50, 25/75) y deja mover discos a mano, también al pin 2.
- **Descanso:** cuenta atrás con campana. Aviso de récord cuando superas tu mejor 1RM.
- **Diario a pocos:** cada dato se guarda en cuanto lo pones.
- **Revisión semanal, progreso por ejercicio** y texto para el coach en la SD.
- **Sincronizar:** sube lo pendiente y baja el plan. Repetirlo no duplica nada.
- **Música y efectos** propios, que se pueden quitar.

## Empezar

1. [Instalar y usar](docs/INSTALAR.md)
2. [Compilar y probar](docs/COMPILAR.md)

## Tus datos no van aquí

`config.json` lleva tu clave y está en `.gitignore`. No lo subas nunca.

## Créditos

`source/cJSON.c` es de Dave Gamble y colaboradores (licencia MIT). `romfs/cacert.pem` contiene certificados raíz públicos de Google Trust Services y GlobalSign. Las letras son Barlow (SIL Open Font), convertidas al formato de la consola. La música y los sonidos están sintetizados desde cero con `herramientas/`.

## Licencia

[PolyForm Noncommercial 1.0.0](LICENSE.md): puedes usarlo, modificarlo y compartirlo sin fines comerciales si mantienes el aviso de autor. Las piezas de terceros conservan su propia licencia.
