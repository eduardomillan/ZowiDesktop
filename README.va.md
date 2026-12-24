# Zowi Desktop

[English](README.md) · [Español](README.es.md) · **Valencià**

**Zowi Desktop** et permet jugar, controlar i programar el teu robot **Zowi** des de l'ordinador, en Linux o
Windows, sense mòbil ni tauleta.

Zowi és un xicotet robot de codi obert pensat per a l'educació. Camina, balla, fa cares amb la seua boca de
llums i reacciona al que passa al seu voltant. Amb Zowi Desktop, xiquets i xiquetes (i persones grans amb
curiositat) aprenen el més bàsic de la robòtica i la programació jugant.

<p align="center">
  <img src="docs/images/screenshots/splash.png" alt="Pantalla d'inici amb les banderes d'idioma" width="45%">
  <img src="docs/images/screenshots/welcome.png" alt="Pantalla de benvinguda" width="45%">
</p>

---

## Com funciona

1. **Instal·la l'app** al teu ordinador (mira [Instal·lació](#installació)).
2. **Encén Zowi i connecta'l**, per Bluetooth o amb un cable USB. La primera vegada, un assistent curt troba el
   teu robot i et deixa posar-li nom. Després, l'app el troba sola.
3. **Juga i aprén.** Mou Zowi, crea coreografies, juga i descobrix projectes que ensenyen com funciona el
   robot.
4. **Aconseguix assoliments i punts.** Cada partida suma a la teua puntuació en el rànquing, i provar coses
   noves desbloqueja assoliments, moviments nous i eines noves.

<p align="center">
  <img src="docs/images/screenshots/wizard.png" alt="Assistent: encén Zowi" width="32%">
  <img src="docs/images/screenshots/scan.png" alt="Assistent: tria el teu Zowi" width="32%">
  <img src="docs/images/screenshots/wizard_name.png" alt="Assistent: posa-li nom al teu Zowi" width="32%">
</p>

La barra de dalt sempre mostra com està Zowi: si està connectat, la seua bateria, si va per Bluetooth o USB, el
seu programa i el jugador que està sumant punts.

📖 La **[guia d'usuari](https://eduardomillan.github.io/ZowiDesktop/va/)** completa explica cada pantalla, en
els deu idiomes de l'app.

<p align="center">
  <img src="docs/images/screenshots/home_games.png" alt="Pantalla d'inici amb els jocs" width="720">
</p>

> Les captures mostren l'app en anglés.

---

## Què pots fer

### Moure Zowi

El **Comandament** camina, gira, bota i balla, i mostra gestos, boques i sons. Pots fer servir el ratolí, el
**teclat** (fletxes o `W A S D`) o un **comandament de videojocs** de veritat (USB o Bluetooth).

<p align="center">
  <img src="docs/images/screenshots/gamepad.png" alt="Pantalla del Comandament" width="720">
</p>

### Crear coreografies

La **Cronologia** encadena moviments, gestos i boques en una seqüència. Tria quantes vegades es repetix
cada pas, prem Play i mira com Zowi pren vida.

<p align="center">
  <img src="docs/images/screenshots/timeline.png" alt="Cronologia amb cinc passos" width="720">
</p>

### Jugar

**Memòria** (repetix els moviments que fa Zowi) i **Pintaboques** (copia la boca que mostra Zowi abans que
s'acabe el temps). Les teues millors puntuacions van a un rànquing local, amb un rànquing mundial opcional.

<p align="center">
  <img src="docs/images/screenshots/memory.png" alt="Joc Memòria" width="45%">
  <img src="docs/images/screenshots/ranking.png" alt="Finestra del rànquing" width="45%">
</p>

### Descobrir projectes

Lliçons guiades sobre Zowi (els seus peus, els seus ulls, la seua boca, la seua forma, la gravetat, les
coreografies…), cadascuna amb un xicotet qüestionari, i projectes que instal·len un programa nou en el robot,
com una alarma o un joc d'endevinar.

<p align="center">
  <img src="docs/images/screenshots/home_projects.png" alt="Pestanya de projectes" width="720">
</p>

### Aconseguir assoliments

28 assoliments que es guanyen jugant, aprovant qüestionaris i cuidant el teu robot. Alguns desbloquegen
moviments i gestos nous del Comandament, i l'Editor de Boques. Un professor pot desactivar-los, o mantindre'ls
sense que bloquegen res.

<p align="center">
  <img src="docs/images/screenshots/achievements.png" alt="Pantalla d'assoliments" width="720">
</p>

### Cuidar el teu robot

Des d'**Ajustos** pots canviar el nom de Zowi, calibrar les seues cames, tornar-li el seu programa original,
canviar l'idioma i buscar actualitzacions de l'app.

<p align="center">
  <img src="docs/images/screenshots/settings.png" alt="Pantalla d'ajustos" width="720">
</p>

### I a més

- **10 idiomes:** castellà, català, valencià, anglés, francés, búlgar, alemany, italià, portugués i rus.
- **Avisos de bateria baixa:** la barra de dalt avisa quan queda poca bateria, i l'app pregunta abans
  d'instal·lar un programa amb poca càrrega.
- **Per a centres educatius:** un administrador pot configurar cada instal·lació (rànquing, assoliments, accés
  a Internet…) sense tocar l'app. Mira [CONFIG_HOWTO.md](docs/project/CONFIG_HOWTO.md) (en anglés).
- **Línia d'ordres:** `zowi_cli` fa el mateix des d'un terminal, per a scripts i per a resoldre problemes.

---

## Instal·lació

Mira [INSTALL.md](INSTALL.md) (en anglés) per a totes les opcions: AppImage, paquets Debian, el repositori apt,
i l'instal·lador o el zip portable de Windows.

## Compilar des del codi font

Compilació multiplataforma amb Qt (nucli en C++ + interfície en QML):

- **Linux**: `./build.sh` (interfície + CLI), o `./build.sh --cli` només per a la CLI.
- **Windows**: obri un **x64 Native Tools Command Prompt for VS 2022** i executa `build.bat`.

Tots els detalls, inclosa la llibreria opcional per als comandaments de videojocs, estan en
[docs/project/BUILD.md](docs/project/BUILD.md).

## Versions

Les versions es publiquen a mà. Mira [docs/project/RELEASE.md](docs/project/RELEASE.md) per a la guia completa:
com generar els paquets de Linux (AppImage + Debian) i de Windows (portable + instal·lador) i publicar la versió
en GitHub.

## Proves

```bash
./run-tests.sh            # compila i passa les proves de caixa blanca i de caixa negra
./run-tests.sh --verbose  # a més mostra el detall de les proves de la CLI
```

Les proves que necessiten un robot de veritat (per Bluetooth o USB) són opcionals; mira
[src/cli/tests/README.md](src/cli/tests/README.md).

## Eina de línia d'ordres

`zowi_cli` oferix el mateix nucli que la interfície, des del terminal:

```bash
zowi_cli scan                 # busca Zowis pròxims
zowi_cli connect B4:9D:0B:32:41:0E   # es connecta i llig nom, appId i bateria
zowi_cli session list         # mostra les dades de sessió guardades
zowi_cli translate -l es_ES -s "Hola mundo"
```

La referència completa està en [docs/project/ZOWI_CLI_HOWTO.md](docs/project/ZOWI_CLI_HOWTO.md).

---

Fet amb Qt i QML (nucli en C++, lògica sense Qt). La interfície fa servir la font
[Noto Sans](https://fonts.google.com/noto) (SIL Open Font License 1.1, mira [fonts/OFL.txt](fonts/OFL.txt)).

Codi obert: les contribucions són benvingudes.

## Privacitat

Zowi Desktop funciona en local: sense comptes, publicitat, analítica ni perfils. Mai demana dades personals.
Només guarda les dades d'emparellament del robot, els ajustos, la teua seqüència de la Cronologia i el
rànquing local (números `Player-NNN` a l'atzar) en fitxers de la teua carpeta d'usuari, a més de registres
tècnics. El rànquing local no es pot esborrar des de l'app: només un administrador pot buidar-lo
(`zowi_cli ranking clear`).

A banda d'això, l'app només fa servir Internet per al **rànquing mundial opcional** i per a **Buscar
actualitzacions** en Ajustos (només pregunta a GitHub o a l'índex de paquets d'EduTicTac quina és l'última
versió). En obrir la pestanya del rànquing mundial es descarrega el top 100 públic. Compartir la teua puntuació
està **desactivat per defecte**: si marques la casella, només s'envien el teu `Player-NNN` i els teus punts,
pots esborrar la teua entrada quan vulgues des de la mateixa finestra, i caduca després de 30 dies sense
millorar. Un administrador pot desactivar el rànquing, o només la seua part en línia, per a tota una
instal·lació (`ranking_enabled`, `ranking_online_allowed`; mira
[docs/project/CONFIG_HOWTO.md](docs/project/CONFIG_HOWTO.md)).

La política completa (en castellà i anglés, **esborrany pendent de revisió**) està en
[docs/project/PRIVACY.md](docs/project/PRIVACY.md).

### Dades personals, en resum

- L'app no demana noms, edats, correus ni cap altra dada personal, i no crea comptes.
- Els identificadors que guarda són tècnics: els números `Player-NNN` a l'atzar del rànquing, i l'adreça
  Bluetooth i el nom del teu robot Zowi, que l'app necessita per a tornar a connectar-s'hi.
- Els registres tècnics, l'eixida de `zowi_cli logs`, l'informe de `zowi_cli doctor` i el zip que crea
  `zowi_cli support-bundle` poden incloure eixa adreça i eixe nom, i els missatges intercanviats amb el robot.
  Revisa'ls abans d'enviar-los a ningú.
- La política explica què es guarda, on i com esborrar-ho (apartat 5); un professor o un administrador també pot
  desactivar el rànquing en línia per a tota una instal·lació.
- La política és un **esborrany**: encara no l'ha revisada l'oficina de protecció de dades, així que no és
  definitiva.

## Documentació del projecte (en anglés)

- [Índex del projecte](docs/project/INDEX.md)
- [Índex de pantalles](docs/project/screens/INDEX.md)
