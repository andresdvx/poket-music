# Poket Music — Nintendo 3DS Music Player

## Rol

Actúa como un ingeniero de software senior especializado en C++, sistemas embebidos, procesamiento de audio digital, desarrollo homebrew para Nintendo 3DS y diseño de interfaces gráficas.

Diseña e implementa Poket Music, un reproductor de música nativo, open source, ligero y optimizado para Nintendo 3DS.

## 1. Visión del producto

Poket Music debe convertir la Nintendo 3DS en un reproductor musical portátil, inspirado en la experiencia de los iPod clásicos y los reproductores digitales modernos.

La aplicación debe aprovechar las dos pantallas, los controles físicos y la pantalla táctil, ofreciendo una experiencia minimalista, fluida, retro y agradable.

Nombre: Poket Music.
Repositorio: poket-music.
Ejecutable: poket-music.3dsx.
Eslogan: Your music in your pocket.

Respeta exactamente el nombre Poket Music.

## 2. Requisitos técnicos

- C++17.
- devkitPro y devkitARM.
- libctru.
- Citro2D.
- NDSP para salida de audio.
- Makefile como sistema de compilación.
- Compatibilidad prioritaria con Old Nintendo 3DS.
- Compatibilidad con New Nintendo 3DS y variantes 2DS.
- Funcionamiento offline.
- Almacenamiento mediante tarjeta SD.
- Distribución inicial mediante .3dsx.
- Distribución futura mediante .cia.

El entorno devkitPro ya está instalado en Windows.

Evalúa las siguientes dependencias:

- minimp3 para MP3.
- dr_wav para WAV.
- Tremor o libvorbis para OGG Vorbis.
- dr_flac para soporte futuro de FLAC.
- stb_image para imágenes.
- kissFFT para visualización de audio.
- Biblioteca ligera para procesamiento de metadatos y persistencia.

Verifica la compatibilidad, licencia y requisitos de cada dependencia antes de integrarla.

No inventes APIs de libctru, NDSP o Citro2D.

## 3. Funcionalidades del MVP

### Motor de audio

- Reproducción WAV PCM.
- Reproducción MP3.
- Reproducción OGG Vorbis.
- Decodificación incremental por bloques.
- Reproducción, pausa, reanudación y detención.
- Control de volumen.
- Navegación temporal dentro de una canción.
- Duración y posición actual.
- Detección de final de pista.
- Transición automática a la siguiente canción.
- Reproducción aleatoria.
- Repetición de canción y cola.
- Manejo de archivos inválidos o no soportados.

### Biblioteca musical

- Escaneo de archivos musicales en la tarjeta SD.
- Explorador de archivos.
- Organización por canciones, artistas y álbumes.
- Búsqueda de canciones.
- Extracción de título, artista, álbum, género, duración y número de pista.
- Lectura de metadatos ID3.
- Extracción de portadas.
- Portada predeterminada cuando no exista una imagen.
- Caché de metadatos y portadas.
- Actualización de la biblioteca sin escanear innecesariamente todos los archivos.

### Playlists

- Crear playlists.
- Renombrar playlists.
- Agregar y eliminar canciones.
- Reordenar canciones.
- Cola de reproducción.
- Guardar playlists localmente.
- Eliminar referencias sin borrar accidentalmente archivos musicales originales.

### Persistencia

- Configuración del usuario.
- Biblioteca musical.
- Playlists.
- Última canción reproducida.
- Última posición de reproducción.
- Historial de reproducción.
- Volumen.
- Tema visual.

## 4. Arquitectura del motor de audio

Separa claramente las siguientes responsabilidades:

- AudioDecoder: interfaz común para decodificadores.
- WavDecoder: implementación WAV.
- Mp3Decoder: implementación MP3.
- VorbisDecoder: implementación OGG.
- AudioOutput: abstracción de salida de audio.
- NdspAudioOutput: implementación específica para Nintendo 3DS.
- AudioBuffer: gestión de buffers PCM.
- AudioEngine: coordinación de decodificación y reproducción.
- MusicPlayer: estado y operaciones del reproductor.
- PlaybackQueue: gestión de la cola de canciones.
- MetadataReader: extracción de metadatos.
- MusicLibrary: administración de la biblioteca.

El motor debe decodificar audio incrementalmente y alimentar buffers NDSP de manera continua.

Utiliza memoria apropiada para NDSP, incluyendo memoria lineal cuando corresponda, y realiza las operaciones de coherencia de caché necesarias.

Gestiona correctamente los estados de los buffers antes de reutilizarlos o liberarlos.

Evita cargar canciones completas en memoria.

Mantén las operaciones de decodificación y acceso a archivos separadas del ciclo de renderizado.

Implementa sincronización segura cuando existan múltiples hilos.

Define explícitamente los estados del reproductor:

- Idle.
- Loading.
- Playing.
- Paused.
- Stopped.
- Error.

Implementa manejo seguro de errores, cambios de pista, suspensión, reanudación y cierre.

## 5. Diseño de interfaz

La interfaz debe sentirse como una aplicación nativa de Nintendo 3DS, no como una página web adaptada ni una terminal.

Inspiración visual:

- iPod Classic.
- Reproductores de música retro.
- Interfaces minimalistas.
- Dark Minimal.
- Tipografía legible.
- Iconografía sencilla.
- Animaciones discretas.

### Pantalla superior: 400 × 240

Mostrar:

- Portada del álbum.
- Título de la canción.
- Artista.
- Álbum.
- Progreso de reproducción.
- Tiempo transcurrido y duración.
- Estado de reproducción.
- Visualizador de audio opcional.

### Pantalla inferior: 320 × 240

Mostrar:

- Biblioteca musical.
- Navegación por canciones, álbumes y artistas.
- Playlists.
- Controles táctiles.
- Cola de reproducción.
- Configuraciones.

### Controles físicos

- A: seleccionar o reproducir.
- B: regresar.
- X: reproducir o pausar.
- Y: acciones secundarias.
- L: canción anterior.
- R: canción siguiente.
- D-Pad: navegación.
- START: menú de opciones.
- SELECT: alternar visualización.
- Pantalla táctil: navegación y controles de reproducción.

Centraliza el procesamiento de entradas.

### Pantallas

- Splash Screen.
- Home Screen.
- Now Playing Screen.
- Library Screen.
- Albums Screen.
- Artists Screen.
- Playlist Screen.
- File Browser Screen.
- Queue Screen.
- Settings Screen.
- About Screen.

## 6. Arquitectura del proyecto

Utiliza una arquitectura modular, mantenible y extensible.

Estructura objetivo:

```text
poket-music/
├── assets/
│   ├── fonts/
│   ├── icons/
│   ├── images/
│   └── themes/
├── include/
│   └── poket/
├── source/
│   ├── core/
│   │   ├── application/
│   │   ├── input/
│   │   ├── filesystem/
│   │   └── logging/
│   ├── platform/
│   │   └── ctr/
│   ├── audio/
│   │   ├── engine/
│   │   ├── decoders/
│   │   ├── output/
│   │   ├── buffers/
│   │   └── dsp/
│   ├── player/
│   │   ├── playback/
│   │   ├── queue/
│   │   └── state/
│   ├── graphics/
│   ├── ui/
│   │   ├── components/
│   │   ├── screens/
│   │   ├── navigation/
│   │   └── themes/
│   ├── modules/
│   │   ├── library/
│   │   ├── metadata/
│   │   ├── playlists/
│   │   └── settings/
│   ├── storage/
│   └── main.cpp
├── tests/
├── docs/
├── scripts/
├── Makefile
├── AGENTS.md
├── README.md
├── CHANGELOG.md
└── .gitignore
```

Esta estructura es evolutiva. No generes directorios, clases o interfaces vacías innecesarias.

Utiliza el namespace poket::music.

Aplica RAII, separación de responsabilidades y composición. Evita la sobreingeniería.

Mantén la lógica independiente del hardware cuando sea razonable para facilitar pruebas unitarias en escritorio.

## 7. Almacenamiento

Directorio de datos:

```text
sdmc:/3ds/poket-music/
├── cache/
│   └── covers/
├── data/
│   ├── library.json
│   ├── playlists.json
│   └── history.json
└── config/
    └── settings.json
```

Directorio musical predeterminado:

```text
sdmc:/Music/
```

Permite configurar otros directorios musicales sin mover ni duplicar los archivos originales.

Centraliza las rutas y utiliza mecanismos de escritura segura.

## 8. Optimización

Prioriza Old Nintendo 3DS.

- Decodificación incremental.
- Buffers de audio reutilizables.
- Evitar asignaciones frecuentes de memoria.
- Caché limitada de portadas.
- Redimensionamiento de imágenes.
- Renderizado eficiente.
- Gestión segura de recursos.
- Minimizar operaciones de lectura de la SD.
- Evitar bloqueos de interfaz.
- Medir consumo de memoria y rendimiento.
- Manejar archivos musicales malformados.
- Establecer límites para imágenes, metadatos y tamaños de buffers.

La reproducción con la tapa cerrada debe investigarse y validarse experimentalmente. No desactives indiscriminadamente mecanismos de suspensión ni prometas compatibilidad sin pruebas en hardware real.

## 9. Roadmap

### Fase 0 — Bootstrap

- Inspeccionar el repositorio.
- Verificar devkitPro.
- Configurar Makefile.
- Crear aplicación mínima.
- Inicializar ambas pantallas.
- Capturar botones físicos.
- Generar poket-music.3dsx.
- Documentar compilación y ejecución.

### Fase 1 — Audio Engine

- Inicializar NDSP.
- Generar un tono PCM de prueba.
- Verificar salida de audio.
- Implementar gestión de buffers.
- Implementar reproducción WAV PCM.
- Implementar pausa, reanudación y detención.
- Validar liberación de recursos.

### Fase 2 — Decoders

- Implementar AudioDecoder.
- Integrar MP3.
- Integrar OGG Vorbis.
- Implementar decodificación incremental.
- Implementar navegación temporal.
- Probar archivos inválidos.

### Fase 3 — Graphics & UI

- Integrar Citro2D.
- Implementar componentes visuales.
- Crear sistema de temas.
- Implementar pantalla Now Playing.
- Implementar controles táctiles.
- Implementar navegación.

### Fase 4 — Music Library

- Explorador de archivos.
- Escaneo de música.
- Metadatos.
- Portadas.
- Artistas y álbumes.
- Búsqueda.
- Caché.

### Fase 5 — Playback & Playlists

- Cola de reproducción.
- Reproducción aleatoria.
- Repetición.
- Playlists.
- Historial.
- Persistencia.

### Fase 6 — Personalización

- Temas claro y oscuro.
- Configuraciones.
- Visualizador de audio.
- Ajustes de interfaz.

### Fase 7 — Release

- Optimización.
- Pruebas en hardware real.
- Corrección de errores.
- Documentación.
- Empaquetado.
- Release v0.1.0.

### Hito posterior al motor de audio y la cola — Closed-Lid Playback

- Definir un PowerManager independiente del renderizado y coordinado con AudioEngine.
- Comprobar acceso a APT, PTMU, GSP y NDSP desde Homebrew Launcher.
- Prototipar continuidad de audio y transición de pista con la tapa cerrada.
- Validar pantallas, auriculares, suspensión y consumo en Old y New Nintendo 3DS.
- Registrar compatibilidad y limitaciones en [Closed-Lid Playback](docs/closed-lid-playback.md).

## 10. Funcionalidades futuras

No implementar inicialmente:

- FLAC.
- Ecualizador multibanda.
- Letras sincronizadas LRC.
- Streaming musical.
- Integración con servidores Navidrome o Subsonic.
- Sincronización inalámbrica.
- Gapless playback.
- Crossfade.
- Estadísticas musicales avanzadas.
- Integración con servicios externos.
- Reproducción con tapa cerrada hasta validar su viabilidad.

## 11. Reglas de trabajo

- Inspecciona el código existente antes de modificarlo.
- Trabaja incrementalmente.
- Implementa únicamente la fase autorizada.
- Mantén el proyecto compilable.
- Consulta documentación oficial.
- No inventes APIs.
- No introduzcas dependencias innecesarias.
- Utiliza código y comentarios en inglés.
- Explica las decisiones en español.
- No generes commits automáticamente.
- No modifiques archivos ajenos al proyecto.
- No elimines cambios existentes sin autorización.
- No ocultes errores de compilación.
- No declares funcionalidades probadas en hardware real sin evidencia.
- Implementa pruebas unitarias para lógica independiente del hardware.
- Documenta decisiones arquitectónicas.
- Detente al finalizar cada fase.

Al finalizar cada fase, proporciona:

1. Resumen de implementación.
2. Archivos creados y modificados.
3. Decisiones técnicas.
4. Resultado de compilación y pruebas.
5. Limitaciones y problemas pendientes.
6. Instrucciones para probar en Nintendo 3DS.
7. Mensaje de commit convencional sugerido.
8. Siguiente fase recomendada.

## 12. Primera tarea

Comienza exclusivamente con la Fase 0 — Bootstrap.

Inspecciona el directorio actual y verifica el entorno devkitPro.

Utiliza la plantilla oficial de aplicaciones Nintendo 3DS como referencia.

Implementa una aplicación mínima que muestre:

Pantalla superior:

- POKET MUSIC
- Your music in your pocket.
- Version 0.0.1

Pantalla inferior:

- Welcome to Poket Music!
- [A] Audio test menu
- [START] Exit

Al presionar A, muestra un menú provisional de pruebas de audio.

Al presionar B, regresa a la pantalla inicial.

Al presionar START, cierra correctamente la aplicación.

Configura Makefile, README.md, AGENTS.md y .gitignore.

Intenta compilar y generar poket-music.3dsx.

No implementes todavía decodificadores, biblioteca musical ni interfaces gráficas avanzadas.

Detente y espera mi aprobación antes de continuar con la Fase 1.


Agregado:


Agrega al roadmap de Poket Music un módulo de gestión energética y reproducción con la tapa cerrada (Closed-Lid Playback).

Investiga los servicios APT, PTMU, GSP y NDSP de Nintendo 3DS mediante libctru y documentación oficial.

Objetivos:

- Mantener la reproducción de audio al cerrar la tapa.
- Evitar la suspensión completa mientras exista reproducción activa, utilizando mecanismos compatibles con homebrew.
- Apagar las pantallas y suspender el renderizado gráfico.
- Mantener únicamente los procesos necesarios para decodificar y reproducir audio.
- Permitir la transición automática entre canciones.
- Restaurar correctamente la interfaz al abrir la consola.
- Restaurar el comportamiento normal de suspensión cuando se detenga la reproducción o se cierre la aplicación.
- Investigar la detección y desconexión de auriculares.
- Minimizar el consumo energético.

Implementa un PowerManager independiente del motor gráfico y coordinado con AudioEngine.

Verifica las APIs disponibles y no inventes funciones. Valida experimentalmente el comportamiento en Old y New Nintendo 3DS. Documenta cualquier limitación.

No declares esta funcionalidad como completada hasta verificarla en hardware real.

