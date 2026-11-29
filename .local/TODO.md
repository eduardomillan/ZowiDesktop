# TODO LIST

Numeración de los elementos: **TB** = bug, **TN** = nueva funcionalidad, **TC** = cambio, **TM** = mejora. Cada serie empieza en 1 y los números no se reutilizan (los elementos hechos también cuentan).

## Bugs detectados

- [X] **TB1.** Al iniciar ZowiDesktop, se queda todo el rato en "Conectando..." la statusbar. Debería intentar la conexión según el transport que tenga configurado, durante un tiempo limitado por timeout. Si no es posible la conexión (auto, usb o bluetooth) debería indicarlo en dicha statusbar.
- [X] **TB2.** En docs/tests hay un ZOWILIB_HOWTO, debería referenciarse con TEST_ al inicio.
- [X] **TB3.** Si el robot tiene el firmware modificado (por bitbloq, por ejemplo), el proceso de renombrado falla
- [X] **TB4.** Si se intenta 'renombrar' a Zowi con el mismo nombre que ya tiene, el proceso de renombrado falla
- [X] **TB5.** Al iniciar la aplicación con robot registrado, no muestra el porcentaje de batería
- [X] **TB6.** En Zowi CLI, comando 'control', se mapean las teclas con las teclas de cursor y también con las teclas A,W,S,D,Q,E de la siguiente forma:
  - Adelante: Flecha arriba del cursor o W. Corresponde al movimiento WALK FORWARD
  - Atrás: Flecha abajo del cursor o S. Movimiento: WALK BACKWARD
  - Izquierda: Flecha izquierda del cursor o A. Movimiento MOONWALKER LEFT.
  - Derecha: Flecha derecha del cursor o D. Movimiento: MOONWALKER_RIGHT.
  - Giro izquierda. Tecla Q. Movimiento: TURN_LEFT
  - Giro derecha. Tecla E. Movimiento: TURN_RIGHT
- [X] **TB7.** En `src/views/main.qml` falta internacionalizar la línea `rootNotice.show("Robot already named \"" + Robot.deviceName + "\". Keeping it.")`.
- [X] **TB8.** Cuando no hay disponible ningún robot ni por USB ni Bt y hay un robot registrado, el programa se queda en "Conectando..." por siempre, cuando debería haber un timeout de unos 10 segundos y pasar a "modo demo".
- [X] **TB9.** Cuando no se encuentra ningún robot en la ventana de escaneo, no debería mostrarse la lista de robots. Solamente debe aparecer esta lista cuando se encuentre al menos un robot. Si al cabo de un tiempo no se ha encontrado ningún robot, que lo indique mediante un mensaje en ese mismo lugar. 
- [X] **TB10.** Revisar por qué, al registrar Zowi y renombrar, hay que renombrar dos veces.
- [X] **TB11.** En el proyecto Adivinawi, el botón de carga del firmware y sus mensajes decían "alarma"; ahora dicen "Adivinawi" (textos propios por proyecto, con traducciones).
- [ ] **TB12.** Timeline: posible fallo cuando la secuencia termina en un movimiento. Tras el último `&&F` de un movimiento el anfitrión no hace nada: no se envía el Stop final ni se emite `sequenceCompleted` (puntuación y ranking); solo ocurre si la secuencia acaba en una animación o una boca. Detectado por lectura del código al mover la lógica a core (TM1), sin reproducir con robot; el test `ack_last_movement_is_nothing` (`test_timeline_player`) recoge el comportamiento actual y habrá que cambiarlo al arreglarlo. Probar con una secuencia que acabe en un movimiento y, si se confirma, corregirlo (ver `.local/ROBOT_CONTROLLER_REFACTOR.md`).

## Cambios
- [X] **TC1.** Sustituir la flecha "atrás" por el botón "back" (imagen de flecha izquierda) que se utiliza en la app Android original
- [X] **TC2.** En settings, añadir opción para cambiar idioma (que se vuelva a la pantalla de splash)
- [X] **TC3.** Añadir ayuda de la línea de comandos (help) a los scripts disponibles
- [X] **TC4.** Revisar los scripts actuales (carpetas /scripts y /packaging) y ver si tenemos todos los necesarios, por ejemplo, para ejecutar el Release.
- [X] **TC5.** Acceso al ranking desde la home screen.
- [X] **TC6.** Reducir el texto explicativo de los proyectos al 85% de pantalla (o un porcentaje que quede bien en pantalla)
- [ ] **TC7.** Unificar todos los modales del proyecto en un solo componente QML reutilizable (hoy hay varios con estilo parecido: la confirmación de batería baja de `FirmwareInstallOverlay`, `ConfirmOverlay`, `AchievementUnlockDialog`, `RankingDialog`, los selectores de movimientos y bocas, etc.), con un mismo aspecto, fondo atenuado, cierre con Esc y sin popups de ventana (Wayland).
- [ ] **TC8.** En los diálogos modales de advertencia de batería baja (instalar firmware / restaurar), los botones deben decir "Continuar" y "Cancelar" (hoy dicen "Sí" / "No", las claves genéricas `confirm` / `cancel` de cada pantalla que usa `FirmwareInstallOverlay`: `ProjectScreen.qml`, `SettingsScreen.qml`), con sus traducciones. Tenerlo en cuenta al unificar los modales (TC7).
- [ ] **TC9.** Añadir un diálogo de confirmación al intentar restaurar el firmware de fábrica (Ajustes), que hoy se ejecuta directamente al pulsar, y que además avise de la batería baja cuando proceda. Puede ser un modal común: el texto de confirmación y, si la batería está baja, el aviso en el mismo diálogo, y el usuario confirma una sola vez (si ambas cosas son "sí", continúa; si cancela, no se toca el robot). Tenerlo en cuenta con TC7 (unificar modales) y TC8 (botones Continuar/Cancelar); la batería baja ya se decide en `FirmwareRestore` (core), así que el diálogo común tendría que pedirse antes de iniciar la secuencia o integrarse con su paso de confirmación.
- [ ] **TC10.** Añadir un diálogo de confirmación al intentar olvidar a Zowi (Ajustes: "Olvidar Zowi" y la acción "olvidar y reconfigurar"), que hoy se ejecuta directamente al pulsar. Debe avisar de lo que implica: se borra el registro del Zowi en la aplicación y, si se puede conectar con el robot, se le devuelve al nombre de fábrica. Reutilizar `ConfirmOverlay` (ver TC7 y TC8).

## Nuevas funcionalidades

- [X] **TN1.** Al "olvidar a Zowi" se debe emitir un renombrado de fábrica (nombre 'Zowi' original), si es posible la conexión al robot.
- [X] **TN2.** Al conectar con un Zowi nuevo, es posible que tenga almacenado un nombre distinto al default, por una conexión anterior. En ese caso, el wizard no pedirá renombrarlo y saltará a la homescreen directamente.
- [X] **TN3.** Añadir un comando en `zowi_cli session` llamado `clear` que borre todos los valores de sesión almacenados.
- [X] **TN4.** La ventana DEV se puede mostrar/ocultar con Ctrl+D en cualquier screen. Es un panel contenido dentro de la ventana principal, movible y redimensionable en 4 lados/esquinas, con geometría persistente (se centraliza en main.qml, no por pantalla).
- [ ] **TN5.** Añadir dos funciones de renombrado, según las zowiLibs, que permita indicar el nombre de fábrica ($) o robot sin bautizar (#). Probar si funciona.
- [X] **TN6.** Revisar que, en el comando de 'rename', el máximo de caracteres es de 10, según se ha comprobado en zowiLibs. (Firmware: buffer de 11 bytes sin sitio para el terminador → 10 bytes; las tildes cuentan 2. Validado en core, CLI y asistente.)
- [X] **TN7.** El "action" del proyecto "Robot alarma" reprograma el robot con el firmware de alarma (`ZOWI_Alarm_v2.hex`) desde la propia ventana del proyecto (`ProjectScreen`), con progreso y confirmación de batería baja (mismo `FirmwareInstallOverlay` que el restore de Settings).
- [ ] **TN8.** Cuando se progame el nuevo firmware, reducir al 20% de batería el proceso con el que el robot se pone en estado de alarma (ahora es al 50%).
- [ ] **TN9.** En el README, añadir información sobre la política de privacidad y gestión de datos personales.
- [X] **TN10.** Mostrar en la status bar un emoticono cuando exista configuración del sistema en `/etc/ZowiDesktop/` y otro emoticono distinto cuando exista configuración de usuario en `~/.config/ZowiDesktop/`, para ver de un vistazo qué capas de configuración están activas (ver `docs/project/CONFIG_HOWTO.md`).
- [X] **TN11.** Implementar la conexión por USB y probar todo el flujo de la aplicación (Windows).
- [ ] **TN12.** Pantalla de configuración de usuario y de sistema dentro de la app (escribe `~/.config/ZowiDesktop/config.json` y `/etc/ZowiDesktop/config.json`). Es imprescindible que el sistema permita cambiar los ajustes: solo se podrá editar lo que esté habilitado a nivel de sistema (`allow_user_config`); si no, la pantalla no deja editar y explica por qué. Por decidir: claves editables, permisos para `/etc`, aplicar en caliente o al reiniciar, y mostrar qué capa define cada valor (ver TN10).

## Mejoras

- [X] **TM1.** Mover a core la lógica de `TimelineController` (hoy unas 200 de sus 422 líneas no necesitan Qt): resolución nombre -> comando (movimientos, gestos, bocas; incluye el número mágico de la boca diagonal inversa, duplicado en `MouthSelectorContent.qml`), conversión chip <-> comando, duración en ms y direcciones permitidas, expansión de repeticiones y la decisión de qué hacer tras cada ack. Dejar solo el pegamento de Qt (temporizadores, `sendData`, señales) y añadir tests. Detalle en `.local/ROBOT_CONTROLLER_REFACTOR.md`.
