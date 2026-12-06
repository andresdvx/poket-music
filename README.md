# Poket Music

*Your music in your pocket.*

Versión 0.0.1 para Nintendo 3DS. La pantalla superior muestra **Now Playing**. La inferior ofrece controles táctiles y selección de fuentes para reproducir un tono y archivos WAV PCM, MP3 y Ogg Vorbis desde la SD.

## Compilar

Instala el grupo `3ds-dev` de devkitPro, que proporciona Citro2D y Citro3D. En Windows, abre la terminal MSYS2 de devkitPro y entra al directorio del proyecto.

```sh
export DEVKITPRO=/opt/devkitpro
export DEVKITARM="$DEVKITPRO/devkitARM"
export PATH="$DEVKITPRO/tools/bin:$DEVKITARM/bin:$PATH"
make
```

Usa la ruta de tu instalación si difiere de `/opt/devkitpro`. El resultado es `poket-music.3dsx` en la raíz del proyecto. `make clean` elimina los archivos de compilación.

## Probar en Nintendo 3DS

1. Copia `poket-music.3dsx` a `/3ds/poket-music/poket-music.3dsx` en la tarjeta SD.
2. Abre **Poket Music** desde Homebrew Launcher. Comprueba que **Now Playing** aparece arriba y que abajo puedes alternar entre **Player**, **Sources** y **Settings**.
3. Toca **Play** o pulsa **X** al arrancar para reproducir el tono de 440 Hz durante dos segundos. Comprueba el estado, la portada predeterminada y el avance de la barra.
4. En **Settings**, toca el selector de tema y verifica que se actualizan ambas pantallas. El tema se aplica durante la sesión. Toca **Exit to Homebrew Launcher** para salir.

### Probar NDSP y los decodificadores

Si NDSP no inicia, comprueba que la SD contiene `/3ds/dspfirm.cdc`. El ejemplo oficial de devkitPro indica cómo extraerlo mediante el menú Rosalina de Luma3DS. [Requisitos de los ejemplos de audio](https://github.com/devkitPro/3ds-examples/tree/master/audio)

1. Copia `test.wav`, `test.mp3` y `test.ogg` a `/Music/` en la SD. Usa audio mono o estéreo entre 8 y 48 kHz. Para WAV, usa RIFF/WAVE con PCM entero de 8, 16, 24 o 32 bits.
2. Toca **Sources** o pulsa **Y**, elige el archivo y comprueba que regresas a **Player** mientras empieza la reproducción. Pulsa **X** para pausar y otra vez para reanudar.
3. En una pista de más de 10 segundos, prueba **−5 sec** y **+5 sec** durante la reproducción y en pausa. Comprueba que el contador cambia y que **X** reanuda desde el punto elegido.
4. Toca **Stop**. Reinicia el archivo y deja que termine. Comprueba que se oye el último bloque y que el estado cambia al terminar. Sal de la aplicación durante una pista para comprobar que se detiene el audio.
5. Renombra temporalmente un archivo o coloca un archivo de formato incorrecto en su ruta de prueba. Comprueba que se muestra un error y que puedes volver a reproducir al restaurar el archivo.

| Control físico | Acción |
| --- | --- |
| **A** | Activa el elemento enfocado |
| **Arriba / Abajo** | Cambia el foco |
| **X** | Reproduce, pausa o reanuda |
| **Izquierda / Derecha** o **L / R** | Retrocede o avanza cinco segundos |
| **Y** | Abre Sources |
| **SELECT** | Alterna entre Player y Sources |
| **START** | Abre o cierra Settings |
| **B** | Regresa a Player |

## Decisiones técnicas

El Makefile utiliza las reglas `3ds_rules` de devkitARM y empaqueta los metadatos de Homebrew dentro del archivo 3DSX. Citro2D dibuja las dos pantallas con la fuente del sistema y una portada de disco construida con primitivas. El diseño comparte las coordenadas de cada control con la detección táctil. La interfaz lee el estado, la pista y el tiempo a través de una instantánea del motor de audio. Hasta integrar la biblioteca, **Sources** ofrece los archivos de prueba y la pantalla superior muestra los nombres de archivo con artista y álbum sin identificar. [Ejemplo oficial de primitivas 2D](https://github.com/devkitPro/3ds-examples/tree/master/graphics/gpu/2d_shapes)

```sh
arm-none-eabi-g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude -fsyntax-only tests/navigation.cpp
```

[Plantilla oficial de devkitPro](https://github.com/devkitPro/3ds-examples/tree/master/templates/application)

El trabajador de audio realiza la lectura en SD y mantiene tres buffers PCM reutilizables en memoria lineal. Solo vuelve a llenar un buffer cuando NDSP deja de usarlo y sincroniza la caché antes de encolarlo. La sesión NDSP se cierra antes de liberar los buffers. El firmware y el comportamiento al suspender requieren validación en hardware. [Ejemplo oficial de streaming PCM](https://github.com/devkitPro/3ds-examples/tree/master/audio/streaming)

Los tres formatos devuelven PCM16 a través de `AudioDecoder`. El salto temporal vacía la salida y reinicia NDSP desde la posición seleccionada; el contador se estima a partir del buffer y la posición que reporta NDSP. La creación del índice MP3 puede recorrer el archivo en el trabajador de audio. Se admite una pista Vorbis por archivo. Las revisiones, licencias y límites de memoria están en [third_party/README.md](third_party/README.md).

La prueba del lector WAV se ejecuta con un compilador C++17 de escritorio. Pasa una ruta libre para el archivo temporal de prueba.

```sh
mkdir -p build
c++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/wav.cpp source/wav.cpp -o build/test-wav
./build/test-wav build/wav-test-fixture.wav
```

Para comprobar los formatos comprimidos en escritorio, usa un MP3 y un Ogg Vorbis válidos dentro de los límites indicados, cada uno con más de 1024 muestras por canal.

```sh
cc -std=c99 -O2 -DSTB_VORBIS_NO_PUSHDATA_API -c third_party/stb/stb_vorbis.c -o build/stb_vorbis-host.o
c++ -std=c++17 -Iinclude -isystem third_party/minimp3 -isystem third_party/stb \
    tests/compressed_audio.cpp source/mp3.cpp source/vorbis.cpp build/stb_vorbis-host.o -o build/test-compressed
./build/test-compressed build/test.mp3 build/test.ogg
```

## Roadmap

La siguiente fase añade el explorador, el escaneo de la biblioteca, metadatos, portadas y búsqueda. La investigación de gestión energética y reproducción con la tapa cerrada continúa después de disponer de un motor de audio y una cola funcionales.

[Closed-Lid Playback](docs/closed-lid-playback.md)
