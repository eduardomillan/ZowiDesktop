# TODO LIST

## Bugs detectados

- [X] Al iniciar ZowiDesktop, se queda todo el rato en "Conectando..." la statusbar. Debería intentar la conexión según el transport que tenga configurado, durante un tiempo limitado por timeout. Si no es posible la conexión (auto, usb o bluetooth) debería indicarlo en dicha statusbar.
- [X] En docs/tests hay un ZOWILIB_HOWTO, debería referenciarse con TEST_ al inicio.
- [X] Si el robot tiene el firmware modificado (por bitbloq, por ejemplo), el proceso de renombrado falla
- [X] Si se intenta 'renombrar' a Zowi con el mismo nombre que ya tiene, el proceso de renombrado falla
- [X] Al iniciar la aplicación con robot registrado, no muestra el porcentaje de batería
- [X] En Zowi CLI, comando 'control', se mapean las teclas con las teclas de cursor y también con las teclas A,W,S,D,Q,E de la siguiente forma:
  - Adelante: Flecha arriba del cursor o W. Corresponde al movimiento WALK FORWARD
  - Atrás: Flecha abajo del cursor o S. Movimiento: WALK BACKWARD
  - Izquierda: Flecha izquierda del cursor o A. Movimiento MOONWALKER LEFT.
  - Derecha: Flecha derecha del cursor o D. Movimiento: MOONWALKER_RIGHT.
  - Giro izquierda. Tecla Q. Movimiento: TURN_LEFT
  - Giro derecha. Tecla E. Movimiento: TURN_RIGHT
- [X] En `src/views/main.qml` falta internacionalizar la línea `rootNotice.show("Robot already named \"" + Robot.deviceName + "\". Keeping it.")`.
- [X] Cuando no hay disponible ningún robot ni por USB ni Bt y hay un robot registrado, el programa se queda en "Conectando..." por siempre, cuando debería haber un timeout de unos 10 segundos y pasar a "modo demo".
- [X] Cuando no se encuentra ningún robot en la ventana de escaneo, no debería mostrarse la lista de robots. Solamente debe aparecer esta lista cuando se encuentre al menos un robot. Si al cabo de un tiempo no se ha encontrado ningún robot, que lo indique mediante un mensaje en ese mismo lugar. 
- [X] Revisar por qué, al registrar Zowi y renombrar, hay que renombrar dos veces.

## Nuevas funcionalidades

- [X] Al "olvidar a Zowi" se debe emitir un renombrado de fábrica (nombre 'Zowi' original), si es posible la conexión al robot.
- [X] Al conectar con un Zowi nuevo, es posible que tenga almacenado un nombre distinto al default, por una conexión anterior. En ese caso, el wizard no pedirá renombrarlo y saltará a la homescreen directamente.
- [X] Añadir un comando en `zowi_cli session` llamado `clear` que borre todos los valores de sesión almacenados.
- [X] La ventana DEV se puede mostrar/ocultar con Ctrl+D en cualquier screen. Es un panel contenido dentro de la ventana principal, movible y redimensionable en 4 lados/esquinas, con geometría persistente (se centraliza en main.qml, no por pantalla).
- [ ] Añadir dos funciones de renombrado, según las zowiLibs, que permita indicar el nombre de fábrica ($) o robot sin bautizar (#). Probar si funciona.
- [X] Revisar que, en el comando de 'rename', el máximo de caracteres es de 10, según se ha comprobado en zowiLibs. (Firmware: buffer de 11 bytes sin sitio para el terminador → 10 bytes; las tildes cuentan 2. Validado en core, CLI y asistente.)
- [X] El "action" del proyecto "Robot alarma" reprograma el robot con el firmware de alarma (`ZOWI_Alarm_v2.hex`) desde la propia ventana del proyecto (`ProjectScreen`), con progreso y confirmación de batería baja (mismo `FirmwareInstallOverlay` que el restore de Settings).
- [ ] Cuando se progame el nuevo firmware, reducir al 20% de batería el proceso con el que el robot se pone en estado de alarma (ahora es al 50%).
- [ ] En el README, añadir información sobre la política de privacidad y gestión de datos personales.
- [ ] Mostrar en la status bar un emoticono cuando exista configuración del sistema en `/etc/ZowiDesktop/` y otro emoticono distinto cuando exista configuración de usuario en `~/.config/ZowiDesktop/`, para ver de un vistazo qué capas de configuración están activas (ver `docs/project/CONFIG_HOWTO.md`).

## Cambios
- [X] Sustituir la flecha "atrás" por el botón "back" (imagen de flecha izquierda) que se utiliza en la app Android original
- [X] En settings, añadir opción para cambiar idioma (que se vuelva a la pantalla de splash)
- [X] Añadir ayuda de la línea de comandos (help) a los scripts disponibles
- [X] Revisar los scripts actuales (carpetas /scripts y /packaging) y ver si tenemos todos los necesarios, por ejemplo, para ejecutar el Release.
- [X] Acceso al ranking desde la home screen.
- [X] Reducir el texto explicativo de los proyectos al 85% de pantalla (o un porcentaje que quede bien en pantalla)
- [ ] Unificar todos los modales del proyecto en un solo componente QML reutilizable (hoy hay varios con estilo parecido: la confirmación de batería baja de `FirmwareInstallOverlay`, `ConfirmOverlay`, `AchievementUnlockDialog`, `RankingDialog`, los selectores de movimientos y bocas, etc.), con un mismo aspecto, fondo atenuado, cierre con Esc y sin popups de ventana (Wayland).


## Windows
- [X] Implementar la conexión por USB y probar todo el flujo de la aplicación
