# Poket Music

*Your music in your pocket.*

Versión 0.0.1 para Nintendo 3DS. El menú de pruebas reproduce un tono y un archivo WAV PCM desde la SD.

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

### Probar NDSP y WAV

Si NDSP no inicia, comprueba que la SD contiene `/3ds/dspfirm.cdc`. El ejemplo oficial de devkitPro indica cómo extraerlo mediante el menú Rosalina de Luma3DS. [Requisitos de los ejemplos de audio](https://github.com/devkitPro/3ds-examples/tree/master/audio)

1. Copia un WAV de varios segundos a `/Music/test.wav` en la SD. Usa RIFF/WAVE con PCM entero de 8, 16, 24 o 32 bits, uno o dos canales y frecuencia de 8 a 48 kHz.
2. En el menú de audio pulsa **Y** para reproducirlo. Pulsa **X** para pausar y otra vez para reanudar.
3. Pulsa **L** para detener. Reinicia el WAV y deja que termine para comprobar que la última parte se reproduce antes del mensaje de fin.
4. Durante la reproducción, prueba **B** y **START** para comprobar que se detiene el audio al salir. Vuelve a abrir el menú y repite el tono.
5. Cambia temporalmente el nombre del WAV y pulsa **Y** para comprobar el error. Restaura el nombre y verifica que la reproducción vuelve a funcionar.

## Decisiones técnicas

El Makefile utiliza las reglas `3ds_rules` de devkitARM y empaqueta los metadatos de Homebrew dentro del archivo 3DSX. Las consolas de texto de libctru permiten comprobar arranque, pantallas y botones antes de incorporar Citro2D. La lógica de navegación es independiente de libctru y se comprueba en compilación.

```sh
arm-none-eabi-g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude -fsyntax-only tests/navigation.cpp
```

[Plantilla oficial de devkitPro](https://github.com/devkitPro/3ds-examples/tree/master/templates/application)

El trabajador de audio realiza la lectura en SD y mantiene tres buffers PCM reutilizables en memoria lineal. Solo vuelve a llenar un buffer cuando NDSP deja de usarlo y sincroniza la caché antes de encolarlo. La sesión NDSP se cierra antes de liberar los buffers. El firmware y el comportamiento al suspender requieren validación en hardware. [Ejemplo oficial de streaming PCM](https://github.com/devkitPro/3ds-examples/tree/master/audio/streaming)

La prueba del lector WAV se ejecuta con un compilador C++17 de escritorio. Pasa una ruta libre para el archivo temporal de prueba.

```sh
mkdir -p build
c++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/wav.cpp source/wav.cpp -o build/test-wav
./build/test-wav build/wav-test-fixture.wav
```

## Roadmap

La siguiente fase incorpora la interfaz común de decodificación, MP3, OGG Vorbis y navegación temporal. La investigación de gestión energética y reproducción con la tapa cerrada continúa después de disponer de un motor de audio y una cola funcionales.

[Closed-Lid Playback](docs/closed-lid-playback.md)
