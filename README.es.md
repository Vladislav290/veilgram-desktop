<p align="center"><img src="docs/images/banner.svg" alt="Veilgram" width="100%"></p>

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [Беларуская](README.be.md) · [Deutsch](README.de.md) · **Español** · [Français](README.fr.md)

Veilgram es un cliente no oficial de Telegram para Windows: privado, rápido y de código abierto. También hay una [versión para Android](https://github.com/Vladislav290/veilgram-android).

| Estilo Windows 11 | Estilo macOS, oscuro |
| --- | --- |
| ![Estilo Windows 11](docs/images/screen-windows.png) | ![Estilo macOS, oscuro](docs/images/screen-mac-dark.png) |
| **Estilo y tema** | **Estilo macOS, ajustes** |
| ![Estilo y tema](docs/images/screen-material-settings.png) | ![Estilo macOS, ajustes](docs/images/screen-mac-settings-dark.png) |

## Qué hace

**Privacidad**
- Modo fantasma: sin confirmaciones de lectura, sin «en línea», sin «escribiendo» y sin vistas de historias. Cada cosa por separado
- Texto cifrado en chats normales: acordáis una frase y nadie más puede leerlo, [cómo funciona](docs/ENCRYPTION.md) (en inglés)
- Tor integrado, con obfs4, Snowflake y puentes propios. Mientras está activado, la aplicación no tiene otra salida
- Un dispositivo inventado en la lista de sesiones: nombre, sistema, idioma, zona horaria
- Protección contra bots de búsqueda: muestra lo que ven los desconocidos y lo cierra con un clic
- Los datos Exif y las coordenadas se quitan de las imágenes antes de enviarlas
- Los servidores de terceros (reproductores, mapas, miniaplicaciones, traductores) se desactivan uno a uno, con una lista de sitios permitidos
- Las ventanas se pueden ocultar de capturas, grabaciones y pantalla compartida
- Sin telemetría

**Chats**
- Los mensajes que otros eliminan se quedan hasta que cierras la aplicación
- Palabras silenciadas: los mensajes que las contienen se tapan, también con expresiones regulares
- Se pueden seleccionar, reenviar y eliminar hasta 10000 mensajes a la vez
- Se oculta lo que sobra: regalos, insignias Premium, historias, elementos del menú

**Asistente**
- Conecta Gemini, OpenAI, Claude, OpenRouter, un Ollama local o cualquier servidor con la misma API
- Busca, lee, escribe, edita y elimina mensajes cuando se lo pides, y pregunta antes de cada cambio

**Complementos**
- Ejecuta archivos `.plugin` de exteraGram, salvo los que cambian pantallas de Android
- Incluidos: respuesta automática, tipografía, plantillas, recordatorios, enlaces limpios

**Aspecto**
- Tres estilos: Windows 11, macOS y Material 3, cada uno con su fuente, esquinas, interruptores y barra de título
- Temas Lavanda, Violeta, AMOLED, Medianoche y Atardecer para cualquier estilo
- Tamaño del texto, de las esquinas de los mensajes y de la lista de chats

**Velocidad y batería**
- Los archivos empiezan con una, cuatro u ocho conexiones, los mensajes no esperan a las animaciones
- Ahorro de energía parcial y completo, en segundo plano la aplicación cede el procesador

Todo está arriba en los Ajustes, en siete idiomas, según el idioma de Telegram.

## Instalación

Descarga el zip de [Releases](https://github.com/Vladislav290/veilgram-desktop/releases), descomprímelo donde quieras y abre `Veilgram.exe`. Los datos se guardan junto al programa y Telegram Desktop no se toca. Windows 10 u 11, x64. Las compilaciones no están firmadas, por eso SmartScreen preguntará la primera vez.

La compilación y la estructura se explican en la [versión en inglés](README.md#build).
