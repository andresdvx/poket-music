# Poket Music

*Your music in your pocket.*

Versión 0.0.1 para Nintendo 3DS. El menú de pruebas reproduce un tono y archivos WAV PCM, MP3 y Ogg Vorbis desde la SD.

## Compilar

Instala el grupo `3ds-dev` de devkitPro. En Windows, abre la terminal MSYS2 de devkitPro y entra al directorio del proyecto.

```sh
export DEVKITPRO=/opt/devkitpro
export DEVKITARM="$DEVKITPRO/devkitARM"
export PATH="$DEVKITPRO/tools/bin:$DEVKITARM/bin:$PATH"
make
```

Usa la ruta de tu instalación si difiere de `/opt/devkitpro`. El resultado es `poket-music.3dsx` en la raíz del proyecto. `make clean` elimina los archivos de compilación.

## Probar en Nintendo 3DS

1. Copia `poket-music.3dsx` a `/3ds/poket-music/poket-music.3dsx` en la tarjeta SD.
2. Abre **Poket Music** desde Homebrew Launcher y verifica el nombre, el eslogan y la versión en la pantalla superior.
3. Pulsa **A** para abrir el menú de audio y vuelve a pulsar **A** para oír un tono de 440 Hz durante dos segundos.
4. Pulsa **START** desde cada menú y verifica que vuelves al Homebrew Launcher.

### Probar NDSP y los decodificadores

Si NDSP no inicia, comprueba que la SD contiene `/3ds/dspfirm.cdc`. El ejemplo oficial de devkitPro indica cómo extraerlo mediante el menú Rosalina de Luma3DS. [Requisitos de los ejemplos de audio](https://github.com/devkitPro/3ds-examples/tree/master/audio)

1. Copia un WAV de varios segundos a `/Music/test.wav` en la SD. Usa RIFF/WAVE con PCM entero de 8, 16, 24 o 32 bits, uno o dos canales y frecuencia de 8 a 48 kHz.
2. En el menú de audio pulsa **Y** para reproducirlo. Pulsa **X** para pausar y otra vez para reanudar.
3. Copia `/Music/test.mp3` y `/Music/test.ogg` a la SD. Pulsa **Arriba** para MP3 y **Abajo** para Ogg Vorbis. Usa audio mono o estéreo entre 8 y 48 kHz.
4. En una pista de más de 10 segundos, prueba **Izquierda** y **Derecha** para retroceder o avanzar cinco segundos. Hazlo también en pausa y comprueba que **X** reanuda desde el punto elegido.
5. Pulsa **L** para detener. Reinicia el archivo y deja que termine para comprobar que se oye el último bloque. Prueba **B** y **START** durante la reproducción.
6. Renombra temporalmente un archivo o coloca un archivo de formato incorrecto en su ruta de prueba. Comprueba que se muestra un error y que puedes volver a reproducir al restaurar el archivo.

## Decisiones técnicas

El Makefile utiliza las reglas `3ds_rules` de devkitARM y empaqueta los metadatos de Homebrew dentro del archivo 3DSX. Las consolas de texto de libctru permiten comprobar arranque, pantallas y botones antes de incorporar Citro2D. La lógica de navegación es independiente de libctru y se comprueba en compilación.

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

La siguiente fase incorpora Citro2D, la pantalla Now Playing, temas, navegación y controles táctiles. La investigación de gestión energética y reproducción con la tapa cerrada continúa después de disponer de un motor de audio y una cola funcionales.

[Closed-Lid Playback](docs/closed-lid-playback.md)
