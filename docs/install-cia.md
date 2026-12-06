# Instalar Poket Music desde un QR

Necesitas una Nintendo 3DS o 2DS con Luma3DS y FBI instalado. Conecta la consola a Internet y abre el QR de la versión que quieras instalar. [Releases de Poket Music](https://github.com/andresdvx/poket-music/releases) · [FBI](https://github.com/Steveice10/FBI)

1. En FBI, selecciona **Remote Install → Scan QR Code** y escanea la imagen con la cámara.
2. Confirma la instalación y vuelve al menú HOME. Abre el icono de **Poket Music**.
3. Si la cámara no lee el código o la consola no puede descargar el CIA, copia `poket-music.cia` a la SD e instálalo desde **FBI → SD**.

Para probar audio, conserva `/3ds/dspfirm.cdc` en la SD. Conserva `/Music/` y los datos en `/3ds/poket-music/` al actualizar. El identificador del título es `000400000E7B5200`.

Para validar el cierre, inicia una canción del catálogo, pulsa HOME y comprueba que aparezca el aviso. Toca **Exit**, vuelve a abrir la app y pulsa **Resume** para verificar la posición. Repite el cierre durante un escaneo y tras cerrar y abrir la tapa con audio en reproducción. Anota el modelo de consola y en qué paso aparece cualquier bloqueo.

Desde v0.1.1, **Settings → Play with lid closed** controla la reproducción con la tapa cerrada y viene activada. Actualiza con el nuevo QR, abre Poket Music desde HOME, inicia una pista y cierra la tapa con la aplicación en primer plano. Comprueba que el audio siga, que avance a la siguiente pista y que las pantallas vuelvan al abrir. [Detalles y pruebas de energía](closed-lid-playback.md)

## Probar un CIA local

Antes de publicar una versión puedes instalarla desde tu red local. Conecta la consola y el PC a la misma red y usa la IPv4 privada del PC. El servidor comparte únicamente el CIA.

```powershell
python -m pip install qrcode==8.2
python scripts/serve_cia.py --ip 192.168.1.10
```

Sustituye la dirección de ejemplo por la del PC y escanea `build/release/poket-music-qr.png`. También puedes introducir la dirección que imprime el servidor en **Remote Install → Manually enter URLs**. Al terminar la instalación, puedes cerrar el servidor con **Ctrl+C**.

## Volver a generar el CIA

Compila primero con `make` en la terminal de devkitPro. Ejecuta el script con MakeROM y bannertool en PATH o indica sus rutas mediante `--makerom` y `--bannertool`. El script genera el icono y el banner locales y escribe el CIA y su SHA-256 en `build/release/`. [MakeROM y CTRTool](https://github.com/3DSGuy/Project_CTR/releases) · [Bannertool](https://github.com/Epicpkmn11/bannertool/releases)

```sh
python scripts/build_cia.py
ctrtool -i build/release/poket-music.cia
```
