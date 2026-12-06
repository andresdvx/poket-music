# Validación de Poket Music

El ZIP contiene `3ds/poket-music/poket-music.3dsx`. Extrae su contenido en la raíz de la SD y abre Poket Music desde Homebrew Launcher. La ruta de música predeterminada es `/Music/`. Si aparece un error de NDSP, comprueba `/3ds/dspfirm.cdc`. [Instrucciones de devkitPro](https://github.com/devkitPro/3ds-examples/tree/master/audio)

## Pruebas en consola

Registra el modelo, la versión del sistema y el método de lanzamiento. Repite la lista en Old y New Nintendo 3DS antes de dar por validada la distribución.

| Prueba | Resultado esperado |
| --- | --- |
| Arranque y salida | Arrancan ambas pantallas. Settings muestra la versión instalada. HOME indica dónde salir y Exit devuelve el control al menú o al launcher. |
| Tono y formatos | Suena el tono de prueba y se reproducen WAV PCM, MP3 y Ogg Vorbis desde la SD. |
| Transporte | Pausa, reanudación y saltos funcionan. Saltar al final desde pausa conserva la pausa. |
| Cola y errores | La siguiente canción empieza al terminar la anterior. Repetición y orden aleatorio respetan la configuración. Un archivo inválido genera un error o se omite si quedan pistas en la cola. |
| Biblioteca | El escaneo, la búsqueda, las carpetas y las portadas funcionan. Al reescanear los archivos sin cambios se reutilizan los metadatos. |
| Persistencia | Se conservan volumen, apariencia, listas, historial y punto de reanudación tras salir y volver a abrir. |
| Espectro | Las barras siguen el audio y se vacían al pausar. En Old 3DS comprueba que no aparecen cortes durante una pista y un escaneo simultáneo. |
| Suspensión y restauración | Cierra y abre la tapa durante una pista. Comprueba la continuidad con auriculares y que las pantallas se restauren al abrir la consola. |

La reproducción con tapa cerrada sigue en investigación. Consulta [Closed-Lid Playback](closed-lid-playback.md).
