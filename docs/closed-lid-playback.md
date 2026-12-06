# Closed-Lid Playback

Hito del roadmap posterior al motor de audio y a la cola de reproducción. Su objetivo es mantener el audio y el avance automático de pista con la tapa cerrada, con el renderizado detenido y el menor consumo posible.

## APIs candidatas

| Servicio | Aplicación y límites |
| --- | --- |
| APT | `aptSetSleepAllowed` configura la política de suspensión mientras la aplicación está activa. `aptIsSleepAllowed` permite guardar el valor previo. `aptHook` notifica suspensión, restauración, sueño, despertar y salida. Hay que comprobar cuándo participa el homebrew en la negociación de suspensión. |
| PTMU | `PTMU_GetShellState` consulta si la tapa está abierta o cerrada. Su disponibilidad, latencia y comportamiento durante la transición requieren pruebas con Homebrew Launcher. |
| GSP | `GSPLCD_PowerOffAllBacklights` y `GSPLCD_PowerOnAllBacklights` controlan la retroiluminación si el servicio está disponible. `GSPGPU_SetLcdForceBlack` controla la salida negra. El bucle gráfico deberá detener su propio renderizado. |
| NDSP y DSP | El trabajador de audio conserva la alimentación de buffers NDSP y reporta errores y cuadros perdidos. `DSP_GetHeadphoneStatus` permite consultar la conexión de auriculares. La detección de una desconexión y la ruta de salida resultante se deben validar en consola. |

Fuentes primarias de libctru. [APT](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/apt.h), [PTMU](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/ptmu.h), [GSP LCD](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/gsplcd.h), [GSP GPU](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/gspgpu.h), [NDSP](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/ndsp/ndsp.h), [DSP](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/dsp.h).

## Diseño previsto

`PowerManager` será independiente del motor gráfico. Recibirá el estado de `AudioEngine` y publicará el estado de la tapa y de la presentación. Solo solicitará impedir la suspensión durante la reproducción activa y con la función habilitada. Al cerrar la tapa, se evaluará detener la presentación y apagar la retroiluminación mientras el trabajador de audio sigue alimentando NDSP y la cola puede avanzar.

Al reabrir, se restaurarán la retroiluminación y la presentación. Al pausar, detener, llegar al final de la cola, perder el primer plano o salir, se devolverá al sistema la política de suspensión previa. Si falla un servicio requerido, se restaurará el estado previo y se usará la suspensión normal.

## Validación en hardware

En Old y New Nintendo 3DS, registrar modelo, firmware y método de lanzamiento. Probar cierre y reapertura repetidos, transición de pista con tapa cerrada, pausa, fin de cola, salida al menú HOME y desconexión de auriculares. Verificar restauración de pantalla y suspensión normal tras un error. Medir continuidad de audio, cuadros perdidos y consumo con tapa abierta, tapa cerrada con audio y suspensión normal.

Estado actual. APIs identificadas en libctru. Implementación y validación física pendientes.
