# Zowi Desktop

**English** · [Español](README.es.md) · [Valencià](README.va.md)

**Zowi Desktop** lets you play with, control and program your **Zowi** robot from a computer, on Linux or
Windows, without a phone or a tablet.

Zowi is a small open-source robot made for education. It walks, dances, makes faces with its LED mouth and
reacts to the world around it. With Zowi Desktop, children (and curious grown-ups) learn the basics of
robotics and programming by playing.

<p align="center">
  <img src="docs/images/screenshots/splash.png" alt="Start screen with the language flags" width="45%">
  <img src="docs/images/screenshots/welcome.png" alt="Welcome screen" width="45%">
</p>

---

## How it works

1. **Install the app** on your computer (see [Installation](#installation)).
2. **Turn Zowi on and connect it**, over Bluetooth or with a USB cable. The first time, a short wizard finds
   your robot and lets you give it a name. After that, the app finds it by itself.
3. **Play and learn.** Drive Zowi, build choreographies, play games and discover projects that teach how the
   robot works.
4. **Collect achievements and points.** Every game adds to your score in the ranking, and trying new things
   unlocks achievements, new moves and new tools.

<p align="center">
  <img src="docs/images/screenshots/wizard.png" alt="Wizard: turn Zowi on" width="32%">
  <img src="docs/images/screenshots/scan.png" alt="Wizard: choose your Zowi" width="32%">
  <img src="docs/images/screenshots/wizard_name.png" alt="Wizard: give your Zowi a name" width="32%">
</p>

The bar at the top always shows how Zowi is doing: connected or not, battery, Bluetooth or USB, its program,
and the player who is collecting points.

📖 The full **[user guide](https://eduardomillan.github.io/ZowiDesktop/)** explains every screen, in the ten
languages of the app.

<p align="center">
  <img src="docs/images/screenshots/home_games.png" alt="Home screen with the games" width="720">
</p>

---

## What you can do

### Drive Zowi

The **Gamepad** walks, turns, jumps and dances, and shows gestures, mouths and sounds. You can use the mouse,
the **keyboard** (arrows or `W A S D`) or a real **game controller** (USB or Bluetooth).

<p align="center">
  <img src="docs/images/screenshots/gamepad.png" alt="Gamepad screen" width="720">
</p>

### Create choreographies

The **Timeline** chains movements, gestures and mouths into a sequence. Choose how many times each step
repeats, press Play and watch Zowi come to life.

<p align="center">
  <img src="docs/images/screenshots/timeline.png" alt="Timeline with five steps" width="720">
</p>

### Play games

**Memory** (repeat the moves Zowi makes) and **Draw the mouths** (copy the mouth Zowi shows before time runs
out). Your best scores go to a local ranking, with an optional world ranking.

<p align="center">
  <img src="docs/images/screenshots/memory.png" alt="Memory game" width="45%">
  <img src="docs/images/screenshots/ranking.png" alt="Ranking window" width="45%">
</p>

### Discover projects

Guided lessons about Zowi (its feet, eyes, mouth, shape, gravity, choreographies…), each with a short quiz,
and projects that install a new program on the robot, like an alarm or a guessing game.

<p align="center">
  <img src="docs/images/screenshots/home_projects.png" alt="Projects tab" width="720">
</p>

### Collect achievements

28 achievements to earn by playing, passing quizzes and looking after your robot. Some of them unlock new
Gamepad moves and gestures, and the Mouths Editor. A teacher can switch them off, or keep them without locking
anything.

<p align="center">
  <img src="docs/images/screenshots/achievements.png" alt="Achievements screen" width="720">
</p>

### Look after your robot

From **Settings** you can rename Zowi, calibrate its legs, restore its original program, change the language
and check for app updates.

<p align="center">
  <img src="docs/images/screenshots/settings.png" alt="Settings screen" width="720">
</p>

### And also

- **10 languages:** Spanish, Catalan, Valencian, English, French, Bulgarian, German, Italian, Portuguese and Russian.
- **Low battery warnings:** the top bar shows when the battery is low, and the app asks before installing a
  program on a low charge.
- **For schools:** an administrator can set up each installation (ranking, achievements, Internet access…)
  without touching the app. See [CONFIG_HOWTO.md](docs/project/CONFIG_HOWTO.md).
- **Command-line companion:** `zowi_cli` does the same from a terminal, for scripts and troubleshooting.

---

## Installation

See [INSTALL.md](INSTALL.md) for every option: AppImage, Debian packages, the apt repository, and the Windows
installer or portable zip.

## Building from source

Cross-platform build with Qt (C++ core + QML GUI):

- **Linux**: `./build.sh` (GUI + CLI), or `./build.sh --cli` for the CLI only.
- **Windows**: open an **x64 Native Tools Command Prompt for VS 2022** and run `build.bat`.

Full build details, including the optional game controller library, live in
[docs/project/BUILD.md](docs/project/BUILD.md).

## Releases

Releases are manual. See [docs/project/RELEASE.md](docs/project/RELEASE.md) for the end-to-end guide on
building the Linux (AppImage + Debian) and Windows (portable + installer) artifacts and publishing the GitHub
Release.

## Testing

```bash
./run-tests.sh            # build + white-box + black-box test suites
./run-tests.sh --verbose  # also print the black-box CLI detail
```

Hardware-dependent tests (real robot over Bluetooth/USB) are opt-in; see
[src/cli/tests/README.md](src/cli/tests/README.md).

## Command-line tool

`zowi_cli` mirrors the GUI's core over the terminal:

```bash
zowi_cli scan                 # look for nearby Zowis
zowi_cli connect B4:9D:0B:32:41:0E   # connect and read name/appId/battery
zowi_cli session list         # inspect saved session data
zowi_cli translate -l es_ES -s "Hola mundo"
```

See [docs/project/ZOWI_CLI_HOWTO.md](docs/project/ZOWI_CLI_HOWTO.md) for the full reference.

---

Built with Qt and QML (C++ core, Qt-free business logic). The interface uses the
[Noto Sans](https://fonts.google.com/noto) font (SIL Open Font License 1.1, see
[fonts/OFL.txt](fonts/OFL.txt)).

Open source — contributions welcome.

## Privacy

Zowi Desktop works locally: no accounts, advertising, analytics or profiling. It never
asks for personal data. It only stores your robot's pairing details, settings, your
Timeline sequence and the local ranking (random `Player-NNN` numbers) in files in your
user folder, plus technical logs. The local ranking cannot be deleted from inside the
app: only an administrator can wipe it (`zowi_cli ranking clear`).

Apart from that, the app uses the Internet only for the **optional world ranking** and
for **Search for updates** in Settings (it only asks GitHub or the EduTicTac package index
for the latest version number). Opening the world ranking tab downloads the public top 100. Sharing your score is **off by default**: if you tick
the box, only your `Player-NNN` and your points are sent, you can delete your entry at
any time from the same window, and it expires after 30 days without improvement. An
administrator can switch the ranking, or just its online part, off for a whole
installation (`ranking_enabled`, `ranking_online_allowed`; see
[docs/project/CONFIG_HOWTO.md](docs/project/CONFIG_HOWTO.md)).

The full policy (in Spanish and English, **draft pending review**) is in
[docs/project/PRIVACY.md](docs/project/PRIVACY.md).

### Personal data, in short

- The app does not ask for names, ages, e-mail addresses or any other personal data, and it creates no accounts.
- The identifiers it keeps are technical: the random `Player-NNN` numbers of the ranking, and the Bluetooth
  address and name of your Zowi robot, which the app needs to reconnect to it.
- The technical logs, the output of `zowi_cli logs`, the report of `zowi_cli doctor` and the zip made by
  `zowi_cli support-bundle` can include that address and name, and the messages exchanged with the robot.
  Look at them before you send them to anyone.
- The policy explains what is stored where and how to delete it (section 5); a teacher or administrator
  can also switch the online ranking off for a whole installation.
- The policy is a **draft**: it has not yet been reviewed by the data-protection office, so it is not final.

## Project documentation

- [Project index](docs/project/INDEX.md)
- [Screens index](docs/project/screens/INDEX.md)
