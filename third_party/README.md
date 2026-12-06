# Decodificadores incluidos

Los avisos del SDK enlazado se incluyen en el paquete local. [libctru](https://github.com/devkitPro/libctru#license), [Citro2D](https://github.com/devkitPro/citro2d/blob/master/LICENSE), [Citro3D](https://github.com/devkitPro/citro3d/blob/master/LICENSE).

| Componente | Revisión | Licencia | Uso |
| --- | --- | --- | --- |
| [minimp3](https://github.com/lieff/minimp3/tree/48e3a085f0e1a99446b34614e1e7f17f09dc2e82) | `48e3a085f0e1a99446b34614e1e7f17f09dc2e82` | [CC0-1.0](minimp3/LICENSE) | MP3 con entrada mediante callbacks de archivo y búsqueda por muestra. Se compila sin SIMD para ARMv6K y se limita la asignación de su índice a 4 MiB. |
| [stb_vorbis](https://github.com/nothings/stb/tree/6b5799bae8a1fe3792691ef4b72ae26434c3e799) | `6b5799bae8a1fe3792691ef4b72ae26434c3e799` | MIT según el aviso incluido al final de [stb_vorbis.c](stb/stb_vorbis.c) | Ogg Vorbis con entrada mediante archivo y búsqueda por muestra. Usa un bloque de trabajo de 2 MiB y se compila como C99. |
| [stb_image](https://github.com/nothings/stb/blob/6b5799bae8a1fe3792691ef4b72ae26434c3e799/stb_image.h) | `6b5799bae8a1fe3792691ef4b72ae26434c3e799` | [MIT](stb/LICENSE) | Portadas JPEG y PNG. Compilado sin SIMD, con un límite de 1024 píxeles por lado y entrada desde memoria. |
| [PicoJSON](https://github.com/kazuho/picojson/tree/111c9be5188f7350c2eac9ddaedd8cca3d7bf394) | `111c9be5188f7350c2eac9ddaedd8cca3d7bf394` | [BSD-2-Clause](picojson/LICENSE) | Lectura y escritura de catálogo, listas, historial y ajustes. Solo el módulo de almacenamiento se compila con excepciones para capturar errores de la biblioteca. |

El puerto oficial de Tremor para Nintendo 3DS usa punto fijo y depende de libogg. Los paquetes no estaban instalados localmente y el servidor de descargas devolvió un bloqueo durante esta fase. Se integró stb_vorbis porque su código fuente se pudo verificar, compilar y enlazar con el SDK presente. Su rendimiento en Old Nintendo 3DS queda pendiente de medición. [Paquete de Tremor de devkitPro](https://github.com/devkitPro/pacman-packages/tree/master/3ds/libvorbisidec)
