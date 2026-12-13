# Astral Audio - 6 plugins VST3 + instalador (Windows)

| Plugin | Qué es | Color |
|---|---|---|
| **BACKVERB** | Reverb invertida | Azul |
| **STUTTERVOX** | Tartamudeo para voces (sincronizado al tempo) | Morado |
| **CHOIRDROP** | Convierte una voz en coro/estadio. Arrastra un audio, grábalo con REC o úsalo en vivo | Verde |
| **VO-MIX** | Asistente de cadena vocal: escribe "hazme sonar como..." y arma EQ, compresor, de-esser, autotune, doble, delay y reverb | Rosa |
| **TOLO** | Instrumento: tololoche (contrabajo) por modelado físico, 14 perillas | Ámbar |
| **ECLIPSE** | Cinta / casete / vinilo lo-fi con 10 presets | Naranja |

## Cómo obtener el instalador (sin instalar nada en tu PC)

1. Entra a tu repositorio de GitHub (el mismo de antes o uno nuevo).
2. Borra el contenido viejo y sube TODO el contenido de esta carpeta (incluida la carpeta oculta `.github`).
   - Si `.github` no se sube: Add file > Create new file, nombre `.github/workflows/build.yml`, y pega el contenido de ese archivo.
3. Pestaña **Actions**: la compilación tarda ~15-25 min la primera vez.
4. Al terminar con check verde, abre la tarea y baja a **Artifacts**:
   - **Instalador-Astral-Plugins** -> contiene `Instalador_Astral_Audio.exe`
   - **Validacion-plugins** -> reportes de pluginval (prueba automática de que cada plugin carga y funciona)
5. Ejecuta el instalador: pantalla de bienvenida, selección de plugins con la imagen de cada interfaz al lado, e instalar.
6. Abre tu DAW y re-escanea plugins VST3.

Si Windows muestra SmartScreen: "Más información" > "Ejecutar de todas formas" (el instalador no está firmado).
Si la tarea sale con una X roja, copia el error de la pestaña Actions y mándaselo a Claude.

## Notas
- VO-MIX entiende órdenes por palabras clave (español/inglés), sin internet y gratis. Los estilos por artista son aproximaciones de procesamiento, no copias de cadenas reales ni clonación de voz.
- JUCE es gratuito para uso personal; si vendes los plugins revisa su licencia en juce.com/legal.
