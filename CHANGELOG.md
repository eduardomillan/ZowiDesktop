# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- **A new user guide, in the ten languages of the app.** The website explains every part of the app step by step,
  with new pictures: the first start, the top bar, the Gamepad with its keyboard and game controller keys, the
  Timeline, the games, the ranking, the projects, the achievements, every Settings option, what to do when something
  goes wrong and a part for teachers. It always uses the same words as the app's buttons. "Learn more" on the welcome
  screen now opens it in German, Italian, Portuguese and Russian too, where it used to show an error page.
- **The project page on GitHub is new, and also in Spanish and Valencian,** with a short "how it works" and new
  pictures of the app.
- **The user guide has a side menu.** Every part of the guide is listed on the left and the part you are reading is
  highlighted; on a phone or a small window the menu opens with a button. Each part ends with a "Back to top" link.
- **Catalan, as a language of its own.** The app now speaks Catalan (Català) and Valencian (Valencià) as two
  separate languages, each with its own flag on the start screen. If you already used the app in Valencian, it stays
  in Valencian, and a computer set to Valencian (like LliureX) starts in Valencian. The user guide is in Catalan too.
- **A language menu in the user guide.** A 🌐 button at the top of every page lists all the languages.
- **The log shows the settings at start.** When the app starts, its log lists what the school's and the user's
  configuration files and the `ZOWI_*` variables set, and the saved session values. Two new settings can turn each list off.
- **Old logs are deleted.** The app and `zowi_cli` keep the last 30 days of logs and delete the older ones when
  they start. A new setting changes how many days are kept, or keeps them all.
- **A setting for how much goes into the log files,** apart from what is shown in the terminal. By default the
  files now leave out the detailed traffic with the robot, so they stay small; it can be turned back on to look
  into a problem.

### Changed
- **The app speaks proper Valencian.** Every Valencian text (buttons, messages, project lessons and quizzes) has been
  reviewed to follow the Valencian standard of the Acadèmia Valenciana de la Llengua, with the same words everywhere.
  The lessons now name the "Preguntes" button as the app shows it.
- **Help opens the user guide in the app's language.** Settings → Help now shows the guide in the language you
  chose in the app, not in the browser's language.

### Fixed
- **Adding a robot by cable no longer says there is "another robot".** While a robot was being set up over
  USB, or if its name had not been saved, the app could ask to swap it for "another robot" that was in fact the same one.
- **Zowi is no longer forgotten after it is switched off and on again.** Right after adding a robot from the search
  list, a Bluetooth reconnection could lose its address, and the app then no longer found it the next time.
- **On Windows, the window no longer freezes again and again when Zowi is switched off while connected over
  Bluetooth.** The app now notices that the robot is gone, stops waiting for it and keeps trying to reconnect in the
  background.
- **Forgetting Zowi only renames the robot when it is connected.** Before, the app tried to reach a switched-off
  robot just to leave it without a name, and could keep trying to connect to the robot it had just forgotten, or
  even connect to it later. Now it stops looking for that robot at once. A robot connected by cable gets the right
  message too ("Zowi has been removed from the app").
- **Fewer repeated messages in the app's log.** While Zowi is off or out of range, the same Bluetooth warning no
  longer fills the log every 3 seconds: it is written once, with how many times it repeated.
- **The app tries less often to find a robot that is switched off.** It waits a little longer after each try, up to
  9 seconds, and goes back to trying quickly once the robot is found again.

## [0.14.1] - 2026-12-16

### Added
- **Four more languages: German, Italian, Portuguese and Russian.** Their flags are on the start screen next to the
  others, so the app now speaks nine languages, the same as the Zowi app for Android. If your computer is set to one
  of them, the app starts in it. The project lessons and quizzes are translated too, but their "Learn more" guide
  opens in English. If you speak one of them and find a mistake, please tell us.
- **Drive Zowi with a game controller.** Plug a game controller (USB or Bluetooth) into the computer and use it on
  the Gamepad screen: the arrows or the left stick walk and turn, the shoulder buttons moonwalk, A jumps, B goes up
  and down, X bends, Y swings and the triggers change the speed. Hold a button to keep moving. A new Settings option,
  "Control with a game controller from any screen", lets it work outside the Gamepad too. A short notice says when a
  controller is plugged in or unplugged, and a controller icon in the top bar shows that one is ready.
- **See what the settings files say, from the top bar.** For teachers and administrators: hold Ctrl and Alt and click
  the computer or person icon of the top bar to see every setting written in the computer's or your own settings
  file, with its value and whether it is being used. It also warns about settings with a name the app does not know,
  which are probably misspelt.
- **The app says when the administration shortcuts are off.** If someone tries the shortcut keys or the quick clicks
  on the robot's address while the computer does not allow them, a short notice says so, and whether the system
  settings decide it or it is the factory setting. The panel that opens when you click the top bar ends with a small
  "Administration" list of what is switched off on this computer, such as your own settings or connecting at
  start-up. It only appears when something is switched off.

### Changed
- **The keyboard icon is now a keyboard.** The top bar icon that shows the keyboard drives Zowi from any screen is
  now a keyboard instead of a game controller, which now means that a real controller is plugged in.
- **The app picks your player number.** When you create a new player in the ranking, you no longer type the number:
  the app gives you a random one. Press the dice button for another one, up to five times in the same session.

## [0.14.0] - 2026-12-12

### Added
- **The battery tells you when it got low.** While the battery is low, hover over its icon in the top bar to see
  the time it dropped below the limit.
- **Only one ZowiDesktop window at a time.** If you open the app again, the window that is already open comes to the
  front and says "ZowiDesktop is already open." The new copy closes. This can be turned off in the configuration
  (`single_instance`).
- **Administration shortcuts with ten quick clicks.** Click the robot's MAC address in the top bar ten times, quickly
  (each click within about a second and a half of the previous one), to open a panel with three switches: lock the
  content with achievements, achievements on or off, and the wait after a failed quiz. They are checkboxes you can
  press with a finger. The panel only opens when the system settings allow shortcuts. Over USB, the same place shows
  the port name instead of an address.

### Changed
- **The low battery warning starts at 20 %.** Before, it started at 50 %. The warning still appears once each time
  the battery drops below the limit, and it still asks before installing firmware.

### Fixed
- **If Zowi disconnects while you calibrate, the calibration stops.** The buttons are locked, a message says what
  happened and you can only go back. Before, you could carry on, and at the end the app celebrated even though
  nothing had been saved. If Zowi comes back by itself, a notice asks you to leave and start again.
- **The "Do you want to quit?" question now appears in the language you chose.** It could stay in the language the
  app started with when you changed it afterwards.
- **If Zowi disconnects during a Timeline sequence, the sequence stops.** A message says what happened. Before, it
  could stay "playing" with no robot.
- **If Zowi disconnects during a round of "Draw the mouths", the game ends.** A short notice says why, and the
  "leave the game?" question closes. Before, the round kept counting time.
- **If Zowi disconnects while a firmware restore waits for your answer about the low battery, the restore ends.**
  Before, the question stayed open.
- **If a firmware install stops once Zowi has been touched, a message says what to do.** It asks you to switch Zowi
  off and on, click its face to connect, and try again. Before, the message disappeared after a few seconds.

## [0.13.4] - 2026-12-09

### Added
- **`zowi_cli achievements lock <id>` locks one achievement again**, without resetting the others (handy for
  trying a locked movement, then opening it again with `unlock`). A running app now notices `lock`, `unlock` and
  `reset` at once, without restarting.
- **Closing the window asks first.** Pressing the window's X button asks whether you want to leave the app, so it
  is not closed by mistake. During a game the usual game warning appears instead.

- **`zowi_cli` from the AppImage.** The AppImage now starts the command line too: `./ZowiDesktop-….AppImage cli
  status`. The first time, it offers to create a shortcut command (`zowi_cli_img`, or the name you choose); `cli-link` asks again.
- **A helper to put the Zowi firmware on an Arduino Nano.** For developers: `scripts/flash_nano.sh` tries the two
  upload speeds that Nano boards use.

### Fixed
- **An installed `zowi_cli` works from any folder.** It carries its own default settings and firmwares, so
  `restore`, `alarm` and `adivinawi` no longer need `-f` outside the project folder, and `doctor` no longer warns
  about missing files.
- **A board just flashed with the Zowi firmware can be used over USB.** Its name is blank until one is saved, and
  `zowi_cli` took that for a different robot and refused to send anything. A blank name no longer blocks it.
- **Notices after pressing a key last their normal time.** After using the keyboard control, notices such as an
  unlocked achievement or a low battery disappeared too fast.
- **A robot name with unusual characters no longer breaks saving.** If the robot sends a name that is not valid
  text, the odd characters are replaced and the app and `zowi_cli` keep working (including `doctor --json`).

### Changed
- **Gentler flapping.** Zowi's flapping ("Aleteo") takes smaller steps (12 instead of 30), so it wobbles less. It is
  the same in the Gamepad, the keyboard, the Timeline and `zowi_cli`.
- **Disconnecting Zowi asks with "Yes" / "Not yet"** instead of "Disconnect" / "Stay connected".
- **Messages stay longer on the screen.** The message bars now last 3.5 seconds everywhere (setting
  `message_duration`). The quick notice of each pressed key keeps its short time, now with its own setting,
  `key_notice_duration`.
- **When the first connection fails, the message tells what to check.** Over Bluetooth it says to turn Zowi on and
  bring it closer; over USB, to turn it on and check the cable. The message also appears in the bar at the bottom.

## [0.13.3] - 2026-12-08

### Added
- **`zowi_cli shell` remembers the commands of the session.** The up and down arrows bring back the commands you
  typed before, like in a terminal. `Ctrl-U` clears the line and `Ctrl-D` closes the shell. Not on Windows yet.
- **`zowi_cli config sources` shows where each setting comes from:** the system file, the environment, the user
  file or the built-in default. It also lists the settings that a switched-off source tries to set, which have no effect.
- **`zowi_cli logs` reads the recent messages of the command line and of the app,** merged by time. You can show
  the last lines, only the warnings and errors, or another day. The command line now keeps its own daily log too.
- **`zowi_cli doctor` checks the program's setup.** It looks at Bluetooth, the USB ports, the settings, the saved
  data and the registered robot, and tells you what to fix. It only reads and never changes anything; its exit code
  says whether everything is fine, there are warnings or something fails. `--json` prints the same for scripts.
- **`zowi_cli status` says where the connection stands.** Three new lines below the usual ones: the transport the robot
  was registered with, the situation (as the app names it), and how long ago the last data from the robot came.
- **`zowi_cli connect --scan` connects without typing the address.** It scans first and lists the robots it finds;
  it connects to the first one, or to the one you pick with `-n 2`, `-n 3`...
- **`zowi_cli version --check` tells you whether a newer version exists.** It asks the same server as the app's
  Settings, and only when you run it. `zowi_cli doctor --network` also checks that the update servers answer.
- **`zowi_cli support-bundle` makes one zip file for support.** It holds the doctor report, the settings and the
  last seven days of logs. Nothing is sent by itself: you send the file.

### Changed
- **The robot connection is now shared with the Android app.** The way the app finds, connects to and updates
  Zowi moved to the common part of the program, so the desktop and Android apps behave the same. Nothing changes
  in how you use it.
- **The "Learn more" button of the welcome screen shows a globe** (🌐), easier to spot than the old ℹ️, and its text is as big as the Start button's; it opens the project website.
- **New pictures for the Jump and Ascending turn buttons** of the Gamepad, drawn in the same style as the other buttons.

## [0.13.2] - 2026-12-07

### Added
- **A "Quit" option in Settings,** under Help, that closes the app after asking.

### Fixed
- **The Windows version builds again** (a test used a letter that the Windows compiler did not understand).

## [0.13.1] - 2026-12-07

### Added
- **Zowi asks before you lose a game.** If a Memory or Draw-the-mouths game is running and you press Back
  or close the app, a message asks whether you really want to leave and tells you that the round's points
  would be lost.
- **A friendly reminder when there is no robot.** In Memory and Draw-the-mouths, pressing Play or the game
  controls without a connected robot shows a message asking you to connect Zowi first.

- **Two keyboard shortcuts for the achievements.** `Ctrl+Shift+L` makes the achievements lock (or stop locking)
  the gamepad movements, the Mouths Editor and the projects, and `Ctrl+Shift+A` turns the achievements on or off. Each one
  shows a message at the bottom of the window (blue with yellow letters in the Classic theme). They last until
  the app is closed. They are off by default: a system administrator turns them on with the new
  `achievements_allow_shortcuts` setting (only in the system file).
- **The Gamepad can be opened without a robot.** You can look at it, but pressing a movement, gesture, mouth,
  sound or speed button shows a message asking you to connect Zowi first.

- **Help texts on the buttons.** When the mouse rests on a button, a small text says what it does: every Gamepad
  button, the help and ranking buttons of the games, the Home corner buttons and the Back arrow. An installation
  can turn them all off with the new `tooltips_enabled` setting (on by default). The game and project tiles of
  the Home screen and the Settings button have them too; a locked tile or one that needs the robot says why.
  Buttons with a written label (Play, Continue, Install…) have none.

- **The player in the top bar opens the ranking.** Clicking the player and score chip in the status bar shows
  the ranking from any screen, except in the middle of a game round.

- **Drive Zowi with the keyboard in the Gamepad.** Arrows or `W A S D` walk, `Q` and `E` turn, `+` and `-` change
  the speed, and the action letters do the rest, with the same keys as the `zowi_cli control` command. Holding a key
  repeats the movement. It follows the same rules as the buttons: without a robot it asks you to connect Zowi, and
  the locked movements stay locked. The button of the key you hold lights up, the speed button bumps when you change
  the speed, and the locked movements now show a see-through padlock over their button.

- **A new "Reset Zowi" option in Settings.** It sits right under "Forget Zowi", works only while a robot is connected
  that is not already in factory state, and it asks first. Zowi goes back to its factory state, the app disconnects from it, and it is born again the next time you
  turn it on. A message explains the steps: Zowi is
  about to be born (it stays still) and the next time you connect you must give it a name.

### Changed
- **Memory and Draw-the-mouths can be opened without a robot, but only played with one.** Each game now has
  two states, "playing" and "not playing": until you press Play, the move buttons and the drawing grid stay
  switched off. Without a robot you can look at the game, but Play does not start it.
- **Forgetting Zowi leaves it without a name.** If the robot is connected when you forget it, it loses its name
  instead of going back to "Zowi". The rename screen shows "Zowi" as the suggested name and tells you whether the
  robot has no name or is as it left the factory.
- **Projects open one after another.** Each project unlocks when you pass the quiz of the previous one; the
  locked ones show a padlock and tell you which quiz comes first. It follows the achievements lock
  (`Ctrl+Shift+L`) and an installation can turn it off with the new `projects_progressive_unlock` setting.
- **Padlocks on locked buttons.** The locked Gamepad actions, the Mouths Editor and the locked projects are dimmed
  and show a padlock emoticon over them. The Mouths Editor tile had none.
- **The Timeline movement picker locks the same movements as the Gamepad,** and the keyboard keys for the tiptoe
  swing and the ascending turn wait for their achievements too.
- **The Zowi face in the status bar is now the connect button.** It shrinks when pressed and connects, reconnects or
  (after asking) disconnects the robot. The old Connect / Disconnect button was removed, as the face already shows the state.
- **Confirmation dialogs are bigger and rounder**, the same size as the one for deleting achievements.
- **How faded the controls look without a robot can be changed** with the new `disabled_opacity` setting
  (65 % by default).
- **Emoticons on the buttons.** The text buttons of the app show an emoticon in front (`▶️ Continuar`, `✖️ Cerrar`,
  `🗑️ Borrar`…) so they are easier to recognise. Buttons that are only a picture are not touched. The new
  `button_emojis` setting (on by default) turns them off.
- **Project screens are better laid out.** The buttons now sit right under the text (instead of at the bottom of
  the window) when the text is short, the picture grows with the window and the buttons narrow down in small
  windows.
- **The app notices changes made by `zowi_cli`.** It watches its session file, so `zowi_cli projects unblock`,
  `quiz-wait`, `achievements layer` and `achievements locking` take effect in a running app without restarting it,
  and the app no longer overwrites what the command wrote.
- **Lift the quiz waiting time.** New command `zowi_cli projects unblock [id|all]` clears the wait after a failed
  quiz, and `zowi_cli projects quiz-wait on|off` turns the waiting on or off for good (the new `projects_quiz_wait` setting
  is the default for everyone).
  `zowi_cli achievements layer on|off` and `zowi_cli achievements locking on|off` do the same for the achievements
  and their locks. In the app, the keyboard switch `Ctrl+Shift+Q` (only when the administrator allows the shortcuts) turns the
  quiz waiting time off and on again.
- **A 🔌 icon in the status bar while "Connect at start-up" is on.** It disappears when the option is off.
- **`Z` makes Zowi jitter** in the Gamepad and in `zowi_cli control`.
- **Control Zowi with the keyboard from other screens.** A new Settings option, "Control with the keyboard from any
  screen", lets the arrow keys, `W A S D`, `Q E` and the other Gamepad keys move the robot on Home, Settings, Sounds,
  Mouths and Gestures too. It is off by default (`keyboard_global_control`), and it stays quiet in text fields,
  dialogs, games, projects and the setup wizard. While it is on, a 🎮 icon shows in the status bar. Each key pressed (also on the Gamepad) shows a short notice
  with what Zowi is doing, in orange letters on white (`color_text_key_notice`, `color_bg_key_notice`), and the button of that key appears
  big in the middle of the window, looks pressed and fades away (`keyboard_effect_size`, half of the window by
  default, and `keyboard_effect_opacity` for its transparency). The jump, tiptoe swing and ascending turn keys have new
  button pictures too.
- **Bigger flags on the start screen,** that grow and shrink with the window; the new `splash_flag_size` setting changes their size.
- **New start screen.** One big Continue button, Quit as a small link under it, and the languages as a row of round
  flags at the bottom (the name appears when you point at one). The robot and its animations are the same.
- **Mouths, Gestures and Sounds are laid out like the projects.** The icons are centred, grow and shrink with the
  window and always fit on the screen, with the last row centred.
- **Gestures also unlock with achievements.** Nine of the Gamepad gestures (and the Timeline picker) stay locked,
  dimmed with a padlock, until you earn their achievement, as in the original Zowi app.
- **Mouths, Gestures and Sounds can be opened without a robot.** From the Gamepad their buttons always work; inside,
  the icons are dimmed (with the "not allowed" cursor) until a robot is connected, and light up as soon as it is.
  The movement and action panels of the Gamepad stay dimmed without a robot.
- **Buttons that need the robot look the same without it.** In the Gamepad (the panels), the Settings options that need a
  robot and the install button of a project are dimmed to 40 % like the Mouths Editor tile (the Settings rows also show the "not allowed" cursor).
- **All buttons react when pressed.** While you press a button or tile it shrinks a little and gets a soft shade
  (the Home tiles, the sounds and every button of the app). How much it shrinks and how dark the shade is can be
  changed with the new `press_effect_scale` and `press_effect_shade` settings.
- **Locked buttons show the "not allowed" cursor** when the mouse rests on them, like the locked Mouths Editor.
- **The projects appear in the order they unlock.** The Home screen follows the same order as the unlock order.
- **A robot emoticon after resetting Zowi.** The top bar shows a small robot icon until Zowi is switched on
  again or gets a new name.
- **Deleting the achievements also removes the stars of the projects.** The projects start again: only the first one
  is open and their quizzes have to be passed again. The message says so.
- **Zowi's name is checked on every connection.** If another app or program renamed the robot, the app picks up the
  new name.
- **Robots without a name.** If Zowi has no name, the top bar shows "Unknown"; a moment later the app calls it
  "Zowi" and opens the rename screen so you can choose a name.
- **Clearer messages for everyone.** Many texts (restoring or installing a program, forgetting Zowi,
  calibration, updates, the timeline, the robot name hint and more) now use shorter, friendlier words and
  avoid technical terms, in all languages.
- **Memory and Draw-the-mouths have a better layout.** The Play button and the progress bar sit higher and the bottom strip is kept
  free for messages.

### Fixed
- **Zowi kept walking if you left the Gamepad or lost the keyboard focus while holding a key.** Now it stops.
- **The action keys of `zowi_cli control` did nothing on Windows.** Only the movement keys worked there; now the
  jump, swing, flapping and the other action keys work the same as on Linux.
- **Restoring the window now returns it to its start-up size.** After maximizing (or double-clicking the title
  bar), restoring goes back to the size and place the app had when it opened.
- **Leaving Memory in the middle of a game left Zowi moving and the game stuck.** Now the game ends, and
  Zowi stops, when you leave the screen, when the connection is lost or when the robot stops answering.

## [0.13.0] - 2026-12-05

### Added
- **The app no longer connects to the robot by itself at start-up.** After the start screen it shows the
  registered Zowi (name, connection and last known battery) or says that no Zowi is registered, and you
  press **Connect** in the status bar when you want. In Settings, the new option **Connect to the robot at
  start-up** brings back the old behaviour. A system administrator can fix this choice for every user
  with the new `startup_connect` setting.
- **A Disconnect button in the status bar.** While the robot is connected, the same button shows **Disconnect**;
  after pressing it the app waits until you press **Connect** again.

### Changed
- **The setting that holds the address opened by the Help option in Settings is now called `help_url`** (it was
  `hospital_url`). If you had set it in your own configuration file, rename it.

## [0.12.0] - 2026-12-04

### Added
- **The Zowi on the start screen has nine new animations.** It now nods, shakes its head, hops, blinks, tilts
  its head curiously, squashes like an accordion, turns around to show its back, leaps while spinning and
  waddles like a penguin, in addition to the six it already had.
- **The Zowi on the start screen shows when it is ready again.** After an animation, clicking it does
  nothing for a few seconds and the mouse pointer becomes an arrow; when it can be clicked again the
  robot gives a little pop with a soft glow behind it.
- **Ten new achievements.** Five are about the robot: "Hello, Zowi!" (connect for the first time),
  "A new name" (rename Zowi and see it confirmed), "With and without a cable" (connect over USB
  and over Bluetooth), "A new brain" (install a project firmware) and "DJ Zowi" (play 10 different
  sounds). Five are about games and projects: "Top of the class" (pass every project quiz),
  "Mouth artist" (send 10 different mouths), "Choreographer" (play a Timeline sequence with a
  movement, an animation and a mouth), "Elephant memory" (20 points in Memory) and "On the
  podium" (reach the top 3 of the world ranking). There are now 28 in total, and none of the new
  ones locks anything.
- **Color themes.** In Settings there is a new **Theme** option with six themes: Classic (the usual colors),
  Dark, High contrast (for people who need more contrast), and Orange, Blue and Brown. The change is instant and the app remembers it.
- **Every color of the app can be changed in the configuration.** There are now 48 color settings
  (for example the text on buttons, the dialog background or the colors of the Timeline chips), and an
  installation can change any of them. A few almost identical greys and reds were merged into one, so some
  texts (locked achievements, disabled options) look a little different, and the confetti no longer
  has purple.
- **The numbers needed to earn each achievement can be changed.** For example how many days of use,
  how many different mouths or sounds, or the points in Memory. They are listed in the configuration file.

## [0.11.3] - 2026-12-04

### Added
- **The status bar shows the current player and their score.** For example "Player-971" with 175 points.
  It can be hidden with the `status_bar_show_player` setting.
- **A new achievement for calibrating Zowi for the first time.** "Balancing act" unlocks
  when you finish a calibration.
- **A celebration when the calibration is finished.** Zowi does a happy animation, the robot
  plays a happy gesture, confetti falls and a short message explains it. After 5 seconds (or
  a tap) you go back to where you were.

### Changed
- **"Classical ballet" is no longer open from the start.** You earn it by playing a Timeline
  sequence with at least 3 different movements all the way through.
- **Calibration trims go from -30 to +30.** A larger value pushed the legs against their stops.
- **Calibration now starts from zero.** When you continue, the robot goes to its neutral
  position and its saved adjustments are set to 0, so what you see while adjusting is what
  gets saved. Leaving without saving parks the robot.

### Fixed
- **Plugging in a different robot by USB is now clearly reported.** A message on any screen asks
  whether to keep your registered robot or set up the one that is plugged in, the status bar says
  "Other robot on USB", and `zowi_cli` refuses to send commands to the wrong robot.
- **Calibration left the legs crooked after saving.** The robot now settles in the
  calibrated position once the adjustments are saved.

## [0.11.2] - 2026-12-03

### Changed
- **"Hospital" is now "Help" in Settings.** It still opens the same page.
- **Window titles are shorter.** The word "Screen" no longer appears in the window title.

### Fixed
- **Timeline sequences that end with a movement now count.** The robot stops at the end,
  and the score and the ranking are recorded, as already happened when the sequence ended
  with an animation or a mouth.

## [0.11.1] - 2026-12-02

### Added
- **Settings can check for a new version of the app.** "Search for updates" in Settings
  tells you whether a newer stable version is available and how to get it. It only checks
  and explains; it never installs anything. If the check cannot be made, the window says so.

## [0.11.0] - 2026-12-02

### Added
- **Choose how to connect Zowi.** When Bluetooth and USB are both available,
  the setup assistant lets you choose which connection to use.
- **Zowi can be renamed to the start-up names `#` and `$`.** `#` makes the robot do its longer
  "not baptized" greeting every time it starts; `$` is the factory name (the robot only
  "is born" on its next start). They work only as the whole name, in the rename screen and in
  `zowi_cli rename`. The rename screen asks for confirmation before using `$`, and now shows under the
  name box what a name must look like, with examples such as Zowi or Rebecowi.

### Changed
- **A clearer Bluetooth search.** The new search screen shows each robot's name
  and the last three bytes of its MAC address, also shown when confirming the choice.
- **Starting setup clears the previous robot's details and disconnects it.** Other
  settings are kept.
- **World ranking updates appear sooner.** Older app versions need updating to
  see the current ranking.
- **Robot names no longer accept accents or ñ.** Only the letters A to Z are allowed (up to 10),
  in the rename screen and in `zowi_cli rename`; the rename screen says so under the name box.
  A name the robot already has with an accent is not touched.

### Fixed
- **Sharing your first score now updates the world ranking reliably.** The app also
  explains when there is no score to share, and the ranking window can be scrolled
  on smaller screens.

## [0.10.5] - 2026-11-30

### Added
- **The status bar shows which configuration files are in use.** A computer emoticon
  appears when there is a system configuration file and a person emoticon when there is a
  user one (dimmed when the system does not allow user files); hover it for a short explanation.
- **Zowi moves on the start screen.** A second after opening the app, the Zowi
  picture does a short random move (jump, sway, heartbeat, spin, dance or surprise).
  Click it to see another one; clicks are ignored for a few seconds after each move.
  Timings can be changed, or the moves turned off, in the configuration file.
- **Achievements.** There are now 17 achievements to collect: movements, animations
  and one game. You earn them by using the app on a second day, trying the gamepad
  and the timeline, passing a project quiz, playing a long timeline, or doing well in
  the Memory and Draw-the-mouths games. When you earn one, a window shows its badge
  and the connected Zowi celebrates. The new Achievements button on the home screen
  opens the collection, with how to get the ones you still miss. Some achievements
  also open things: five gamepad movements and the Mouths Editor stay locked until you
  earn theirs. "Delete achievements" in Settings starts again from zero (the ranking
  is not touched), and `zowi_cli achievements` lets an administrator list, unlock or
  reset them.
- **Achievements can be switched off.** An administrator can turn the whole layer off
  (nothing is shown, saved or locked), or keep it but stop it from locking anything,
  and also hide the notice or Zowi's celebration, with the new `achievements_*`
  settings. The configuration guide lists them.
- **Ranking button on the home screen.** The ranking is now one tap away from the
  start screen, joined to the Achievements button, without having to open a game
  first. It is hidden when the ranking is switched off.
- **Change the language from Settings.** A new "Language" option in Settings takes
  you back to the start screen, where you pick another language and continue as
  usual. Your registered Zowi and your settings stay as they are.
- **Low battery warnings.** When Zowi's battery drops below the safe level (50% by
  default) the status bar now says "Low battery!" and a notice appears once, so you
  know to charge it before it stops. The notice comes back only after the battery has
  recovered and dropped again. The level can be changed in the configuration
  (`low_battery_threshold`), and the confirmation shown before installing firmware
  now mentions the real level instead of always saying 50%. The command-line tool
  (`zowi_cli`) uses the same level.

### Changed
- **Restoring the original firmware now asks first.** A confirmation says that the robot's
  current firmware will be replaced by the original one, and, if the battery is low, warns about
  it in the same window, so you confirm only once. Installing the Alarm or Adivinawi
  firmware from a project asks the same way, and the warning buttons now say "Continue" and
  "Cancel" instead of "Yes" and "No".
- **Forgetting a Zowi now asks first.** A confirmation explains that the robot will be removed
  from the app and, if it can be reached, get its factory name back. Cancel leaves everything as it was.
- **Unused connection setting removed.** The `transport_timeout` setting is gone from the
  configuration: nothing used it any more since the connection type stopped being chosen by hand.
- **The project star can only be switched on by passing the quiz.** Until then it is
  greyed out, and a tip says you need to complete the project quiz. Once it is on,
  pressing it asks for confirmation before it clears the project's completed status.
  Buttons now show a pointing hand when you hover over them.
- **New status bar.** The bar at the top of the screens now shows, centred, Zowi's
  face as in the original app: smiling when connected, sad when disconnected, red when
  the battery is low, orange when the robot has been reprogrammed, and a green outline
  in demo mode. Next to it you see the robot's name and its state in words, and right
  after them small labels with the battery (green, or red when low), the connection (BT or
  USB), the firmware and the address of the robot. If the window gets narrow, the
  labels disappear from the right until only the face, the name and the state are
  left. Click the bar to see all the details, and to reconnect when there is no room
  for the button. An administrator can change the height of the bar with the new
  `status_bar_height` setting (64 by default).
- **New start screen.** The first screen now looks like the welcome screen: Zowi,
  bigger than before, with the title, a smaller Continue button and everything
  grouped in the middle of the window. The language is chosen with a row of buttons,
  each with its flag, always visible instead of a drop-down list.
- **Project texts are narrower.** The explanation of each project now uses 85% of the
  window width, centred, so the lines are shorter and easier to read.
- **Robot names are limited to 10 characters.** That is all the robot can store (a
  letter with an accent counts as two). `zowi_cli rename` and the pairing screen now
  stop you before sending a longer name, instead of risking a garbled one.

### Fixed
- **The Adivinawi project no longer talks about the alarm.** Its install button and the
  messages while the firmware is loading now say Adivinawi instead of alarm, in every language.
- **Renaming a new Zowi no longer fails the first time.** The robot was renamed, but
  the app sometimes missed its confirmation and showed an error after waiting; trying
  again then "worked" only because the name was already there. The app now recognises
  the confirmation reliably and also notices when the robot reports the new name.
  If the robot was busy and ignored the order, the app now sends it again once on its
  own. Forgetting a Zowi had the same problem with the confirmation and is fixed too.
- **No more waiting on the rename screen.** The name field was locked for 3 seconds
  every time the screen opened; it now unlocks as soon as the robot has answered.
- **Changing the language no longer blinks the window.** Picking a language on the
  start screen used to close and reopen the whole window; now the texts change in
  place.
- **Timeline remembers your sequence.** The sequence you built was saved when you
  left the screen but never came back; now it is restored the next time you open
  Timeline.

## [0.10.0] - 2026-11-27

### Added
- **The ranking can be turned off per installation.** An administrator can switch the
  ranking off (nothing is shown or saved) with a settings file, without reinstalling.
  The same file can allow users to change other settings. The new configuration guide
  in the documentation lists every setting.
- **World ranking (optional, not active yet).** The ranking window gets a "World" tab
  with the best 100 players. If you choose to, you can share your score there: only
  your player number and your points are sent, the box is off by default, and you can
  delete your entry at any time. If your number is already in use you can pick a new
  one without losing your points. Installations can switch it off completely.

### Changed
- **Projects are spread evenly across the window.** The project icons on the home
  screen now fill the whole width, like the games, with about the same distance between
  them as before.
- **Smaller app.** Pictures that the app never shows (screenshots and photos of the
  original app and robot, kept only as reference) are no longer packed inside it, so
  the program is about 17 MB smaller and quicker to download and install.

### Fixed
- **The language list shows every language correctly.** On LliureX 25 only the
  selected language was visible when the list was opened, and Valencià, Français and
  Български could appear as blank boxes. The list now shows all languages, and the app
  carries its own font so all texts look the same everywhere.
- **The app opens right away on computers without Bluetooth.** With a registered Zowi
  and no Bluetooth available, the window could take about 25 seconds to appear.

## [0.9.6] - 2026-10-02

### Added
- **One ranking for all the games.** Memory (Zowi says), Draw the mouths and Timeline
  now add your best score to a single shared total. You play as a player called
  "Player-123" (a number from 100 to 999 that the app suggests, or that you can
  choose; no names are used). Several people can share the same computer: create new
  players and switch between them from the ranking window (the trophy button). Each
  game's "How to play" window now tells you how to earn points.
- **Points for Timeline.** A sequence that Zowi plays all the way to the end earns
  points: movements are worth the most, then gestures, then mouths, and mixing
  different kinds gives a bonus. It needs at least 5 items; if it has fewer, you are
  told that it does not count for the ranking.
- **Speed button for mouths in Timeline.** Mouth tiles can now be set to Slow,
  Medium or Fast, which changes how long the mouth stays on Zowi.
- **Repetitions from 1 to 5.** Movements and gestures in Timeline can now be repeated
  1, 2, 3, 4 or 5 times (before: 1, 5 or 10), with new button pictures.
- **Privacy policy (draft).** A first version, in Spanish and English, explains what
  the app stores on your computer (nothing leaves it) and how to delete it. See
  `docs/project/PRIVACY.md`.

### Changed
- **The start screen adapts to the window size.** The logo, texts and buttons grow or
  shrink with the window, nothing overlaps when the window is small, the language list
  opens upwards, and pressing Enter continues. The window now has a minimum size and
  also looks right on Wayland desktops such as LliureX.
- **"How to play" windows are easier to read.** The ranking explanation is a separate
  paragraph and the most important words are in bold.
- **The ranking window is bigger.** It takes about 40% of the program window and
  grows to fit the players.
- **The ranking can only be cleared by an administrator,** with the command-line tool
  (`zowi_cli ranking`); there is no button to delete it inside the app.

### Fixed
- **Timeline plays gestures and mouths correctly.** They now run one after another,
  waiting for Zowi to finish each one, and the sequence stops at the end instead of
  staying on "Play".
- **Repetitions are respected in Timeline,** and a sequence no longer gets stuck on
  "Play" because of repeated confirmations from Zowi.
- **Reordering tiles in Timeline.** The tile you drag stays on top of the others and
  follows the mouse pointer.
- **Two mouths showed the wrong picture in Timeline** (the happy closed mouth and the
  reversed diagonal one). They now show the right one.

## [0.9.5] - 2026-09-27

### Added
- **Direction control for Bend, Shake Leg, and Flapping in Timeline.** The timeline editor now lets you choose the direction (Forward/Backward for Bend, Left/Right for Shake Leg and Flapping) for each movement chip, just like Crusaito. Icons update automatically to match the movement type.

### Fixed
- **Timeline outline now stays with repeated movements.** When a movement has multiple repetitions (e.g., Walk Forward ×3), the highlight border now correctly stays on that chip for all its repetitions instead of jumping ahead. Outline advances only when the next movement begins.
- **Crusaito direction mapping corrected.** Crusaito now uses Forward/Backward labels instead of Left/Right, matching its actual movement semantics and aligning with the CLI.
- **Timeline tiles fade when playing.** Tiles dim to 50% opacity while playback is active, making it clear that controls are disabled during sequence execution. Opacity smoothly animates when toggling play/stop.

## [0.9.4] - 2026-09-26

### Added
- **Timeline editor playback & visual polish.** The timeline editor now features
  real playback with full visual feedback: animated border highlight on each
  playing command, smooth button fade-in/out on state changes, and automatic
  Stop button icon swap (Play ↔ Stop) so users can stop playback mid-sequence.
- **Help dialog auto-open.** Timeline screen (and Memory game) now auto-show their
  help dialogs on first visit, with configurable behavior (`timeline_help`,
  `memory_help`) to always show, show once, or never display the help.
- **Clear Timeline confirmation.** Accidentally wiping the timeline now prompts
  a confirmation dialog before deletion.
- **Clearer feedback when Play is disabled.** Hovering over the Play button now
  shows why it's unavailable: "Connect your Zowi to play" or "Add a command to
  the timeline", helping users understand what's blocking playback.
- **Smoother list animations.** Adding, removing or reordering chips in the
  timeline now includes smooth fade-in/out and repositioning transitions.

### Changed
- **Config key renamed for clarity.** `zowi_dice_help` is now `memory_help` in
  `config.json` (the Memory/"Zowi says" game).
- **Mouth LEDs now yellow.** The Paintbrush and Mouth Editor games now use yellow
  LEDs when drawing, for better visual contrast and clearer feedback.
- **Empty state is more prominent.** The "no commands yet" state now shows a
  larger icon (80×80) aligned with the add buttons, making it more discoverable.

### Fixed
- **Timeline editor i18n gaps filled.** Added missing translations
  (`clear_timeline`, `close`, and new button labels) to all 5 supported locales
  (Spanish, English, French, Catalan, Bulgarian).

## [0.9.3] - 2026-09-23

### Added
- **"1, 2, 3 ¡Acción!" sequence editor — GUI phase (`timeline`).** Game 01 of
  the *Games* milestone: a new timeline game in which the player drafts a
  multi-step routine from movements, animations and mouths and then plays it
  back on Zowi. This phase ships the full editor UI mirroring ZowiAppReborn's
  `TimelineActivity`:
  - New `GameTimelineScreen` with the sequence list: per-item repetitions and
    duration edits, drag-to-reorder via a left handle and per-row delete, plus
    an empty state and Play/Stop controls (Play gated by the connection).
  - New `MovementSelector` grid of the 13 movements; "Add animation" and "Add
    mouth" reuse the shared gesture/mouth pickers, which now emit
    `gestureSelected` / `mouthSelected` selection signals.
  - The Home *Cronología* tile is enabled and navigates to the screen (editing
    is ungated; the achievement gating and connection-gated playback arrive
    with the backend phase, which also brings `MovementSequencer` wiring,
    `timeline_sequence` persistence and the `anxious` achievement).
  - Full i18n support in the 5 locales for `GameTimelineScreen.qml` and
    `MovementSelector.qml`, and the new QML files registered in `views.qrc`.

## [0.9.2] - 2026-09-22

### Added
- **"Pintabocas" draw-the-mouths game.** A new minigame in which Zowi shows a
  random mouth and the player must draw it on the shared 6×5 LED grid before
  the countdown expires, with live draw comparison, a progressive 5-band
  difficulty pool (no consecutive repeats), a configurable on-screen target
  miniature, level/countdown bar and score strip, Play/Help/Ranking controls
  and standard dialogs, a Home tile for the game, the last score remembered
  between sessions, and full support for all 5 languages.

### Changed
- **Better help for the Windows build command.** `build.bat -h` / `--help`
  now prints a complete summary of what the command does, its options and
  examples.

### Fixed
- **Windows builds now produce an app you can run straight away.** After a
  successful build, everything the app needs to launch (supporting libraries
  and its interface files) is automatically placed next to the executable.
  Previously this step could fail silently, leaving the app without its
  dependencies; any problem is now reported clearly and stops the build.
- **More honest build messages.** The build only says it is downloading extra
  libraries when it actually is; when a previously downloaded copy is reused,
  it now says so instead of claiming to download on every build.

## [0.9.1] - 2026-09-22

> **Prerelease.** `VERSION` is `0.9.1`; this release is published as a GitHub
> *pre-release* (`--prerelease` — never combined with `--with-apt`, the signed
> apt repo is the stable channel). Tag: `v0.9.1`.

### Added
- **"Zowi dice" memory game.** A new minigame in which Zowi plays a growing
  random sequence of four moves (walk, bend, jump, moonwalker) and the player
  must repeat it from memory. Includes a dedicated screen with the move grid,
  score and progress bar, Play/Help/Ranking controls and standard dialogs, a
  Home tile for the game, your best score remembered between sessions, and
  full support for all 5 languages. This starts the *Games* milestone.
- **Gameplay and presentation refinements.** A full-screen "watch Zowi" replay
  with an animated robot before each round, a progress indicator that also
  shows during the player's turn (with an "X of Y" step readout), an angry Zowi
  animation when the game is lost, an automatic help dialog on first play, and
  a UI polish pass: the move grid sits in a rounded card with a more prominent
  Play button, and both dialogs are centred with rounded corners and accent
  borders.

### Changed
- **The game no longer starts by itself.** The screen opens in an idle state
  with a prominent Play button; the player decides when to start or can go
  back.
- **Play button and progress bar now always appear** — several controls were
  previously invisible.
- **Help dialog behaviour is configurable:** it can open on every entry or only
  the first time; closing it never starts the game.
- **Layout improvements.** The footer now sits below the board (it no longer
  overlaps the action buttons) and keeps only the progress bar and a single
  Play button; the score moved into its own strip between the board and the
  footer and can no longer be covered by the grid at any window size. "How to
  play" and Ranking became icon buttons in the top-right corner (Ranking first,
  Help right next to it).
- **Help and game-over dialogs redesigned** with custom content, rounded
  corners and no default header/footer. The game-over dialog shows the final
  score, a "new best" message, and clear buttons: "Close" and "Try again".
  Both dialogs now size themselves to their content and centre correctly — a
  long-standing centring issue is fixed for good.
- **The game's moves match the original Android version exactly**, verified
  against it — walking forward is indeed one of the four random moves of the
  original game.

## [0.8.2] - 2026-09-10

### Added
- **Bitbloq I: Hello World project (`helloworld`):** New Discover lesson
  ("Bitbloq I: Hello World") with localized page/quiz/strings in the 5 locales
  (Quiz data ported from ZowiAppReborn's `07_project_helloworld.json`),
  registered in `projects/index.json` + `projects.qrc`, the Home tile enabled
  and a new `test_load_helloworld_project` core test. It has no bundled
  firmware (`achievement_id: super_happy`).
- **Bitbloq II: Sensors project (`bitbloq2`):** New Discover lesson
  ("Bitbloq II: Sensores") with localized page/quiz/strings in the 5 locales
  (Quiz data ported from ZowiAppReborn's `08_project_bitbloq2.json`),
  registered in `projects/index.json` + `projects.qrc`, the Home tile enabled
  and a new `test_load_bitbloq2_project` core test. It has no bundled firmware
  (`achievement_id: tip_toe`). Both Bitbloq pages follow the same fragment-HTML
  layout as the other project lessons.
- **The mouth project (`mouth`):** New Discover lesson ("La boca") explaining
  Zowi's 5×6 LED mouth matrix and how mouth patterns work, with localized
  page/quiz/strings in the 5 locales, registered in `projects/index.json` +
  `projects.qrc`, placed right after "Los ojos de Zowi" in the Home tiles and
  a new `test_load_mouth_project` core test. It uses the `smile_button.png`
  Home icon and the `mouth_arrow.png` detail image (registered in
  `images.qrc`), `achievement_id: mouth`, a new achievement id to be wired up
  later.
- **Mouth project action → Mouth Editor:** the `mouth` project now ships with
  `action_target: "mouth_editor"` and a localized `action_label` ("Editor" /
  "Éditeur" / "Редактор") in its per-project strings, so its ProjectScreen
  action button pops back to Home and opens the `MouthEditorScreen`
  (`main.qml` gained the `"mouth_editor"` routing branch). The
  `test_load_mouth_project` fixture reflects the new fields.

### Changed
- **Home tile labels shortened** (mirroring the earlier `robot_form`
  shortening) in the 5 locales: `robot_eyes` → "Los ojos" / "The eyes" /
  "Les yeux" / "Els ulls" / "Очите"; `robot_feet` → "Las patas" / "The feet" /
  "Les pattes" / "Les potes" / "Краката"; and `choreography` →
  "Coreografía" / "Choreography" / "Chorégraphie" / "Coreografia" /
  "Хореография".

## [0.8.1] - 2026-09-09

### Added
- **Adivinawi project (`adivinawi`):** New Discover lesson ("Adivinawi" / "Guess with Zowi") with localized page/quiz/strings in the 5 locales, registered in `projects/index.json` + `projects.qrc`, and the Home tile enabled. It references `ZOWI_Adivinawi_v2.hex`, enabling firmware flashing right from its `ProjectScreen`. This advances the M9 *Advanced projects* milestone.

### Changed
- **Firmware Installer Refactoring:** Created a unified, thread-safe `FirmwareInstaller` helper class in `src/firmware/` shared between GUI and CLI, eliminating duplicate/global upload buffers, mutexes, and mode variables.
- **CLI USB Firmware Flashing:** Added explicit `pulseReset()` after opening the serial port and bumped default flashing baud rate to 115200 to fully support Optiboot over USB.
- **GUI USB Firmware Flashing:** Armed the firmware installer early to block control packet polling, and introduced a brief post-reset settle delay to prevent sending synchronization bytes too early during the bootloader window.

## [0.7.5] - 2026-09-09

### Added
- **GestureScreen:** Victory and Fail gestures, completing all 13 protocol
  gestures (button and pressed images, registered in `images.qrc`).
- **MouthScreen:** HappyClosed mouth (ID 12), completing the happy mouth pair
  (button and pressed images, registered in `images.qrc`).

## [0.7.4] - 2026-09-08

### Added
- **Gravity project (`gravity`):** New Discover lesson ("La gravedad y la
  calibración" — gravity and calibration) with localized page/quiz/strings in
  the 5 locales, `gravity_thumb.png` detail image, registered in
  `projects/index.json` + `projects.qrc`, and the Home tile enabled. It sets
  `action_target: "calibration"`, so its ProjectScreen action button pushes the
  CalibrationScreen (new `"calibration"` branch in `main.qml`); the
  CalibrationScreen now also shows the Gravity project image below its title
  (width parametrizable via `projectImageWidth`). This completes the M8 *Basic
  projects* milestone.

### Changed
- **ProjectScreen footer:** the Learn more / Questions / (optional) action
  buttons now sit below the scrollable article (inside the content panel)
  instead of using a fixed footer, with a parametrizable vertical gap
  (`contentPanel.buttonsTopGap`); the article Flickable fills the space above
  the button row.
- **Release tooling:** `create-gh-release.sh` and the `release.yml` workflow
  gained an optional `--prerelease` input/flag (incompatible with `--with-apt`).

## [0.7.3] - 2026-09-08

### Added
- **Zowi's eyes project (`bio1`):** new Discover lesson ("Los ojos de Zowi" —
  Zowi's eyes and ultrasounds) with localized page/quiz/strings in the 5
  locales, `biology_thumb.jpg` detail image, registered in `projects/index.json`
  + `projects.qrc`, tile enabled in HomeScreen, and a `test_projects_store` case.
  Quiz data ported from ZowiAppReborn's `04_project_bio1.json`.
- **Configurable project action button:** optional third footer button in
  `ProjectScreen`, driven by `action_target` in `project.json` + localized
  `action_label` in `strings/<locale>.json` (core `Project.actionTarget`,
  exposed by `ProjectsController`). `actionRequested(target)` is routed in
  `main.qml` (pop back to Home, then push the destination; `"gamepad"` →
  PadScreen via the new shared `pushGamepad()` helper). The `move` project
  ships with `"gamepad"`.

### Changed
- **ProjectScreen footer buttons:** order is now Learn more → Questions →
  (optional) action button, and the quiz button label `test` changed from
  "Cuestionario"/"Quiz" to "Preguntas"/"Questions"/"Preguntes"/"Questions"/
  "Въпроси" in the 5 locales.

## [0.7.2] - 2026-09-08

### Added
- **Canonical per-project data layout:** each project now lives in its own
  self-contained folder (`projects/<id>/` with `project.json`, localized
  `page/`, `quiz/` and `strings/` files), discovered via a manifest
  `projects/index.json` that also carries a global `base_url`. Project URLs are
  stored relative and resolved at load time by `ProjectsController`.
- **Generic `ProjectScreen.qml`:** a single `ScreenTemplate`-based project
  screen parametrized by `projectId`, replacing the one-off
  `ProjectMoveScreen.qml`; `HomeScreen` now emits a generic
  `projectRequested(projectId)`.
- **Localized project quiz/strings:** quiz questions and project strings are
  loaded per locale with an `en_US` fallback; the project model no longer
  embeds questions (inline translated text instead of keys).
- **`test_projects_store`:** core tests for the manifest-based project loader.

### Changed
- `HomeScreen` header font size and the Apps/Projects container widths are now
  exposed as editable properties (`headerFontSize`, `appsWidthPercent`,
  `appsHeightPercent`, `projectsWidthPercent`, `projectsHeightPercent`).
- Mouth grid display names renamed `Diagonal` → `DiagLeft` and
  `DiagonalRev` → `DiagRight`.

### Fixed
- Corrected the reversed-diagonal mouth pattern (`DiagRight`) to a clean mirror
  of the canonical diagonal (bits 24/19/14/9/4, R1C6→R5C1) instead of the
  kinked previous one.

## [0.7.1] - 2026-09-06

### Added
- **Move project:** First interactive educational project (`ProjectMoveScreen`) teaching how Zowi walks and turns, featuring instructional slides, comprehension questions (`QuizComponent`), and an embedded control pad.
- **Projects infrastructure:** Core Qt-free models (`Project`, `ProjectsStore`, `ProjectsPreferencesStore`) and GUI `ProjectsController` integrated into the `HomeScreen` project grid.

## [0.7.0] - 2026-09-05

### Added
- **Servo calibration:** Guided 4-step wizard in GUI (`CalibrationScreen`) and interactive CLI subcommand (`zowi_cli calibrate`) to adjust servo trims via `C`/`G` protocol commands, powered by the core `CalibrationSession` module.
- **Dedicated mouth and gesture screens:** Dedicated screens for mouth expressions (`MouthScreen`), visual LED matrix drawing editor (`MouthEditorScreen`), and animations (`GestureScreen`).
- **CLI robot control commands:** Subcommands `move` (with cycle counting and precise stopping), `gesture`, `mouth`, `sing`, and buzzer tone generation.
- **Shared core architecture (Qt-free):** New `MovementSequencer`, `RobotState`, and `MessageParser` modules shared across CLI and GUI.

### Changed
- Pad control buttons now use typed methods from `CommandsController` instead of hardcoded protocol strings.
- CLI default connection timeout increased to 5 seconds.

### Fixed
- Fixed unwanted leg sweep and jolt when entering calibration mode.
- Fixed calibration wizard state persisting across screen reopenings.

## [0.6.0] - 2026-09-01

### Added
- **Choose USB or Bluetooth in the GUI.** The desktop app is no longer locked
  to Bluetooth: a new *Connection* selector in **Settings** lets the user pick
  **Automatic**, **Bluetooth** or **USB cable**. The `RobotController` is
  now transport-agnostic and can drive either the Qt/BlueZ SPP backend or the
  serial/USB backend.
- **Automatic transport detection (hybrid).** In *Automatic* mode the app
  detects the best available connection at startup and preselects it, giving
  Bluetooth priority when a robot is found on a port. 
- **USB robot identification handshake.** Before treating a USB serial port as
  a robot, the app performs a lightweight `I` (program-id) handshake and only
  accepts ports that reply with a valid Zowi app id, avoiding false positives
  from unrelated serial devices. Because opening the port resets the robot
  (DTR), each port is probed at most once per session and only while
  disconnected.
- **USB hotplug awareness.** The app polls for the appearance/removal of USB
  ports (and Bluetooth adapters) and updates the UI automatically; a manual
  *Refresh* action is also available.
- **Active-transport badge** in the status bar (USB / Bluetooth) while
  connected, and a *Connect via USB* / *Refresh* quick action in Settings.
- **Persisted transport preference.** The selected transport is remembered
  across sessions (session store), honoured on next launch when still
  available. New `transport` and `usb_baud` defaults were added to
  `config.json`.
- **`adivinawi` CLI subcommand.** Install the bundled Adivinawi game firmware
  (`src/firmware/ZOWI_Adivinawi_v2.hex`) on the paired Zowi, mirroring the
  existing `alarm` command. Supports the same options (`--firmware`,
  `--timeout`, `--battery-timeout`, `--force-low-battery`, `--protocol`,
  `--tty`, `--baud`, `--address`, `--backend`) over Bluetooth or USB, and can
  be reverted with `restore`.
- Bluetooth and USB test scripts for the Adivinawi install flow
  (`src/cli/tests/{bt,usb}/test_install_adivinawi.sh`), wired into `run_all.sh`.
- **Restore base firmware from the GUI over Bluetooth AND USB.** The
  *Restore firmware* action in **Settings** now flashes `ZOWI_BASE_v2.hex`
  directly from the bundled resources (`app.qrc`, `:/firmware/...`). For USB it
  reopens the TTY at the Optiboot bootloader baud (`usb_bootloader_baud`,
  default `115200`), pulses the DTR reset and uploads via STK500v1, then
  restores the operating baud (`usb_baud`) and reconnects to the running
  firmware. For Bluetooth it triggers the STATE-pin reset by reconnecting.
- **Restore feedback.** While a restore runs, the *Connection* section and the
  restore option are disabled; the outcome is reported in the message bar
  (`restore_started` / `restore_success` / `restore_failed`) in the 5 supported
  locales, and a live progress bar (yellow text above, left-to-right fill)
  occupies the message-bar position during the upload.
- **Blocking transport switch in Settings.** Picking **Automatic** / **Bluetooth**
  / **USB cable** in the *Connection* selector now tears down the live link,
  switches the backend, and reconnects with a configurable timeout
  (`transport_timeout`, default `1500 ms`). If the chosen transport cannot
  connect in time, it reports an error and reverts to the previous transport.
  The whole Settings screen is disabled during the switch.
- **Transport auto-fallback on (re)registration / forget / reset.** Starting the
  pairing wizard, forgetting the Zowi in Settings, or resetting from the splash
  screen now forces the transport back to **Automatic**
  (`setTransportPreference`).
- **Rename lock after pairing.** `WizardRenameScreen` disables the name field
  and rename button for a configurable period (`rename_lock_ms`, default
  `3000 ms`) after appearing, giving the robot time to finish its welcome
  gesture before the user types/confirms.
- **DEV overlay improvements (diagnostic).** The `DevOverlay` now opens expanded
  by default, word-wraps its text, is resizable from its right / bottom / corner
  edges, and has a **Copy** button that places the full log on the clipboard.
- **Pre-upload low-battery confirmation on restore.** Before the upload, the
  running firmware's reported battery level is checked (mirroring the CLI's
  `--force-low-battery` flow); if it is below the configurable
  `restore_low_battery_threshold` (default `50`) a confirmation dialog is shown
  over the progress bar and the restore is deferred. **Continue** proceeds with
  the reset+upload; **Cancel** aborts without touching the robot. New signal
  `firmwareRestoreBatteryLow(level)` and the `confirmRestoreBattery(bool)` slot
  back this handshake.
- **Native Windows support.** The Windows port now uses a dedicated C++/WinRT
  Bluetooth backend (`NativeBluetoothBackend`) with classic device discovery,
  automatic pairing (`PIN 1234`) and an SPP/RFCOMM `StreamSocket`, replacing Qt
  Bluetooth / BlueZ on Windows; the `bt_native` backend is shared by the GUI and
  the CLI. USB runs over the WinSerial backend (COM ports), with DTR-driven
  resets suppressed while enumerating and polling ports. A `build.bat`, portable
  zip, Inno Setup installer and a manual release flow for the Windows artifacts
  complete the platform support.
- **New PadScreen.** Drives the robot with click-and-hold controls (directional
  pad, turns, side action buttons) and an entry point to the Animations view;
  the Home screen buttons were reorganised into a single centred row.
- **CLI `control` subcommand.** Interactive driving with arrow keys / WASD, Q/E
  turns and speed presets, also available over USB with `--backend usb`.
- **ARM action movements in core.** Added `bend`, `shake_leg`, `updown`,
  `jitter`, `swing`, `flapping`, `crusaito`, and other action commands.
- **CLI black-box test suite.** `scripts/test/run-cli-blackbox*.sh` covers the
  CLI end to end and is wired into `run-tests.sh` and CI.
- **Per-day log file.** The GUI logs to `ZowiDesktop-YYYY-MM-DD.log` under the
  platform AppData location (e.g. `~/.local/share/ZowiDesktop/`); the console
  output is filtered by `log_level` while the file keeps the full history.
- **Locales persisted across sessions** via the session store.
- **Bluetooth-off detection.** `hasAdapter()` now uses the WinRT Radios API and
  only reports an adapter when a Bluetooth radio is actually powered on.
- **USB auto-reconnect.** When a previously used USB port reappears the app
  reconnects automatically, and USB disconnects are detected.

### Changed
- **Transport is no longer user-selectable.** The *Connection* selector in
  **Settings** (Automatic / Bluetooth / USB) has been replaced by a status panel
  driven by a `RobotController` situation state machine
  (`Demo` / `Unregistered` / `Connecting` / `Connected` / `Disconnected` /
  `TransportLost`). The app now picks the best available transport on its own and
  offers only contextual actions (retry, register, forget & reconfigure, connect
  via USB, refresh).
- **The registered transport is now tied to the Zowi registration.**
  `RobotController` persists `activeZowiTransport` (bt/usb) when a registered
  Zowi connects, so switching transports requires *forgetting* the Zowi.
- **Renamed `BluetoothController` → `RobotController`** and the QML context
  property `Bluetooth` → `Robot`, reflecting that the controller is
  transport-agnostic (covers connection, registration, firmware restore and the
  new situation state machine).
- **Window title now shows the app version.** Format:
  `ZowiDesktop - {version} - {screen name}`.
- **DEV overlay** no longer duplicates the robot name/address line.
- **`[bt_native]` messages now go through Qt logging.** The per-second
  send/receive trace (GUI and CLI) only appears when `log_level` is `debug`;
  real errors surface as `qWarning`. The CLI installs a matching message handler
  that mirrors warnings/errors and only prints debug output at `log_level=debug`.
- **Auto-transport refinements.** Auto mode honours the registered transport,
  forces the USB backend when Bluetooth is unavailable, and shows the USB
  disconnect hint only for a confirmed Zowi over USB.
- **Non-blocking USB identity probe.** The USB identification handshake no
  longer blocks the GUI thread while waiting for the robot to answer (up to
  6 s per port): `connectUsb()` now probes candidate ports asynchronously,
  driven by a QTimer on the event loop, so the splash→home transition for
  USB-registered devices is as immediate as Bluetooth's. The per-port "probe
  once per session" bookkeeping was dropped along with the blocking loop.
- **Semantic colors unified** in `config.json`; transport values are normalised
  to the `bt` / `usb` constants shared by core.
- **ScanScreen** hides the device list until a scan starts and appends the robot
  name to status messages.
- **StatusBar** distinguishes `TransportLost` from `Disconnected`, and its
  visibility is fixed.
- `config.json` gains `usb_bootloader_baud` (`115200`), `transport_timeout`
  (`1500`), `rename_lock_ms` (`5000`), `restore_low_battery_threshold` (`50`),
  `restore_simulate_low_battery` (testing aid) and `factory_firmware_path`.
- Transport persistence now goes through the shared `SessionController` store so
  the DEV *SESSION* panel reflects the live `transport` value.
- `scripts/sync_firmware_from_zowiLibs.sh` now matches the current zowiLibs
  layout (`code/base/` and `code/games/<name>/<name>.hex`) and copies all game
  firmware, including Adivinawi.
- The "no Bluetooth" splash banner now only appears when **neither** a
  Bluetooth adapter **nor** a USB robot is available, and its message guides
  the user to plug in via USB or enable Bluetooth.
- Home-screen auto-connect on launch now connects over USB when USB is the
  active transport and a robot is present, falling back to the saved Bluetooth
  device otherwise.

### Fixed
- **Windows fixes.** The CLI interactive `control` mode, SerialDevice port
  matching and the portable build were fixed; the GUI no longer hangs on close
  and *Forget Zowi* no longer crashes (the transport is closed, not the reader,
  to safely interrupt `LoadAsync`); the Inno Setup installer script was
  corrected.
- **Connection-attempt timeout falls back to Demo.** A connection attempt that
  outlives `connect_timeout` no longer leaves the UI stuck in *Connecting…*; it
  drops into Demo and keeps probing in the background.
- **USB robot identity verified against the registered Zowi.** A USB port is
  only treated as the registered robot when the reported name matches.
- **Wait for the robot name** before applying the *already named* rename skip.
- **USB restore failed silently.** `restoreFirmware` trusted `m_deviceAddress`,
  which the serial backend clears on every reconnect, so the USB target was
  empty and the upload bailed out before even reopening the port. It now falls
  back to `m_usbPort` / `m_knownUsbPorts`, and `onConnectionChanged(true)`
  restores `m_deviceAddress` from the USB port.
- **`qrc:/` firmware path not openable.** `QFile` does not understand the
  `qrc:/` URL syntax used by QML; the path is now normalised to the `:/`
  resource syntax before extracting the HEX to a temporary file (the temp file
  is kept alive for the duration of the upload).
- **Remaining i18n keys translated** in `bg_BG`, `ca_ES` and `fr_FR`
  (connection, transport and USB labels), and the DevOverlay close-button font
  size no longer references an undefined property.

## [0.5.0] - 2026-07-18

### Added
- **Restore base firmware from the GUI over Bluetooth AND USB.** The
  *Restore firmware* action in **Settings** now flashes `ZOWI_BASE_v2.hex`
  directly from the bundled resources. For USB it reopens the TTY at the
  Optiboot bootloader baud, pulses the DTR reset and uploads via STK500v1,
  then restores the operating baud and reconnects. For Bluetooth it triggers
  the STATE-pin reset by reconnecting.
- **Pre-upload low-battery confirmation on restore.** Before the upload, the
  running firmware's reported battery level is checked; if it is below the
  configurable `restore_low_battery_threshold` (default `50`) a confirmation
  dialog is shown. **Continue** proceeds with the reset+upload; **Cancel**
  aborts without touching the robot.
- **`adivinawi` CLI subcommand.** Install the bundled Adivinawi game firmware
  on the paired Zowi, mirroring the existing `alarm` command. Supports the
  same options over Bluetooth or USB, and can be reverted with `restore`.
- **USB/BT transport selection in the GUI.** A new *Connection* selector in
  **Settings** lets the user pick **Automatic**, **Bluetooth** or **USB cable**.
  The controller is now transport-agnostic and can drive either backend.

### Changed
- **Reorganised CLI.** `main.cpp` split into `state`, `util`, and `commands`
  modules for clearer separation of concerns.
- **Restore feedback.** While a restore runs, the *Connection* section and the
  restore option are disabled; the outcome is reported in the message bar and a
  live progress bar occupies the message-bar position during the upload.
- `scripts/sync_firmware_from_zowiLibs.sh` now matches the current zowiLibs
  layout and copies all game firmware, including Adivinawi.

## [0.4.0] - 2026-07-17

### Added
- **USB firmware flashing (no Bluetooth required).** A new `usb` backend mode
  (`--backend usb`) lets the CLI talk to the robot over a USB serial link
  (`/dev/ttyUSB*`, `/dev/ttyACM*`), so firmware can be uploaded on machines
  without a Bluetooth adapter. When no `--tty` is given, the first available
  port is auto-selected.
- **Configurable serial baud rate** via `--baud` on the `restore` and `alarm`
  commands (defaults to 9600 for the RFCOMM/ZUM bootloader; USB Optiboot
  typically uses 57600 or 115200).
- **New `ports` subcommand** that enumerates available USB serial ports, the
  USB analogue of the Bluetooth `scan` command.

### Changed
- **Reorganised Qt resources.** The single monolithic `resources.qrc` was
  split by domain into `views.qrc` (QML), `app.qrc` (config + app icon) and
  `images.qrc` (images, grouped by subfolder). The GUI now reuses the
  existing `i18n.qrc` instead of duplicating the translation list. Resource
  paths (`qrc:/...`) are unchanged, so no code was affected.
- **Reorganised CLI tests by transport.** The existing Bluetooth tests moved to
  `src/cli/tests/bt/`, and analogous USB tests were added under
  `src/cli/tests/usb/` (`test_ports.sh`, `test_install_alarm.sh`,
  `test_restore_factory_firmware.sh`, `test_usb_options.sh`). Each transport
  folder now has a `run_all.sh` runner. The USB testing workflow is documented
  in `docs/tests/ZOWI_CLI_HOWTO.md`.

### Fixed
- **AppImage release build failed with "required QML module(s) missing".**
  `QtQml.Base` and `QtQml.WorkerScript` (and the transitively-required
  `QtQml.Models`, `QtQuick.Templates`, `QtQuick.Shapes`) live in separate apt
  packages that were not installed in CI, so they could not be bundled. Added
  the missing `qml6-module-*` packages and made the AppImage QML bundling and
  verification steps resilient to the apt Qt layout (where `QtQml.Base` is
  declared in the top-level `QtQml/qmldir` rather than its own subdirectory).
- **Release builds (AppImage and `.deb`) failed to compile.** The GUI
  `zowi_screen_preview` target failed with a `QVariant` -> `QString` conversion
  error in `preview_main.cpp` (`QVariantMap::value()` returns a `QVariant`),
  breaking the AppImage and both Debian packages in CI. Added the missing
  `.toString()` conversion.
- **USB firmware flashing timed out right after connecting.** The
  firmware-flash flow reset its connection state and then waited for the
  connection callback to fire *again*, which only happens on Bluetooth (the
  STATE-pin reset causes a reconnect). On serial/USB the port is opened
  synchronously and never reconnects, so `restore`/`alarm` failed with
  "Could not connect to the robot within the timeout." The flow now seeds its
  connection state from the backend's actual `isConnected()` status.
- **AppImage failed to start on machines without a full Qt install.** The
  bundled AppImage was missing the transitively-imported `QtQml.WorkerScript`
  QML module (pulled in by `ListModel`/`ListView`), causing
  `module "QtQml.WorkerScript" is not installed` and the app not to launch.
  `create-appimage.sh` now explicitly bundles the essential `QtQml` modules
  (`Base`, `Models`, `WorkerScript`, `XmlListModel`) and verifies they are
  present before producing the image.

### Added
- The splash screen now shows an informative banner when no Bluetooth
  adapter is detected, letting the user know the app will run in demo mode
  only. Exposed via the new `Bluetooth.bluetoothAvailable` property.

## [0.3.2] - 2026-07-14

### Changed
- **Multi-distro packaging.** The Debian package is now built separately for
  **Lliurex 23 / Ubuntu 22.04 (jammy)** and **Lliurex 25 / Ubuntu
  24.04 (noble)** and published to two APT suites (`jammy` and
  `noble`) in the same signed repository, because Qt 6 gained the `t64`
  ABI suffix (and newer glibc/libstdc++) on noble, making a single
  `.deb` incompatible across both bases.
- The **AppImage** is built on the older 22.04 base (self-contained Qt
  6.2.4) so the single image runs on both Lliurex 23 and 25 via
  forward glibc compatibility.

### Fixed
- `Depends` used the wrong QML module name `qml6-module-qtquick2`;
  corrected to `qml6-module-qtquick` (Qt 6).

## [0.3.0] - 2026-07-14

### Added
- **Automated GitHub Releases.** Pushing a `v*` tag now builds and publishes,
  as release assets, the Linux AppImage
  (`ZowiDesktop-<version>-x86_64.AppImage`) and the Debian package
  (`zowi-desktop_<version>-1_amd64.deb`).
- **Signed APT repository for Lliurex / Debian / Ubuntu**, published to
  GitHub Pages and consumable with a single `deb` source line so the app can
  be installed and auto-updated with `apt`.
- **GPG-signed repository metadata** (`InRelease` / `Release.gpg`) plus a
  downloadable `keyring.gpg` for `signed-by` verification.
- **Wayland support.** The AppImage now bundles the Qt Wayland platform plugin
  (and its dependencies), and the `.deb` declares a dependency on
  `qt6-wayland`, so the application runs on Wayland sessions in addition to
  X11.

### Changed
- **Translations are now embedded in the application binary** (Qt resource
  `qrc`) with a filesystem fallback, so the GUI and CLI resolve their language
  files regardless of the working directory or installation layout.
- The release pipeline builds the AppImage against the distribution's Qt 6
  (still self-contained) instead of a separately downloaded toolchain.

### Fixed
- **i18n runtime resolution.** `zowi_<locale>.json` is loaded from the embedded
  resources first, then falls back to the filesystem, fixing missing
  translations when the app is launched from an arbitrary directory.
- The Debian package now builds fully offline using the system-provided
  `nlohmann-json3-dev` and `libcli11-dev`, with a FetchContent fallback kept
  for local development.
- The `.deb` build step now places its artifacts in `build/` correctly.

## [0.2.0] - 2026-07-14

### Added
- Initial Debian / Lliurex packaging (`zowi-desktop`): GUI and CLI built against
  the system Qt 6, with a signed APT repository published to GitHub Pages and
  Wayland support.

## [0.1.0] - 2026-07-13

### Added
- Initial release: desktop GUI and CLI to connect to a Zowi robot over
  Bluetooth, drive its behaviours, manage firmware, and a translation engine
  with all supported locales.
