# Poket Music

<img src="assets/ui/home-icon.png" alt="Icono de Poket Music para Nintendo 3DS" width="48" height="48">

Your music in your pocket.

Poket Music es un reproductor de música sin conexión para Nintendo 3DS y 2DS. Reproduce WAV PCM, MP3 y Ogg Vorbis desde la tarjeta SD y guarda tu biblioteca, playlists, historial y punto de reanudación.

## Así se ve en Nintendo 3DS

Fotos de Poket Music 0.1.8 funcionando en una Nintendo 3DS.

| Menú HOME | Reproductor |
| :---: | :---: |
| [<img src="docs/images/poket-music-home.jpg" width="350" alt="Icono y banner de Poket Music en el menú HOME">](docs/images/poket-music-home.jpg) | [<img src="docs/images/poket-music-player.jpg" width="350" alt="Pista en pausa y rueda táctil de reproducción en la pantalla inferior">](docs/images/poket-music-player.jpg) |
| **Biblioteca** | **Ajustes** |
| [<img src="docs/images/poket-music-library.jpg" width="350" alt="Catálogo musical con pestañas, pistas y minirreproductor">](docs/images/poket-music-library.jpg) | [<img src="docs/images/poket-music-settings.jpg" width="350" alt="Ajustes de apariencia, carpeta de música y reproducción con la tapa cerrada">](docs/images/poket-music-settings.jpg) |

## Instalar con el QR de FBI

En una consola con **Luma3DS y FBI**, conéctate a Internet, abre **FBI → Remote Install → Scan QR Code**, escanea el código y confirma la instalación. Después abre **Poket Music** desde el menú HOME.

[![QR de instalación de la última versión de Poket Music para FBI](docs/images/fbi-qr-latest.png)](https://github.com/andresdvx/poket-music/releases/latest/download/poket-music.cia)

El QR del README descarga el CIA de la [última release](https://github.com/andresdvx/poket-music/releases/latest). Cada release incluye su propio QR con un enlace fijo al CIA de esa versión. En la [release v0.1.8](https://github.com/andresdvx/poket-music/releases/tag/v0.1.8) también encontrarás el ZIP para Homebrew Launcher y las sumas SHA-256.

Para instalar desde la tarjeta, copia `poket-music.cia` a la SD y selecciónalo en **FBI → SD**. Para usar Homebrew Launcher, extrae la carpeta `3ds` del ZIP de la release en la raíz de la SD. Conserva `/3ds/poket-music/` al actualizar para mantener tus datos.

## Copiar y reproducir música

1. Conecta la tarjeta SD al ordenador y crea la carpeta `Music` en la raíz.
2. Copia tus archivos WAV PCM, MP3 u Ogg Vorbis a `/Music/`. Puedes organizarlos en subcarpetas.
3. Inserta la SD en la consola, abre **Poket Music → Library** y selecciona una canción. Usa **Resume** para retomar tu última pista.
4. Toca **Exit** arriba a la derecha para guardar el punto de reproducción y cerrar la app.

Usa **Settings → Music folder** para elegir otra carpeta o **Refresh library** para reescanear después de copiar archivos. Si falla el inicio de audio, comprueba `/3ds/dspfirm.cdc` en la SD. [Guía de instalación](docs/install-cia.md)

## Controles

| Botón | Acción |
| --- | --- |
| **A** | Activa el elemento enfocado |
| **↑ / ↓** | Cambia el foco |
| **X** | Reproduce, pausa o reanuda |
| **← / →** | Salta cinco segundos en Player, cambia de pestaña en Library y mueve la pista seleccionada en Queue |
| **L / R** | Cambia de pista en Player y de página en Library, Queue y Lists |
| **Y** | Abre Library desde Player, muestra las opciones de la pista en Library y alterna el modo aleatorio en Queue |
| **SELECT** | Cambia la vista en Player. Desde las demás pantallas vuelve a Player |
| **START** | Abre o cierra Settings |
| **B** | Sube un nivel en carpetas o grupos y vuelve a Player desde Library |

En la rueda táctil, toca arriba o abajo para ajustar el volumen, los lados para cambiar de canción y el centro para pausar o reanudar. El botón físico HOME muestra un aviso que indica cómo salir.

## Compilar en Windows

Instala el grupo `3ds-dev` de devkitPro, que aporta devkitARM, libctru, Citro2D, Citro3D y las herramientas de compilación. Abre su terminal MSYS2, entra a la raíz de tu copia del proyecto y ejecuta:

```sh
make
```

`make` genera `poket-music.3dsx` en la raíz. `make clean` elimina los archivos de compilación. Para empaquetar el CIA también se necesitan MakeROM y bannertool. Consulta la [guía de compilación e instalación del CIA](docs/install-cia.md).

## Probar en Nintendo 3DS

1. Copia `poket-music.3dsx` a `/3ds/poket-music/poket-music.3dsx` en la tarjeta SD.
2. Abre **Poket Music** desde Homebrew Launcher. Arriba aparece **Now Playing** y abajo puedes alternar entre **Player**, **Library**, **Queue**, **Lists** y **Settings**.
3. Para reproducir el tono de 440 Hz, abre **Settings → Test sources** y selecciona **Test tone**.
4. En **Settings → Appearance**, cambia el tema, el color de acento y la vista de reproducción. Comprueba que los cambios se conservan al reiniciar. Toca **Exit** arriba a la derecha para cerrar Poket Music. Mientras la app está abierta, el botón físico HOME muestra un aviso que indica dónde salir.

### Probar NDSP y los decodificadores

Si NDSP no inicia, comprueba que la SD contiene `/3ds/dspfirm.cdc`. El ejemplo oficial de devkitPro indica cómo extraerlo mediante el menú Rosalina de Luma3DS. [Requisitos de los ejemplos de audio](https://github.com/devkitPro/3ds-examples/tree/master/audio)

1. Copia `test.wav`, `test.mp3` y `test.ogg` a `/Music/` en la SD. Usa audio mono o estéreo entre 8 y 48 kHz. Para WAV, usa RIFF/WAVE con PCM entero de 8, 16, 24 o 32 bits.
2. Toca **Library** o pulsa **Y**, elige el archivo y comprueba que regresas a **Player** mientras empieza la reproducción. Pulsa **X** para pausar y otra vez para reanudar. **Settings → Test sources** conserva los accesos directos a los tres archivos y al tono.
3. En una pista de más de 10 segundos, prueba **−5 sec** y **+5 sec** durante la reproducción y en pausa. Comprueba que el contador cambia y que **X** reanuda desde el punto elegido.
4. Toca **Stop**. Reinicia el archivo y deja que termine. Comprueba que se oye el último bloque y que el estado cambia al terminar. Sal de la aplicación durante una pista para comprobar que se detiene el audio.
5. Renombra temporalmente un archivo o coloca un archivo de formato incorrecto en una ruta de prueba. Usa **Settings → Refresh library** para reflejar los cambios en la biblioteca.

### Biblioteca y portadas

El escaneo inicial recorre `sdmc:/Music` y sus subcarpetas. Usa **Settings → Music folder** para guardar otra ruta de la SD, como `sdmc:/Audio`. En **Library** puedes navegar por **Songs**, **Artists**, **Albums** o **Folders**. **Search** busca en título, artista, álbum y nombre de archivo. Los álbumes agrupados ordenan sus canciones por número de pista cuando está disponible.

Durante el escaneo, **Library** muestra cuántas canciones y carpetas ha encontrado. Enfoca una canción larga con la cruceta para que se desplace el título. En **Queue** también puedes enfocar una pista tocando su fila.

La biblioteca lee ID3v2.2–2.4 e ID3v1 para MP3, comentarios Vorbis y RIFF INFO de WAV. El título usa el nombre del archivo cuando falta la etiqueta. La búsqueda distingue los acentos y omite diferencias de mayúsculas en ASCII y Latin-1.

Para probar las portadas, usa una pista con una imagen JPEG o PNG incrustada, un archivo con el mismo nombre base que la pista o un `cover.jpg` o `cover.png` dentro de su carpeta. Las imágenes de hasta 2 MiB y 1024 × 1024 se recortan al centro y se reducen a 128 × 128. La portada de disco aparece cuando falta la imagen o falla la decodificación. [Especificación ID3v2.4](https://github.com/id3/ID3v2.4/blob/master/id3v2.40-frames.txt), [Portadas Vorbis](https://wiki.xiph.org/VorbisComment)

### Cola, playlists e historial

1. Selecciona una canción en **Library**. La vista actual se convierte en la cola y empieza en la canción seleccionada. Usa **Queue** para elegir otra posición, activar **Shuffle** o alternar **Repeat** entre apagado, canción y cola. Al terminar una pista, la aplicación avanza automáticamente.
2. Usa **…** junto a una canción o **Y** con la canción enfocada para abrir sus opciones. **Play next** la pone justo después de la actual. Si ya figura más adelante, la mueve a esa posición. **Add to end of queue** la añade al final.
3. En **Queue**, toca una fila para seleccionarla y usa **Move up** o **Move down** para reordenar las pistas pendientes. Usa **Play selected** o **A** para iniciar la pista seleccionada. El orden de reproducción aleatoria se reconstruye al cambiar el modo **Shuffle**.
4. En **Lists**, toca **New** para crear una playlist. Enfoca una lista con la cruceta y toca **Rename** para cambiar su nombre. Abre la lista y enfoca una pista antes de usar **Play**, **Remove**, **Move up** o **Move down**. **Remove** elimina la referencia de la playlist y conserva el archivo en la SD.
5. En **Lists → History**, elige una pista reproducida recientemente para volver a abrirla. Los accesos de **Test sources** quedan fuera del historial.
6. Ajusta el volumen en **Player**, reproduce una pista y toca **Exit**. Abre de nuevo Poket Music y pulsa **Resume** para continuar desde la última posición guardada. La aplicación guarda la posición en segundos y actualiza el punto de reanudación durante la reproducción, al pausar y al salir. La cola de la sesión se reconstruye al elegir una vista o playlist.

### Apariencia y visualizador

**Appearance** ofrece el tema oscuro **Graphite**, el claro **Daylight** y los acentos **Peach**, **Mint**, **Amber** e **Ice**. **Display** alterna entre **Cover**, **Spectrum** y **Compact**. La vista compacta dedica la tarjeta a los metadatos. También puedes alternar la vista con **SELECT** desde **Player**.

El minirreproductor de **Library**, **Queue** y **Lists** permite cambiar de pista y pausar o reanudar sin salir de la vista. Toca el nombre de la pista para abrir **Player**. El CIA incluye el icono y el banner ilustrados que aparecen en HOME. Consulta [instalación mediante FBI](docs/install-cia.md).

En **Spectrum**, reproduce una canción o el tono de prueba. Las 12 bandas se calculan mediante una FFT de 512 muestras PCM en el trabajador de audio, hasta aproximadamente 22 veces por segundo. Comprueba que las barras responden al audio, se vacían al pausar o detener y vuelven al reanudar. En **Cover** y **Compact** el análisis permanece desactivado. El coste en Old Nintendo 3DS queda pendiente de medición.

## Estructura de source

| Ruta | Responsabilidad |
| --- | --- |
| `source/main.cpp` y `source/core/` | Punto de entrada, ciclo de la aplicación, entrada y utilidades de archivos |
| `source/platform/ctr/` | Inicialización de la plataforma y teclado de Nintendo 3DS |
| `source/audio/` | Motor, decodificadores, buffers PCM, salida NDSP y análisis espectral |
| `source/player/` | Control de reproducción, cola e historial |
| `source/graphics/` y `source/ui/` | Texturas, componentes, pantallas, navegación y temas |
| `source/modules/` | Biblioteca, metadatos, playlists y opciones de apariencia |
| `source/storage/` | Caché y persistencia en SD |

Make descubre los archivos C++ dentro de `source/` y conserva su jerarquía en `build/`. La disposición sigue el [plan del proyecto](plan.md). Los directorios del plan se incorporan conforme se implementan sus responsabilidades.

## Decisiones técnicas

El Makefile usa `3ds_rules` de devkitARM. Citro2D dibuja las dos pantallas con la fuente del sistema. El escaneo y la decodificación de portadas se ejecutan en un trabajador de biblioteca, y Citro2D sube solo la portada de la pista activa a la GPU. [Ejemplo oficial de primitivas 2D](https://github.com/devkitPro/3ds-examples/tree/master/graphics/gpu/2d_shapes)

La caché de metadatos se guarda en `/3ds/poket-music/cache/library-v1.bin` y la de portadas en `cache/covers/`, con 64 posiciones reutilizables. El escaneo reutiliza los metadatos si coinciden la ruta, el tamaño y la fecha de modificación o, en la SD de la 3DS, una huella de hasta tres fragmentos de 4 KiB. Una edición del mismo tamaño fuera de esos fragmentos puede requerir retirar la caché de metadatos para reconstruirla. El escaneo admite hasta 5000 pistas, 2000 carpetas y una profundidad de 24 niveles respecto a la raíz configurada. [Implementación de archivos de libctru](https://github.com/devkitPro/libctru/blob/master/libctru/source/archive_dev.c)

Los archivos de datos se guardan en `/3ds/poket-music/`. `data/library.json` contiene el catálogo; `data/playlists.json` conserva listas y rutas; `data/history.json` conserva las últimas 100 reproducciones; `config/settings.json` guarda el volumen, el tema, las preferencias de reproducción y el punto de reanudación. La raíz musical sigue en el archivo de configuración creado en la fase anterior. La escritura usa un archivo temporal y conserva el anterior como respaldo durante el reemplazo. Se admiten hasta 64 playlists, 500 canciones por lista y 5000 referencias en total.

```sh
arm-none-eabi-g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude -fsyntax-only tests/navigation.cpp
```

[Plantilla oficial de devkitPro](https://github.com/devkitPro/3ds-examples/tree/master/templates/application)

El trabajador de audio realiza la lectura en SD y mantiene tres buffers PCM reutilizables en memoria lineal. Solo vuelve a llenar un buffer cuando NDSP deja de usarlo y sincroniza la caché antes de encolarlo. La sesión NDSP se cierra antes de liberar los buffers. El firmware y el comportamiento al suspender requieren validación en hardware. [Ejemplo oficial de streaming PCM](https://github.com/devkitPro/3ds-examples/tree/master/audio/streaming)

Los tres formatos devuelven PCM16 a través de `AudioDecoder`. El salto temporal vacía la salida y reinicia NDSP desde la posición seleccionada; el contador se estima a partir del buffer y la posición que reporta NDSP. La creación del índice MP3 puede recorrer el archivo en el trabajador de audio. Se admite una pista Vorbis por archivo. Las revisiones, licencias y límites de memoria están en [third_party/README.md](third_party/README.md).

La prueba del lector WAV se ejecuta con un compilador C++17 de escritorio. Pasa una ruta libre para el archivo temporal de prueba.

```sh
mkdir -p build
c++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/wav.cpp source/audio/decoders/wav.cpp -o build/test-wav
./build/test-wav build/wav-test-fixture.wav
```

Para comprobar los formatos comprimidos en escritorio, usa un MP3 y un Ogg Vorbis válidos dentro de los límites indicados, cada uno con más de 1024 muestras por canal.

```sh
cc -std=c99 -O2 -DSTB_VORBIS_NO_PUSHDATA_API -c third_party/stb/stb_vorbis.c -o build/stb_vorbis-host.o
c++ -std=c++17 -Iinclude -isystem third_party/minimp3 -isystem third_party/stb \
    tests/compressed_audio.cpp source/audio/decoders/mp3.cpp source/audio/decoders/vorbis.cpp \
    build/stb_vorbis-host.o -o build/test-compressed
./build/test-compressed build/test.mp3 build/test.ogg
```

Para comprobar la biblioteca con los mismos archivos de prueba:

```sh
c++ -std=c++17 -Iinclude -Isource -isystem third_party/minimp3 -isystem third_party/stb -isystem third_party/picojson \
    tests/library.cpp source/modules/library/library.cpp source/ui/navigation/library_view.cpp \
    source/modules/metadata/metadata.cpp source/modules/metadata/cover.cpp \
    source/audio/decoders/*.cpp source/player/queue/playback_queue.cpp source/player/state/history.cpp \
    source/modules/playlists/playlists.cpp source/storage/player_storage.cpp \
    build/stb_vorbis-host.o -o build/test-library
./build/test-library "$(mktemp -d build/library-test.XXXXXX)" build/test.mp3 build/test.ogg
```

Las pruebas de cola y almacenamiento se compilan con los mismos archivos, sustituyendo `tests/library.cpp` por `tests/playback.cpp`. Pasa un directorio temporal vacío como único argumento.

El visualizador se puede verificar con señales sintéticas sin NDSP.

```sh
c++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/spectrum.cpp source/audio/dsp/spectrum.cpp -o build/test-spectrum
./build/test-spectrum
```

## Empaquetar una versión

Después de compilar, ejecuta `python scripts/build_cia.py` y `python scripts/package_release.py` desde la raíz del proyecto. Ambos escriben en `build/release/`. Publica el CIA con el nombre `poket-music.cia` para que funcione el QR.

Para generar el QR fijo de v0.1.8, instala `qrcode==8.2` en Python y ejecuta:

```sh
python scripts/make_fbi_qr.py https://github.com/andresdvx/poket-music/releases/download/v0.1.8/poket-music.cia build/release/fbi-qr-v0.1.8.png
```

El ZIP de Homebrew Launcher incluye el binario, los avisos de las dependencias y las pruebas de consola. La guía también describe cómo probar un CIA en la red local antes de publicarlo. [Cambios](CHANGELOG.md) · [Validación en consola](docs/release-validation.md) · [Instalación y compilación del CIA](docs/install-cia.md)
