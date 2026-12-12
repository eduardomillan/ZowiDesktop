# Política de privacidad de Zowi Desktop / Zowi Desktop privacy policy

> **BORRADOR — pendiente de revisión.** Este texto describe lo que la aplicación
> hace hoy (comprobado en el código del repositorio). Antes de publicarlo hay que:
> (1) completar el responsable y el contacto (marcados con `[...]`), (2) revisarlo
> con la Delegación de Protección de Datos de la Generalitat o con un asesor
> jurídico, y (3) cerrar los puntos marcados como *por definir* (sección 7).
> No es asesoramiento jurídico.
>
> **DRAFT — pending review.** This text describes what the app does today (checked
> against the repository code). Before publishing: fill in the controller and contact
> (`[...]`), have it reviewed by the Generalitat's data-protection office or a legal
> adviser, and settle the *to be defined* points (section 7). Not legal advice.

**Última actualización / Last updated:** [FECHA / DATE] ·
**Responsable / Controller:** [NOMBRE / ENTIDAD] · **Contacto / Contact:** [CORREO / EMAIL]

---

## Decisiones pendientes / Pending decisions

**Español.** Antes de publicar esta política hay que cerrar estos puntos:

1. **Responsable y contacto.** Quién es el responsable del tratamiento y a qué correo se dirigen las peticiones de derechos. Aparece como `[...]` en la cabecera y en la sección 10. Lo decide el equipo del proyecto junto con EduTicTac.
2. **Revisión jurídica.** El texto debe validarlo la Delegación de Protección de Datos de la Generalitat o un asesor jurídico.
3. **Consentimiento de menores de 14 años** para el ranking online: falta el mecanismo por el que padres o tutores dan su consentimiento (sección 7).
4. **Ubicación del servicio de ranking.** Hay que confirmar la región de la base de datos D1 en Cloudflare y decidir si el ranking se queda allí (opción A) o pasa al servidor de EduTicTac en Francia (opción B, ver `RANKING_HOWTO.md`). Según la opción cambian el anexo de Cloudflare y el país de la sección 7.
5. **Naturaleza del `Player-NNN`:** comprobado en el código. El diálogo «Nuevo jugador» no admite escribir el número: la aplicación lo elige al azar (`RankingStore::suggestFreeNumber`) y el botón del dado propone otro. En el servidor solo se guardan el número, las puntuaciones, las fechas, la huella del código secreto y contadores de IP con huella; no hay nombres. Queda pendiente la consulta a la Delegación de Protección de Datos para confirmar que un número aleatorio no es dato personal. Hasta entonces no se afirma cumplimiento normativo.
6. **Fecha de publicación:** actualizar la fecha de la cabecera al publicar.

**English.** These points must be settled before this policy is published:

1. **Controller and contact.** Who is the data controller and which address receives rights requests. It appears as `[...]` in the header and in section 10. The project team decides this together with EduTicTac.
2. **Legal review.** The text must be validated by the Generalitat's data-protection office or a legal adviser.
3. **Parental consent for under-14s** in the online ranking: the mechanism by which parents or guardians give consent is missing (section 7).
4. **Location of the ranking service.** Confirm the region of the Cloudflare D1 database and decide whether the ranking stays there (option A) or moves to EduTicTac's server in France (option B, see `RANKING_HOWTO.md`). Depending on the option, the Cloudflare annex and the country in section 7 change.
5. **Nature of the `Player-NNN`:** checked in the code. The "New player" dialog does not accept a typed number: the app picks it at random (`RankingStore::suggestFreeNumber`), and the dice button proposes another. The server stores only the number, scores, dates, a hash of the secret code and hashed IP counters; no names. Confirmation from the Generalitat's data-protection office that a random number is not personal data is still pending. Until then, compliance is not claimed.
6. **Publication date:** update the header date when publishing.

---

## Español

### Índice

1. [Resumen](#1-resumen)
2. [Qué es y qué no es Zowi Desktop](#2-qué-es-y-qué-no-es-zowi-desktop)
3. [Qué datos se guardan y dónde](#3-qué-datos-se-guardan-y-dónde)
4. [Qué NO hace la aplicación](#4-qué-no-hace-la-aplicación)
5. [Conexiones con Internet](#5-conexiones-con-internet)
6. [Menores y centros educativos](#6-menores-y-centros-educativos)
7. [Ranking online](#7-ranking-online)
8. [Cuánto tiempo se conservan los datos](#8-cuánto-tiempo-se-conservan-los-datos)
9. [Cómo borrar tus datos](#9-cómo-borrar-tus-datos)
10. [Tus derechos y cómo ejercerlos](#10-tus-derechos-y-cómo-ejercerlos)
11. [Seguridad](#11-seguridad)
12. [Cambios en esta política](#12-cambios-en-esta-política)
13. [Referencias revisadas](#13-referencias-revisadas)

### 1. Resumen

- Zowi Desktop funciona **en tu ordenador**. No tiene cuentas, publicidad, analítica ni perfiles.
- La aplicación **no pide** nombre, edad, correo, dirección ni ningún otro dato personal.
- Los únicos identificadores son técnicos: la dirección Bluetooth o el puerto USB de tu Zowi, su nombre y los números `Player-NNN` del ranking local (elegidos al azar por la aplicación, sin que el jugador pueda escribirlos).
- Solo sale a Internet si tú lo pides: «Buscar actualizaciones» en Ajustes, y el ranking online opcional, solo si lo activas (sección 7).

### 2. Qué es y qué no es Zowi Desktop

Zowi Desktop es una aplicación de escritorio, de software libre, para programar y
manejar el robot educativo Zowi. Esta política describe **solo la aplicación de
escritorio y la herramienta de línea de comandos `zowi_cli`**. No describe los
sitios web de EduTicTac ni de terceros: cada uno tiene su propia política (ver la
sección 13).

### 3. Qué datos se guardan y dónde

Todo se guarda en archivos de tu carpeta de usuario. No sale de tu equipo salvo lo indicado en la sección 5.

| Dato | Para qué | Dónde |
|------|----------|-------|
| Dirección Bluetooth o puerto USB del Zowi, nombre, versión de firmware, batería y tipo de conexión | Recordar tu robot para volver a conectar | `ZowiApp.json` (sesión) |
| Idioma, avisos de ayuda ya vistos, últimas puntuaciones de Memory y Pintabocas, y la secuencia que montas en Timeline | Recordar tus ajustes y tu trabajo | `ZowiApp.json` |
| Preferencias de proyectos | Recordar tus ajustes | Carpeta de datos de Zowi Desktop |
| Jugadores del ranking local (`Player-NNN`, número de 3 cifras elegido al azar por la aplicación), sus mejores puntuaciones y la fecha del último cambio | Mostrar el ranking local | `ZowiRanking.json` |
| Código secreto de tu entrada en el ranking online (solo si la compartes) | Poder actualizar o borrar tu entrada | `ZowiRanking.json` (pensado para que solo lo lea tu usuario) |
| Registros técnicos (logs): mensajes de funcionamiento, que pueden incluir la dirección Bluetooth, el nombre del robot y los mensajes intercambiados con él | Diagnosticar fallos | `ZowiDesktop-AAAA-MM-DD.log` y `ZowiCLI-AAAA-MM-DD.log` |

**Ubicación habitual:**

- Linux: `~/.config/ZowiDesktop/` (sesión y ranking) y `~/.local/share/ZowiDesktop/` (registros).
- Windows: `%APPDATA%\ZowiDesktop\` y `%LOCALAPPDATA%\ZowiDesktop\`.

**Dos cosas que conviene saber:**

- **El nombre del robot** se guarda en tu equipo. Usa nombres sin datos personales (nada de nombres reales, apellidos ni correos).
- **Los registros no se borran solos.** Contienen lo que se indica en la tabla; revísalos antes de enviarlos a nadie.

El comando `zowi_cli support-bundle` reúne los registros y el informe de `doctor` en un único archivo zip que tú decides a quién envías. **No oculta nada**: puede contener la dirección Bluetooth y el nombre del robot.

Los jugadores del ranking son **números**, no personas: no se asocian a ningún nombre real.

### 4. Qué NO hace la aplicación

- No usa la cámara, el micrófono ni la ubicación.
- No pide cuenta ni contraseña.
- No tiene publicidad, compras dentro de la app ni analítica.
- No hace seguimiento de tu actividad ni crea perfiles.
- No vende ni comparte datos con empresas.
- No envía tus datos a EduTicTac ni a nadie, salvo lo indicado en la sección 5.

### 5. Conexiones con Internet

La aplicación solo se conecta a Internet en estos casos:

1. **«Buscar actualizaciones»** (Ajustes): pide a GitHub o al índice de paquetes de EduTicTac el número de la última versión. No envía datos sobre ti, salvo los que revela cualquier petición web, como tu dirección IP.
2. **Ranking online** (sección 7), solo cuando esté activo y lo hayas aceptado.
3. **Enlaces**: al abrir la web del proyecto, un proyecto o la ayuda, se abre tu **navegador**. El sitio visitado trata tus datos según su propia política.

La única comunicación con el robot es **Bluetooth o USB con tu Zowi**. La aplicación busca robots cercanos para emparejarlo.

### 6. Menores y centros educativos

- Zowi Desktop está pensado para alumnado de primaria y secundaria. No pide datos personales del alumnado y no crea perfiles.
- En un centro educativo, se recomienda que el profesorado o el administrador:
  - no escriba datos personales (nombres reales, correos, etc.) en los nombres de los robots;
  - desactive el ranking online para toda la instalación con `ranking_online_allowed` en `/etc/ZowiDesktop/config.json` (ver `CONFIG_HOWTO.md`);
  - aplique estas reglas en los equipos de aula.
- Cuando un alumno o alumna menor de 14 años use la aplicación en casa, quien ejerce la tutela debe conocer esta política.

### 7. Ranking online

El ranking online es **opcional**: la casilla «Compartir mi puntuación en el ranking mundial» viene desmarcada y, mientras esté desmarcada, no se envía nada. Solo lo activas tú, desde la pestaña «Mundial» del ranking. El administrador puede desactivarlo para toda la instalación (sección 6).

- **Qué se envía:** tu `Player-NNN`, tu puntuación total (normalizada a puntos) y, en el primer registro, un código secreto que el servidor te devuelve para poder actualizar o borrar tu entrada. Nada más: ni nombre, ni hora, ni historial.
- **Qué se publica:** el `Player-NNN` y el total, en una lista pública de las 100 mejores puntuaciones.
- **Dónde se guarda:** el servidor es un Worker de Cloudflare con una base de datos D1. El código secreto solo se guarda en el servidor como huella (hash); en tu equipo queda en `ZowiRanking.json`.
- **Cuándo no se envía nada:** con la casilla desmarcada, la aplicación no hace ninguna petición. Solo abrir la pestaña «Mundial» descarga la lista pública de las 100 mejores.
- **Cómo dejar de compartir:** desmarcando la casilla (la entrada caduca sola a los 30 días) o pulsando «Bórrame» (se borra al momento).
- **Borrar el ranking local no borra la entrada online**, y al revés.
- **Base legal:** tu consentimiento. Para menores de 14 años, el consentimiento lo darían sus padres o tutores: *mecanismo por definir*.
- **Terceros:** Cloudflare aloja el servicio y recibe las peticiones: *país por definir*. Cloudflare ve tu dirección IP al recibir las peticiones. El servicio guarda una huella (hash) de la IP solo para limitar abusos (60 peticiones por IP y día) y borra esos contadores a los 2 días.
- **Análisis pendiente:** el `Player-NNN` lo elige al azar la aplicación y el jugador no puede escribirlo (decisión 5). Aun así, **no se afirma cumplimiento normativo** hasta tener la respuesta de la Delegación de Protección de Datos.
- **Historial:** el historial de `gh-pages` conserva las entradas publicadas antes del cambio a Cloudflare.

### 8. Cuánto tiempo se conservan los datos

| Dato | Plazo |
|------|-------|
| Datos de sesión, ranking local y ajustes | Hasta que los borres (sección 9) |
| Registros técnicos | Indefinido: no se borran solos |
| Entrada del ranking online | 30 días sin mejorar la puntuación, o si sales del top 100 |
| Contadores de peticiones por IP del ranking online (huella) | 2 días |

### 9. Cómo borrar tus datos

1. Cierra la aplicación.
2. Borra las carpetas de la sección 3 (o solo el archivo que quieras).
3. El ranking local **no tiene botón de borrado dentro de la aplicación**. Lo puede vaciar el administrador con `zowi_cli ranking clear`, o puedes borrar tú el archivo `ZowiRanking.json`.
4. El ranking online se puede borrar desde la propia ventana de la aplicación («Bórrame»); si no, caduca sola a los 30 días.

### 10. Tus derechos y cómo ejercerlos

Puedes **acceder, rectificar, borrar, limitar y oponerte** al tratamiento de tus datos, escribiendo a [CORREO / EMAIL]. También puedes retirar tu consentimiento para el ranking online en cualquier momento.

Si no estás de acuerdo con la respuesta, puedes presentar una reclamación ante la **Agencia Española de Protección de Datos** (aepd.es) o, en Cataluña, ante la **Autoritat Catalana de Protecció de Dades** (apdcat.cat).

### 11. Seguridad

- Los datos no salen del equipo (salvo la sección 5), así que la protección depende de la cuenta del sistema operativo de ese equipo. Usa una cuenta con contraseña y no compartas la carpeta de datos.
- El ranking online usa comunicación cifrada (HTTPS). El servidor solo guarda la huella del código secreto, nunca el código.
- *Pendiente de verificar:* permisos de los archivos de datos en cada sistema operativo.

### 12. Cambios en esta política

Si la política cambia, se actualizará la fecha de arriba y el cambio se anunciará en la documentación del proyecto. Las versiones anteriores quedan en el historial de Git.

### 13. Referencias revisadas

Para redactar esta política se revisaron:

- **EduTicTac** (`https://edutictac.es/privacitat.html`, en catalán). Del texto se toman: el responsable y el correo de contacto, el derecho a reclamar ante la AEPD, la regla de menores de 14 años para cuentas, el borrado en 30 días y el principio de no ceder datos. No se hereda nada de sus aplicaciones web, que son servicios distintos.
- **Kahoot!** (`https://trust.kahoot.com/privacy-policy/`), juego educativo muy conocido. Se toman como referencia: que el juego identifica a los jugadores solo por apodo, que no hay publicidad dirigida a menores, que no se vende ningún dato personal y que la edad mínima para cuenta depende del país (13 en EE. UU., 16 en otros), con consentimiento del centro en el caso de los menores.
- **Scratch** (`https://scratch.mit.edu/privacy_policy`): no se pudo leer (error 404 en la comprobación).
- **Duolingo** (`https://www.duolingo.com/privacy`): la página no devolvió contenido (requiere JavaScript); no se usa.

Esta política es más restrictiva que las dos referencias leídas: Zowi Desktop no tiene cuentas ni servicios en la nube, y el único envío externo es el ranking opcional.

### 14. Por definir antes de publicar

- Responsable y contacto (sección cabecera).
- Mecanismo de consentimiento parental para el ranking online.
- País del proveedor del ranking online (Cloudflare).
- Revisión de la Delegación de Protección de Datos o de un asesor jurídico.

---

## English

### Contents

1. [Summary](#1-summary-en)
2. [What Zowi Desktop is and is not](#2-what-zowi-desktop-is-and-is-not)
3. [What data is stored and where](#3-what-data-is-stored-and-where)
4. [What the app does NOT do](#4-what-the-app-does-not-do)
5. [Internet connections](#5-internet-connections)
6. [Children and schools](#6-children-and-schools)
7. [Online ranking](#7-online-ranking)
8. [How long data is kept](#8-how-long-data-is-kept)
9. [How to delete your data](#9-how-to-delete-your-data)
10. [Your rights and how to exercise them](#10-your-rights-and-how-to-exercise-them)
11. [Security](#11-security)
12. [Changes to this policy](#12-changes-to-this-policy)
13. [References reviewed](#13-references-reviewed)

### 1. Summary (EN)

- Zowi Desktop runs **on your computer**. It has no accounts, advertising, analytics or profiling.
- The app **does not ask** for your name, age, email, address or any other personal data.
- The only identifiers are technical: the Bluetooth address or USB port of your Zowi, its name, and the `Player-NNN` numbers of the local ranking (picked at random by the app; the player cannot type them).
- It goes to the Internet only when you ask: "Search for updates" in Settings, and the optional online ranking, only if you turn it on (section 7).

### 2. What Zowi Desktop is and is not

Zowi Desktop is a free-software desktop application for programming and controlling the Zowi educational robot. This policy covers **only the desktop app and the `zowi_cli` command-line tool**. It does not cover the EduTicTac websites or third-party services, each of which has its own policy.

### 3. What data is stored and where

Everything is stored in files in your user folder and stays on your computer, except as described in section 5.

| Data | Purpose | Where |
|------|---------|-------|
| Bluetooth address or USB port of the Zowi, name, firmware version, battery and connection type | Remember your robot to reconnect | `ZowiApp.json` (session) |
| Language, help notices already seen, last Memory and Pintabocas scores, and the sequence you build in Timeline | Remember your settings and work | `ZowiApp.json` |
| Project preferences | Remember your settings | Zowi Desktop data folder |
| Local ranking players (`Player-NNN`, 3-digit number picked at random by the app), their best scores and the date of the last change | Show the local ranking | `ZowiRanking.json` |
| Secret code of your online ranking entry (only if you share it) | Update or delete your entry | `ZowiRanking.json` (readable only by your user) |
| Technical logs: operation messages that may include the Bluetooth address, the robot name and the messages exchanged with it | Diagnose problems | `ZowiDesktop-YYYY-MM-DD.log` and `ZowiCLI-YYYY-MM-DD.log` |

**Usual locations:** Linux: `~/.config/ZowiDesktop/` and `~/.local/share/ZowiDesktop/`. Windows: `%APPDATA%\ZowiDesktop\` and `%LOCALAPPDATA%\ZowiDesktop\`.

**Two things to know:**

- **The robot name** is stored on your computer. Use names without personal data (no real names, surnames or emails).
- **Logs are not deleted automatically.** They contain what the table says; check them before sending them to anyone.

The `zowi_cli support-bundle` command gathers the logs and the `doctor` report into one zip file, which you choose to whom you send. **It does not hide anything**: it can contain the robot's Bluetooth address and name.

Ranking players are **numbers**, not people: they are not linked to any real name.

### 4. What the app does NOT do

- It does not use the camera, microphone or location.
- It does not ask for an account or password.
- It has no advertising, in-app purchases or analytics.
- It does not track your activity or build profiles.
- It does not sell or share data with companies.
- It does not send your data to EduTicTac or anyone else, except as described in section 5.

### 5. Internet connections

The app connects to the Internet only in these cases:

1. **"Search for updates"** (Settings): asks GitHub or EduTicTac's package index for the latest version number. It sends no data about you beyond what any web request reveals, such as your IP address.
2. **Online ranking** (section 7), only when it is active and you have accepted it.
3. **Links**: when you open the project website, a project or the help, your **browser** opens. The visited site handles your data under its own policy.

The only communication with the robot is **Bluetooth or USB with your Zowi**. The app scans for nearby robots to pair with.

### 6. Children and schools

- Zowi Desktop is aimed at primary and secondary school students. It does not ask for students' personal data and does not build profiles.
- In a school, teachers or the administrator should:
  - not type personal data (real names, emails, etc.) in robot names;
  - turn off the online ranking for the whole installation with `ranking_online_allowed` in `/etc/ZowiDesktop/config.json` (see `CONFIG_HOWTO.md`);
  - apply these rules on classroom computers.
- When a child under 14 uses the app at home, the parent or guardian should read this policy.

### 7. Online ranking

The online ranking is **optional**: the "Share my score in the world ranking" checkbox is off by default and, while it is off, nothing is sent. Only you turn it on, from the "World" tab of the ranking. The administrator can turn it off for a whole installation (section 6).

- **What is sent:** your `Player-NNN`, your total score (normalised to points) and, on the first registration, a secret code that the server returns so you can update or delete your entry. Nothing else: no name, no time, no history.
- **What is published:** the `Player-NNN` and the total, in a public list of the top 100 scores.
- **Where it is kept:** the server is a Cloudflare Worker with a D1 database. The secret code is stored on the server only as a hash; on your computer it is kept in `ZowiRanking.json`.
- **When nothing is sent:** while the checkbox is off, the app makes no request at all. Opening the "World" tab only downloads the public top-100 list.
- **How to stop sharing:** untick the box (the entry expires on its own after 30 days) or press "Delete me" (it is deleted at once).
- **Deleting the local ranking does not delete the online entry**, and the other way round.
- **Legal basis:** your consent. For children under 14, their parents or guardians would give it: *mechanism to be defined*.
- **Third parties:** Cloudflare hosts the service and receives the requests: *country to be defined*. Cloudflare sees your IP address when receiving requests. The service keeps a hash of the IP only to limit abuse (60 requests per IP per day) and deletes those counters after 2 days.
- **Pending analysis:** the app picks the `Player-NNN` at random and the player cannot type it (decision 5). Even so, **compliance is not claimed** until the Generalitat's data-protection office answers.
- **History:** the `gh-pages` history keeps entries published before the switch to Cloudflare.

### 8. How long data is kept

| Data | Period |
|------|--------|
| Session data, local ranking and settings | Until you delete them (section 9) |
| Technical logs | Indefinite: not deleted automatically |
| Online ranking entry | 30 days without improving the score, or when you leave the top 100 |
| IP request counters of the online ranking (hashed) | 2 days |

### 9. How to delete your data

1. Close the app.
2. Delete the folders in section 3 (or just the file you want).
3. The local ranking **has no delete button inside the app**. The administrator can wipe it with `zowi_cli ranking clear`, or you can delete the `ZowiRanking.json` file yourself.
4. The online ranking can be deleted from the app's own window ("Delete me"); otherwise it expires on its own after 30 days.

### 10. Your rights and how to exercise them

You can **access, correct, delete, restrict and object** to the processing of your data by writing to [EMAIL]. You can also withdraw your consent to the online ranking at any time.

If you disagree with the reply, you can complain to the **Spanish Data Protection Agency** (aepd.es) or, in Catalonia, to the **Catalan Data Protection Authority** (apdcat.cat).

### 11. Security

- Data does not leave the computer (except section 5), so protection depends on the operating-system account of that computer. Use a password-protected account and do not share the data folder.
- The online ranking uses encrypted communication (HTTPS). The server stores only a hash of the secret code, never the code itself.
- *Pending verification:* file permissions of the data files on each operating system.

### 12. Changes to this policy

If the policy changes, the date above will be updated and the change announced in the project documentation. Earlier versions remain in the Git history.

### 13. References reviewed

- **EduTicTac** (`https://edutictac.es/privacitat.html`, in Catalan). Taken: the controller and contact email, the right to complain to the AEPD, the under-14 rule for accounts, deletion within 30 days, and the principle of not passing data on. Its web apps are separate services and nothing from them is inherited.
- **Kahoot!** (`https://trust.kahoot.com/privacy-policy/`), a well-known educational game. Taken: players are identified only by a nickname, there is no targeted advertising for children, no personal data is sold, and the minimum age for an account depends on the country (13 in the US, 16 elsewhere), with school consent for minors.
- **Scratch** (`https://scratch.mit.edu/privacy_policy`): could not be read (HTTP 404 when checked).
- **Duolingo** (`https://www.duolingo.com/privacy`): the page returned no content (it needs JavaScript); not used.

This policy is stricter than the two references read: Zowi Desktop has no accounts and no cloud services, and the only external send is the optional ranking.

### 14. To be defined before publishing

- Controller and contact (header).
- Parental consent mechanism for the online ranking.
- Country of the online ranking provider (Cloudflare).
- Review by the Generalitat's data-protection office or a legal adviser.

---

## Anexo: ubicación del servicio de ranking online

El servicio del ranking online corre en Cloudflare (Worker + base de datos D1), y se aloja en `zowi-ranking` (nombre de la base de datos).

- **Worker:** se ejecuta en los centros de Cloudflare de varios países, así que no tiene un único país. Atiende cada petición en el centro más cercano.
- **Base de datos D1:** tiene una región principal, fijada al crearla (opción `--location` de `wrangler d1 create`: `weur`, `eeur`, `wnam`, `enam`, `apac` u `oc`). Esa región no figura en el repositorio: hay que consultarla en el panel de Cloudflare o en el comando con el que se creó. *Región por confirmar.*
- **Empresa:** Cloudflare, Inc. es una empresa estadounidense. Sus transferencias internacionales de datos se rigen por su contrato de tratamiento (DPA) y por las garantías que aplique (cláusulas contractuales tipo o el Marco de Privacidad de Datos UE-EE. UU.). *Comprobar en el DPA vigente.*

Hasta confirmar la región, la sección 7 mantiene «país por definir».

---

## Annex: location of the online ranking service

The online ranking service runs on Cloudflare (Worker + D1 database), in the database called `zowi-ranking`.

- **Worker:** runs in Cloudflare's data centres in several countries, so it has no single country. Each request is served by the nearest data centre.
- **D1 database:** has a primary region, set when it is created (the `--location` option of `wrangler d1 create`: `weur`, `eeur`, `wnam`, `enam`, `apac` or `oc`). That region is not recorded in the repository: check it in the Cloudflare dashboard or in the command used to create it. *Region to be confirmed.*
- **Company:** Cloudflare, Inc. is a US company. Its international data transfers are governed by its data processing agreement (DPA) and by the safeguards that apply (standard contractual clauses or the EU-US Data Privacy Framework). *Check the current DPA.*

Until the region is confirmed, section 7 keeps "country to be defined".
