# Closed-Lid Playback

Hito del roadmap posterior al motor de audio y a la cola de reproducción. Su objetivo es mantener el audio y el avance automático de pista con la tapa cerrada, con el renderizado detenido y el menor consumo posible.

## APIs de la primera implementación

| Servicio | Aplicación y límites |
| --- | --- |
| APT | `aptSetSleepAllowed` configura la política de suspensión mientras la aplicación está activa. `aptIsSleepAllowed` permite guardar el valor previo. `aptHook` notifica suspensión, restauración, sueño, despertar y salida. Hay que comprobar cuándo participa el homebrew en la negociación de suspensión. |
| PTMU | `PTMU_GetShellState` consulta si la tapa está abierta o cerrada. Su disponibilidad y comportamiento requieren pruebas con el CIA instalado. |
| GSP | `GSPLCD_PowerOffAllBacklights` y `GSPLCD_PowerOnAllBacklights` controlan la retroiluminación. El bucle también deja de dibujar y desactiva el espectro. |
| NDSP y DSP | El trabajador de audio conserva la alimentación de buffers NDSP y reporta errores y cuadros perdidos. `DSP_GetHeadphoneStatus` permite consultar la conexión de auriculares. La detección de una desconexión y la ruta de salida resultante se deben validar en consola. |

Fuentes primarias de libctru. [APT](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/apt.h), [PTMU](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/ptmu.h), [GSP LCD](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/gsplcd.h), [GSP GPU](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/gspgpu.h), [NDSP](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/ndsp/ndsp.h), [DSP](https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/dsp.h).

## Comportamiento en v0.1.3

`PowerManager` es independiente del motor gráfico. Con **Settings → Play with lid closed** habilitado, solicita mantener despierta la aplicación desde el arranque, antes de inicializar los gráficos, y conserva la solicitud durante la carga y reproducción en primer plano. Usa las llamadas de retroiluminación con máscara para ambas pantallas. Esta secuencia se adoptó tras comparar el flujo de inicialización de Fruit Tunes. [Código de referencia de Fruit Tunes](https://github.com/mkworldbigfan/Fruit-Tunes/blob/main/source/main.c)

Con la tapa cerrada detiene la presentación y apaga la retroiluminación, mientras el trabajador de audio alimenta NDSP y el controlador mantiene el avance de la cola.

Al reabrir, restaura la retroiluminación y la presentación. Al pausar, detener, llegar al final de la cola, ir a HOME o salir, devuelve al sistema la política de suspensión previa. Si PTMU o GSP fallan, la solicitud de APT sigue activa y la gestión adicional de pantallas se desactiva. El audio en segundo plano al abrir HOME queda fuera de esta implementación.

## Validación en hardware

En Old y New Nintendo 3DS, registrar modelo, firmware y método de lanzamiento. Probar cierre y reapertura repetidos, transición de pista con tapa cerrada, pausa, fin de cola, salida al menú HOME y desconexión de auriculares. Verificar restauración de pantalla y suspensión normal tras un error. Medir continuidad de audio, cuadros perdidos y consumo con tapa abierta, tapa cerrada con audio y suspensión normal.

La música se interrumpió al cerrar una consola con v0.1.1 y v0.1.2. En v0.1.3, **Settings** indica si APT permite la suspensión, si PTMU detectó el cierre y cuántos eventos de suspensión recibió la aplicación. Si vuelve a interrumpirse, registra esos valores y comprueba si el tiempo de la pista avanzó con la tapa cerrada. Repite con auriculares con cable para distinguir la suspensión de un cambio en la salida de audio. Queda pendiente confirmar el comportamiento de v0.1.3 en hardware.

## Si el tiempo avanza pero el sonido se corta

La prueba en consola confirmó que la pista sigue avanzando con la tapa cerrada. Prueba primero con auriculares conectados al jack antes de cerrar la tapa. El estado de reproducción y la ruta física del sonido se controlan por separado. Fruit Tunes consulta si hay auriculares y ajusta la ganancia, mientras que Rosalina ofrece un ajuste de ruta a nivel de sistema. [Fruit Tunes](https://github.com/mkworldbigfan/Fruit-Tunes/blob/main/source/main.c) · [Código de Rosalina](https://github.com/LumaTeam/Luma3DS/blob/master/sysmodules/rosalina/source/menus/sysconfig.c)

Si quieres probar los altavoces integrados y tu versión de Luma3DS ofrece la opción, abre Rosalina y selecciona **System configuration → Set audio routing… → Force speakers**. Vuelve a **Auto (default)** al terminar, ya que el ajuste se aplica a toda la consola. La opción está disponible desde Luma3DS v13.5. [Notas de Luma3DS v13.5](https://github.com/LumaTeam/Luma3DS/releases/tag/v13.5)
