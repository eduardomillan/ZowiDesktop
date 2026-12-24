# Zowi Desktop

[English](README.md) · **Español** · [Valencià](README.va.md)

**Zowi Desktop** te permite jugar, controlar y programar tu robot **Zowi** desde el ordenador, en Linux o
Windows, sin móvil ni tableta.

Zowi es un pequeño robot de código abierto pensado para la educación. Camina, baila, pone caras con su boca de
luces y reacciona a lo que pasa a su alrededor. Con Zowi Desktop, niños y niñas (y mayores con curiosidad)
aprenden lo básico de la robótica y la programación jugando.

<p align="center">
  <img src="docs/images/screenshots/splash.png" alt="Pantalla de inicio con las banderas de idioma" width="45%">
  <img src="docs/images/screenshots/welcome.png" alt="Pantalla de bienvenida" width="45%">
</p>

---

## Cómo funciona

1. **Instala la app** en tu ordenador (mira [Instalación](#instalación)).
2. **Enciende Zowi y conéctalo**, por Bluetooth o con un cable USB. La primera vez, un asistente corto encuentra
   tu robot y te deja ponerle nombre. Después, la app lo encuentra sola.
3. **Juega y aprende.** Mueve a Zowi, crea coreografías, juega y descubre proyectos que enseñan cómo funciona el
   robot.
4. **Consigue logros y puntos.** Cada partida suma a tu puntuación en el ranking, y probar cosas nuevas
   desbloquea logros, movimientos nuevos y herramientas nuevas.

<p align="center">
  <img src="docs/images/screenshots/wizard.png" alt="Asistente: enciende Zowi" width="32%">
  <img src="docs/images/screenshots/scan.png" alt="Asistente: elige tu Zowi" width="32%">
  <img src="docs/images/screenshots/wizard_name.png" alt="Asistente: ponle nombre a tu Zowi" width="32%">
</p>

La barra de arriba siempre muestra cómo está Zowi: si está conectado, su batería, si va por Bluetooth o USB, su
programa y el jugador que está sumando puntos.

📖 La **[guía de usuario](https://eduardomillan.github.io/ZowiDesktop/es/)** completa explica cada pantalla, en
los diez idiomas de la app.

<p align="center">
  <img src="docs/images/screenshots/home_games.png" alt="Pantalla de inicio con los juegos" width="720">
</p>

> Las capturas muestran la app en inglés.

---

## Qué puedes hacer

### Mover a Zowi

El **Gamepad** camina, gira, salta y baila, y muestra gestos, bocas y sonidos. Puedes usar el ratón, el
**teclado** (flechas o `W A S D`) o un **mando de videojuegos** de verdad (USB o Bluetooth).

<p align="center">
  <img src="docs/images/screenshots/gamepad.png" alt="Pantalla del Gamepad" width="720">
</p>

### Crear coreografías

La **Línea de tiempo** encadena movimientos, gestos y bocas en una secuencia. Elige cuántas veces se repite cada paso,
pulsa Play y mira cómo Zowi cobra vida.

<p align="center">
  <img src="docs/images/screenshots/timeline.png" alt="Línea de tiempo con cinco pasos" width="720">
</p>

### Jugar

**Memoria** (repite los movimientos que hace Zowi) y **Pintabocas** (copia la boca que enseña Zowi antes de
que se acabe el tiempo). Tus mejores puntuaciones van a un ranking local, con un ranking mundial opcional.

<p align="center">
  <img src="docs/images/screenshots/memory.png" alt="Juego Memoria" width="45%">
  <img src="docs/images/screenshots/ranking.png" alt="Ventana del ranking" width="45%">
</p>

### Descubrir proyectos

Lecciones guiadas sobre Zowi (sus pies, sus ojos, su boca, su forma, la gravedad, las coreografías…), cada una
con un pequeño cuestionario, y proyectos que instalan un programa nuevo en el robot, como una alarma o un juego
de adivinar.

<p align="center">
  <img src="docs/images/screenshots/home_projects.png" alt="Pestaña de proyectos" width="720">
</p>

### Conseguir logros

28 logros que se ganan jugando, aprobando cuestionarios y cuidando de tu robot. Algunos desbloquean movimientos
y gestos nuevos del Gamepad, y el Editor de Bocas. Un profesor puede desactivarlos, o mantenerlos sin que
bloqueen nada.

<p align="center">
  <img src="docs/images/screenshots/achievements.png" alt="Pantalla de logros" width="720">
</p>

### Cuidar de tu robot

Desde **Ajustes** puedes cambiar el nombre de Zowi, calibrar sus piernas, devolverle su programa original,
cambiar el idioma y buscar actualizaciones de la app.

<p align="center">
  <img src="docs/images/screenshots/settings.png" alt="Pantalla de ajustes" width="720">
</p>

### Y además

- **10 idiomas:** español, catalán, valenciano, inglés, francés, búlgaro, alemán, italiano, portugués y ruso.
- **Avisos de batería baja:** la barra de arriba avisa cuando queda poca batería, y la app pregunta antes de
  instalar un programa con poca carga.
- **Para centros educativos:** un administrador puede configurar cada instalación (ranking, logros, acceso a
  Internet…) sin tocar la app. Mira [CONFIG_HOWTO.md](docs/project/CONFIG_HOWTO.md) (en inglés).
- **Línea de órdenes:** `zowi_cli` hace lo mismo desde un terminal, para scripts y para resolver problemas.

---

## Instalación

Mira [INSTALL.md](INSTALL.md) (en inglés) para todas las opciones: AppImage, paquetes Debian, el repositorio
apt, y el instalador o el zip portable de Windows.

## Compilar desde el código fuente

Compilación multiplataforma con Qt (núcleo en C++ + interfaz en QML):

- **Linux**: `./build.sh` (interfaz + CLI), o `./build.sh --cli` solo para la CLI.
- **Windows**: abre un **x64 Native Tools Command Prompt for VS 2022** y ejecuta `build.bat`.

Todos los detalles, incluida la librería opcional para los mandos de videojuegos, están en
[docs/project/BUILD.md](docs/project/BUILD.md).

## Versiones

Las versiones se publican a mano. Mira [docs/project/RELEASE.md](docs/project/RELEASE.md) para la guía completa:
cómo generar los paquetes de Linux (AppImage + Debian) y de Windows (portable + instalador) y publicar la versión
en GitHub.

## Pruebas

```bash
./run-tests.sh            # compila y pasa las pruebas de caja blanca y de caja negra
./run-tests.sh --verbose  # además muestra el detalle de las pruebas de la CLI
```

Las pruebas que necesitan un robot de verdad (por Bluetooth o USB) son opcionales; mira
[src/cli/tests/README.md](src/cli/tests/README.md).

## Herramienta de línea de órdenes

`zowi_cli` ofrece el mismo núcleo que la interfaz, desde el terminal:

```bash
zowi_cli scan                 # busca Zowis cercanos
zowi_cli connect B4:9D:0B:32:41:0E   # se conecta y lee nombre, appId y batería
zowi_cli session list         # muestra los datos de sesión guardados
zowi_cli translate -l es_ES -s "Hola mundo"
```

La referencia completa está en [docs/project/ZOWI_CLI_HOWTO.md](docs/project/ZOWI_CLI_HOWTO.md).

---

Hecho con Qt y QML (núcleo en C++, lógica sin Qt). La interfaz usa la fuente
[Noto Sans](https://fonts.google.com/noto) (SIL Open Font License 1.1, mira [fonts/OFL.txt](fonts/OFL.txt)).

Código abierto: las contribuciones son bienvenidas.

## Privacidad

Zowi Desktop funciona en local: sin cuentas, publicidad, analítica ni perfiles. Nunca pide datos personales.
Solo guarda los datos de emparejamiento del robot, los ajustes, tu secuencia de la Línea de tiempo y el ranking local
(números `Player-NNN` al azar) en archivos de tu carpeta de usuario, además de registros técnicos. El ranking
local no se puede borrar desde la app: solo un administrador puede vaciarlo (`zowi_cli ranking clear`).

Aparte de eso, la app solo usa Internet para el **ranking mundial opcional** y para **Buscar actualizaciones**
en Ajustes (solo pregunta a GitHub o al índice de paquetes de EduTicTac cuál es la última versión). Al abrir la
pestaña del ranking mundial se descarga el top 100 público. Compartir tu puntuación está **desactivado por
defecto**: si marcas la casilla, solo se envían tu `Player-NNN` y tus puntos, puedes borrar tu entrada cuando
quieras desde la misma ventana, y caduca tras 30 días sin mejorar. Un administrador puede desactivar el ranking,
o solo su parte en línea, para toda una instalación (`ranking_enabled`, `ranking_online_allowed`; mira
[docs/project/CONFIG_HOWTO.md](docs/project/CONFIG_HOWTO.md)).

La política completa (en castellano e inglés, **borrador pendiente de revisión**) está en
[docs/project/PRIVACY.md](docs/project/PRIVACY.md).

### Datos personales, en resumen

- La app no pide nombres, edades, correos ni ningún otro dato personal, y no crea cuentas.
- Los identificadores que guarda son técnicos: los números `Player-NNN` al azar del ranking, y la dirección
  Bluetooth y el nombre de tu robot Zowi, que la app necesita para volver a conectarse a él.
- Los registros técnicos, la salida de `zowi_cli logs`, el informe de `zowi_cli doctor` y el zip que crea
  `zowi_cli support-bundle` pueden incluir esa dirección y ese nombre, y los mensajes intercambiados con el
  robot. Revísalos antes de enviárselos a nadie.
- La política explica qué se guarda, dónde y cómo borrarlo (apartado 5); un profesor o un administrador también
  puede desactivar el ranking en línea para toda una instalación.
- La política es un **borrador**: todavía no la ha revisado la oficina de protección de datos, así que no es
  definitiva.

## Documentación del proyecto (en inglés)

- [Índice del proyecto](docs/project/INDEX.md)
- [Índice de pantallas](docs/project/screens/INDEX.md)
