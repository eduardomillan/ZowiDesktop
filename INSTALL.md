# Installing Zowi Desktop

## Option A — standalone download (AppImage / .deb)

Grab the latest `ZowiDesktop-*.AppImage` or `zowi-desktop_*.deb` from the
[Releases](https://github.com/eduardomillan/ZowiDesktop/releases) page.

- **AppImage**: `chmod +x ZowiDesktop-*.AppImage && ./ZowiDesktop-*.AppImage`. The command
  line comes inside: `./ZowiDesktop-*.AppImage cli --help` (the first time it offers a shortcut command; see the CLI guide).
- **Debian / LliureX / Ubuntu**: choose the Jammy or Noble `.deb` for your
  system, configure the EduTicTac repository below for its Qt compatibility
  package, then run `sudo apt install ./zowi-desktop_*.deb`.

## Option B — EduTicTac apt repository (recommended, auto-updates)

The [EduTicTac repository](https://edutictac.es/repositoris.html) provides
signed packages for amd64. On **LliureX 23 or 25**, first enable the Ubuntu
repositories using RepoMan and install **LliureX Robotics** (`lliurex-robotics`)
from Zero Center or the LliureX Store. Robotics sets up USB serial access.

Alternatively, run `scripts/zowi-desktop-install-llx.sh` on LliureX 23 or 25.
It enables the Ubuntu repositories, configures EduTicTac, reports whether
LliureX Robotics is installed, and installs the matching `.deb`. It does not
install LliureX Robotics.

For manual installation, configure the `stable` channel:

```bash
sudo apt update && sudo apt install curl gnupg
curl -fsSL https://packages.edutictac.es/edutictac-archive-keyring.gpg \
  -o /tmp/edutictac-archive-keyring.gpg
sudo install -m 0644 /tmp/edutictac-archive-keyring.gpg /usr/share/keyrings/edutictac.gpg
echo 'deb [arch=amd64 signed-by=/usr/share/keyrings/edutictac.gpg] https://packages.edutictac.es stable main' \
  | sudo tee /etc/apt/sources.list.d/edutictac.list >/dev/null
```

For **LliureX 25 / Ubuntu 24.04 (Noble)**, also add the Noble channel. Do not
add it on LliureX 23 / Ubuntu 22.04 (Jammy):

```bash
echo 'deb [arch=amd64 signed-by=/usr/share/keyrings/edutictac.gpg] https://packages.edutictac.es zowi-noble main' \
  | sudo tee /etc/apt/sources.list.d/edutictac-zowi-noble.list >/dev/null
```

Then install the package:

```bash
sudo apt update && sudo apt install zowi-desktop
```

EduTicTac syncs stable GitHub Releases daily; preview releases use separate,
opt-in channels. For direct `.deb` downloads, select the Jammy or Noble package
matching the system from [GitHub Releases](https://github.com/eduardomillan/ZowiDesktop/releases)
or the [EduTicTac mirror](https://packages.edutictac.es/downloads/zowidesktop/index.html).

## Qt runtime dependencies (.deb)

Zowi Desktop is a Qt/QML application. When you install the `.deb` with
`apt`, all Qt dependencies are resolved automatically:

```bash
sudo apt install ./zowi-desktop_*.deb
```

The original packages depend on `qt6-base` and `qt6-declarative`, which are
not binary package names in Ubuntu. EduTicTac supplies the
`edutictac-zowi-qt6-compat` metapackage for those dependencies, so configure its
repository even when installing an original `.deb` directly. If a package was
installed with `dpkg -i`, let `apt` resolve missing dependencies afterwards:

```bash
sudo dpkg -i zowi-desktop_*.deb
sudo apt install -f
```

> Use the Jammy package on Ubuntu 22.04 / LliureX 23 and the Noble package on
> Ubuntu 24.04 / LliureX 25. On older bases use the **AppImage**, which bundles
> Qt itself.

## USB serial access (connecting a robot)

To connect to a Zowi robot over USB the user needs read/write access to the
USB serial device (e.g. `/dev/ttyUSB0` for the CP210x UART bridge used by the
robot). By default this device is owned by `root:dialout` with mode
`rw-rw----`, so the user must belong to the `dialout` group:

```bash
sudo usermod -aG dialout "$USER"
# log out and back in for the group to take effect
```

- Verify with `id` or `groups` (you should see `dialout` in the list).
- The CLI lists detected ports with `zowi_cli ports`.
- On **Lliurex**, the required group membership is configured automatically when
  the **`lliurex-robotics`** package from *Aplicaciones Tecnológicas*
  (in English, *Technological Applications*) is installed via the **Zero Center**
  or the **Lliurex Store**.

## Windows

Windows builds are attached to each Release as a portable `.zip` and an
installer `.exe`. Both are 64-bit and require a recent Windows 10 or 11.

- **Installer (recommended)**: download `ZowiDesktop-<version>-setup-x64.exe`
  and run it. It installs for all users (admin rights required) and adds
  Start-menu shortcuts. Uninstall from *Settings → Apps*.
- **Portable**: download `ZowiDesktop-<version>-windows-x86_64.zip`, extract it
  anywhere, and run `ZowiDesktop.exe` — no installation needed.

> Note: Windows builds are produced on demand (see `.github/workflows/windows.yml`)
> and attached to the release manually, so they may appear after the Linux
> assets on a given release.

