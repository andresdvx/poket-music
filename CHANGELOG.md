# Cambios

## v0.1.8

- Redibuja la rueda con cuatro sectores delineados, un borde irregular y símbolos de pincel.
- Aplica los mismos contornos y sombras a pestañas, filas, tarjetas, botones y medidores de ambas pantallas.

## v0.1.7

- Muestra el recuento de canciones y carpetas durante el escaneo y desplaza el título largo de la pista enfocada en Library y Queue.
- Añade **Play next**, selección de pista y reordenamiento de las canciones pendientes desde Queue.

## v0.1.6

- Añade **Exit** en la barra de todas las pantallas y bloquea la transición por el botón físico HOME mientras Poket Music está abierto. Al pulsar HOME, la pantalla superior indica cómo salir.
- Completa el guardado y el cierre de los servicios antes de restablecer la política del botón HOME.

## v0.1.5

- Amplía el espacio de renderizado y da a las filas de Library un fondo propio para mejorar su legibilidad.
- Incorpora una rueda táctil para volumen, cambio de pista y reproducción.

## v0.1.4

- Añade una escena nocturna con estrellas animadas y nuevos icono y banner para HOME.
- Presenta los controles de reproducción con iconos, estados y un minirreproductor en Library, Queue y Lists.
- Abre la biblioteca al pulsar el control principal sin una pista disponible para reanudar.

## v0.1.3

- Aplica la política de APT al arrancar, antes de inicializar los gráficos, con el modo de tapa cerrada activado.
- Usa los comandos de retroiluminación con una máscara para ambas pantallas. Settings muestra el estado de APT, el cierre detectado y los eventos de suspensión.

## v0.1.2

- Mantiene activa la solicitud de APT aunque falle la lectura de la tapa o el control de la retroiluminación.
- Settings indica si PTMU detectó el cierre y cuántos eventos de suspensión recibió la aplicación durante la sesión.

## v0.1.1

- Añade **Play with lid closed** en Settings. Durante la reproducción en primer plano, Poket Music solicita mantener el audio y la cola activos al cerrar la tapa, apaga la retroiluminación y detiene el renderizado y el espectro. El comportamiento requiere verificación en la consola.
- Conserva el Title ID del CIA para actualizar la instalación de v0.1.0.

## v0.1.0

- Reproducción offline de WAV PCM, MP3 y Ogg Vorbis mediante NDSP, con pausa y búsqueda temporal.
- Interfaz de dos pantallas con controles físicos y táctiles, vista de reproducción, espectro de 12 bandas y temas claro y oscuro.
- Biblioteca en SD con búsqueda, exploración por carpetas, metadatos y portadas.
- Cola con avance automático, modo aleatorio y repetición. Playlists, historial y reanudación guardados localmente.
- El ordenamiento del catálogo compara títulos sin crear copias temporales. Los saltos al final de una pista pausada conservan la pausa.
- Paquete instalable desde Homebrew Launcher y lista de validación para Old y New Nintendo 3DS.
