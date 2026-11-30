# AGENTS.md

Instructions for AI coding agents working in this repository. The contribution
workflow for everyone, human or agent, is in [CONTRIBUTING.md](CONTRIBUTING.md).

## What this is

botui is the touchscreen interface of the KIPR Wombat robot controller: a
Qt 6 Widgets app that runs full screen on the Wombat's 800×480 display. It's
the first thing every team and classroom sees. It lists and runs student
programs, shows motors, servos, sensors, and the camera, configures Wi-Fi, and
starts updates, backups, and firmware reflashes. A regression here reaches
every Wombat that updates.

The Wombat is a Raspberry Pi 3B or 3B+ (arm64) running KIPR's
[wombat-os](https://github.com/kipr/wombat-os) image. botui reaches the robot
hardware through libkipr from [libwallaby](https://github.com/kipr/libwallaby),
which talks to the STM32 co-processor running
[Wombat-Firmware](https://github.com/kipr/Wombat-Firmware). It reaches the
network through NetworkManager over D-Bus, and most of the operating system
through shell commands and wombat-os scripts. The code started on the Kovan
controller and went through the Wallaby, so all three names appear in it.

## How we work

Follow [CONTRIBUTING.md](CONTRIBUTING.md). In particular:

- Before editing files, present a plan (what will change, which files, how
  you'll verify it) and wait for approval from the person you're working with.
- Keep the change to what was asked, within the existing architecture below.
  Don't refactor, reformat, or rename code you weren't asked to touch, and
  don't add code for hypothetical future needs.
- Comment only what the code can't say for itself: why a system command or
  path is needed, Qt or NetworkManager quirks, the reason behind a non-obvious
  choice. Don't narrate what the code does, and don't leave commented-out code.
- Update README.md, this file, and CONTRIBUTING.md when your change makes them
  wrong.
- Branch names start with the name of the person who owns the change:
  `<name>/<topic>`.
- Report verification honestly. Say what you built, launched, and looked at,
  and state plainly what wasn't tested on a Wombat.

## Build

The canonical build runs in Docker, so no local toolchain is needed:

```bash
docker compose build
docker compose run --rm build-botui
```

Use `run`, not `up`: `docker compose up` doesn't return the build's exit code,
so a failed build looks like success. The executable lands in `deploy/botui`
(set by `EXECUTABLE_OUTPUT_PATH`); intermediate files are in `build/`. CI runs
the same commands on every pull request.

The image is Debian 13 with its Qt 6.8 packages. It builds botui's three
KIPR dependencies from source at the refs set by the `ARG`s in the
`Dockerfile`: [libkar](https://github.com/kipr/libkar) (`.kar` archives) and
[pcompiler](https://github.com/kipr/pcompiler) at the versions wombat-os
ships, and libwallaby at a master commit with its Debian 13 port.
libwallaby downloads and builds OpenCV and libav, so the first
`docker compose build` takes several minutes; later builds reuse the cached
layers.

This build checks that botui compiles and lets you run it in the container
(see below). **Its binary doesn't run on a Wombat**, which has its own Qt 6
build and older system libraries. Release packages are cross-compiled
elsewhere, with the README's `qt-cmake -Ddocker_cross=ON` command and
`cpack`; the shipped binary was built with GCC 9.4 against a Qt 6 tree at
`/home/qtpi/qt-raspi`. That environment isn't in this repository or
wombat-os. The package version comes from `KIPR_VERSION_*` in
`CMakeLists.txt`, and wombat-os ships the result as
`updateFiles/pkgs/botui.deb`. The `debian/` directory is unused: it describes
a Qt 4 armhf package from 2020.

To build natively you need Linux, CMake 3.x, the Qt 6 packages and libraries
listed in the `Dockerfile`, and the three KIPR libraries installed to
`/usr/local`. CMake 4 rejects the `cmake_minimum_required(VERSION 2.8.12)` in
libkar and pcompiler, which is one reason the image is pinned.

There's no clean target; delete `build/` and `deploy/` instead. Also delete
`build/` when switching between Docker and native builds, because the CMake
cache records absolute paths. The devcontainer mounts the repository at the
same path as `docker compose`, so they can share `build/` when permissions
allow. The devcontainer uses the named `dev` account so Dev Containers
automatically matches its uid/gid to the Linux host's. After changing this
setting, use **Dev Containers: Rebuild Container** to apply the uid/gid
update; reopening an existing container isn't enough.

Compose still runs as uid/gid 1000. On a Linux host where your uid isn't
1000, prepare its output directories with `mkdir -p build deploy` and
`chmod a+rwx build deploy`, as CI does. When switching between Compose and
a devcontainer with a different uid, existing output files may also need
permission adjustments. Alternatively, delete `build/` and `deploy/` from
the environment that owns them, then prepare fresh output directories.
Sources are collected with `file(GLOB)`, so a new file is only picked up
when CMake re-runs; `build.sh` re-runs it every time.

The build has no compiler warnings, and CI fails if it prints any. An
incremental build only shows warnings for the files it recompiles.

## Verifying a change

The unit tests in `tests/` cover only the root window, touch calibration,
screen orientation, and kanshi, and CI doesn't run them. Before calling a
change done:

1. The Docker build succeeds without warnings, and the unit tests pass:

   ```bash
   docker compose run --rm build-botui bash -c 'cd build && ctest --output-on-failure'
   ```

2. botui launches and the screens you touched look right. Run it on a virtual
   display inside the image and look at the screenshots:

   ```bash
   docker compose run --rm build-botui scripts/screenshot.sh 595,299 53,30
   ```

   Each `X,Y` argument taps the 800×480 screen, and a screenshot is saved
   before the first tap and after each one, to `build/screenshots/0.png`,
   `1.png`, and so on, with botui's output in `botui.log`. The script fails if
   botui exits early, never shows a window, or a screenshot capture fails.
   Screenshot paths are printed only after a successful capture. On the home
   screen, Programs is at `200,145`, Motors & Sensors `595,145`, Files
   `200,299`, Settings `595,299`, About `712,30`, and Power `770,30`. A
   screen one level below it has Back, labeled Home, at `53,30`; deeper
   screens have Home at `28,30` and Back right of it, as wide as its label.
   While a program runs, Stop is at `742,30`.

   Programs lists executables at
   `/home/kipr/Documents/KISS/<user>/<project>/bin/botball_user_program`
   inside the container. To have something to run, create one in the same
   `docker compose run` with `bash -c` before calling the script.

   There's no hardware, NetworkManager, or wombat-os in the container. libkipr
   logs `SPI_IOC_MESSAGE` errors continuously, the battery reads empty, and
   About shows `??` for the version. Network actions do nothing, except that
   botui segfaults where `NetworkManager` uses the Wi-Fi device it never found:
   on About with Event Mode on, and at startup with `MODE 1`. A screen that
   depends on those may misbehave before your change too; compare with
   `master` before blaming it.
3. Changes to behavior on the Wombat need testing on a Wombat: hardware,
   networking, updates, backups, and anything that runs a system command.
   Agents don't deploy to hardware. Tell the person you're working with what
   to test, and say in the pull request whether it was tested.

On a Wombat, botui runs as the system service `botui.service` from
`/usr/local/bin/botui` on display `:0`. The unit sets `HOME=/home/kipr` but no
`User=`, so botui runs as root. Follow its log with
`sudo journalctl -b -f -u botui.service`.

## Architecture

### Startup and navigation

`main.cpp` loads a translation if one is set, applies the theme (Qt's Fusion
style, an app palette, the bundled fonts, and `rc/style/botui.qss`), creates
the `Wombat::Device`, starts `NetworkManager` and `KovanSerialBridge`, and
presents `HomeWidget`.

Every screen is a separate top-level widget. `RootController` (a singleton)
keeps them on a stack: `presentWidget()` pushes a screen, fixes it at 800×480,
shows it full screen, and hides the one below; `dismissWidget()` pops it and
deletes it if it's owned. `presentDialog()` shows a dialog inside botui's
window, centered over the dimmed screen and under the keyboard, and waits for
it to close; a tap outside the dialog cancels it. Use `MessageDialog` for
every dialog: a title and text with buttons, tiles to choose from
(`addOption()`), or a spinner while something finishes (`setBusy()`). Most
screens derive from `StandardWidget` and call `performStandardSetup(title)`, which adds
the `MenuBar`: Home and Back (labeled with the title of the screen below),
the title, the running program, Wi-Fi and battery status, per-screen
actions, and Stop while a program runs. It finds the screens below it on
`RootController`'s stack each time it's shown.

Each screen is a class in `src/<Name>.cpp` and `include/botui/<Name>.h` with a
Qt Designer form in `ui/<Name>.ui`, compiled by `uic` into `ui_<Name>.h`. Text
input goes through the on-screen `KeyboardDialog` and `NumpadDialog`; there's
no physical keyboard.

### Device layer (`devices/wombat/`)

`Device` (`include/botui/Device.h`) is the hardware interface, implemented by
`Wombat::Device`. Battery level and the A/B/C and X/Y/Z program buttons come
from libkipr. Settings such as `fullscreen` and the battery type are a
`QDataStream` map in `~/botui_settings`; separately, `QSettings` stores the
locale and whether networking is on. The version and copyright year are read
from `/usr/share/kipr/`, and the ID and serial come from
`/usr/bin/wallaby_get_id.sh` and `wallaby_get_serial.sh`. CMake defines
`WOMBAT` (the default `wombat` option); nothing defines `WALLABY`, so code
under `#ifdef WALLABY` is never compiled.

### Running programs

botui doesn't compile programs; the KIPR IDE on the Wombat does.
`ArchivesModel` lists projects under `/home/kipr/Documents/KISS/` (`pathToKISS`
in `Config.cpp`) that have a `bin/botball_user_program`. `ProgramsWidget::run()`
starts it through `/usr/bin/script` so the program gets a pseudo-terminal and
its output isn't held in a buffer; `-e` passes the program's exit code
through, which is 128 plus the signal number for a crash. `Program` (a
singleton) owns the `QProcess` and remembers the last program's name, run
time, and how it ended, for the header and Run again. `ProgramWidget` shows
its output in a `ConsoleWidget`, which treats `\f` as clear and `\a` as a
flash, and shows the program's A/B/C/X/Y/Z buttons.
`KovanSerialBridge` also listens on the local socket `org.kipr.botui.Run` and
runs any executable path a client writes to it.

The older path that compiled `.kar` archives with pcompiler
(`KissCompileProvider`, `ConcurrentCompile`, the compile buttons) is disabled
with `FIXME` comments. Don't revive it as part of an unrelated change.

### Networking

`NetworkManager` (a singleton in `src/NetworkManager.cpp`) drives
NetworkManager over the system D-Bus. The proxy classes
(`OrgFreedesktopNetworkManager*Interface`) are generated at build time from
`dbus/*.xml` into the `network_manager_dbus` library; only the interfaces
listed in `dbus/CMakeLists.txt` are generated. `main.cpp` starts networking
under `#ifdef QT_DBUS_LIB`, which is defined because `network_manager_dbus`
links Qt DBus publicly.

The Wombat's access point is named `<serial>-wombat`, and its password is the
first six hex digits of SHA-256 of the device ID followed by `00`
(`AP_NAME` and `AP_PASSWORD`). Changing either changes the network name or
password on every Wombat that updates, and wombat-os relies on the name.

The Wi-Fi mode (`MODE 0` access point, `1` client, `2` off) and Event Mode are
stored in `/home/kipr/wombat-os/configFiles/wifiConnectionMode.txt`.
`NetworkManager` reads it, defaulting to access point mode with Event Mode
off if the file is missing or damaged, and botui writes it with `sed`. Event
Mode, toggled on the About screen, turns the access point off for
competitions. The header and the home screen's Wi-Fi card read it from the
file each time they're shown.

### Files and scripts shared with other repositories

Changing one of these needs a matching change in the other repository:

| What | Shared with |
|---|---|
| Access point connection name `<serial>-wombat` | wombat-os `configFiles/balancer.sh` brings the connection up by that name |
| `/home/kipr/wombat-os/configFiles/wifiConnectionMode.txt` (format above) | wombat-os provides the default file |
| `/home/kipr/updateMe.sh`, run by Update for USB and network updates | wombat-os `updateFiles/files/updateMe.sh` |
| `/home/kipr/wombat-os/Backup/backup.sh` and `restore.sh` | wombat-os `Backup/` |
| `wallaby_set_serial.sh` and `wallaby_flash` in `/home/kipr/wombat-os/flashFiles/`, run by the Factory screen | wombat-os `flashFiles/`; `wallaby_flash` flashes Wombat-Firmware |
| `/usr/bin/wallaby_get_id.sh` and `wallaby_get_serial.sh` | on the Wombat image; wombat-os keeps copies in `flashFiles/` |
| `/usr/share/kipr/board_fw_version.txt` and `board_copyright_year.txt` | copied by wombat-os's update script |
| Camera channel configs in `/etc/botui/channels/` | libwallaby's camera API reads them (`ConfigPath`) |
| `/usr/local/bin/botui` and the service environment | wombat-os `configFiles/botui.service` |

Because botui runs as root, these scripts and its own commands (some
through `sudo`) can change anything on the Wombat.

### Resources

`rc/*.qrc` compiles icons, fonts, and the style sheet into the binary. Font
Awesome icons resolve to a doubled path because the `.qrc` prefix repeats the
directory: `:/icons/fontawesome/solid/icons/fontawesome/solid/<name>.svg`.
`rc/icons/botui/` holds botui's own icons, such as the Motors tile's
engine, drawn as black shapes on Font Awesome's 512-unit grid;
`UiStandards::icon()` looks for a name there before Font Awesome. The `ts/`
translations aren't compiled: `QM_FILES` is never set, so the build installs
no `.qm` files to `/etc/botui/locale`.

The fonts are Atkinson Hyperlegible Next and Mono, under the licenses in
`rc/fonts/`. `rc/style/botui.qss` is the style sheet for the whole app; style
widgets there rather than with inline `setStyleSheet()` calls, and keep the
palette in `main.cpp` in step with it. Reuse its shared rules before adding
`#objectName` ones. A button's `variant` property colors it: `primary` for a
screen's main action, `run`, `danger` for filled red, and `destructive` for
red text on actions that delete or reset. A `role` property styles frames
and labels: a `card` frame holds a screen's content in `setting` rows, or
`info` rows of a `key` and its `value` (`first` on the top row drops its
divider), and labels take roles such as `title`, `name`, and `description`.
`UiStandards::setUpTile()` makes a button a row or column tile with an icon,
`setUpSegments()` makes a frame a row of choices and returns their
`QButtonGroup`, and `setButtonIcon()` gives a button an icon in its text
color. Rules that test a property aren't reapplied when it changes after the
widget is shown; change it with `UiStandards::setStyleProperty()`. Its font
rules override fonts set in `.ui` files and code, but only the properties
they name, so `.ui` sizes still apply. Lists use `ListDelegate`, which draws
an item's icon, its text, and a detail line from `ListDelegate::DetailRole`.
`UiStandards::setEmptyText()` says what an empty list would hold, and
`hideBlankInfoRows()` hides a card's `info` rows that have no value. Lists
drawn by a `QItemDelegate`, such as the sensor list, ignore the `::item`
rules.

### Legacy code

Every `.cpp` in `src/` is compiled, but some code is never reached: the
compile path described under Running programs, `ProgramArgsWidget` (its
button on Programs is hidden), `FileActions` (no action is registered, so
Files opens folders but no files), and `RootController::presentQml()` with
`DeclarativeView` (nothing calls it). `SystemPrefix` (rooted at `/kovan`) and
the other `/kovan` paths are Kovan leftovers that do nothing useful on a
Wombat. Check that a screen is reachable from `HomeWidget`
before changing it to fix a bug.

## Conventions and gotchas

- **Don't reformat.** Files mix tabs and two- or four-space indentation and
  several brace styles, and there's no formatter config. Whole-file
  reformatting has landed alongside small fixes (`e3dd18a`, for example),
  which buries the change in review. Match each file's existing style and
  check `git diff --stat` for whole-file churn.
- **String-based connections fail at runtime.** Most connections use
  `SIGNAL()` and `SLOT()`. A wrong signature compiles, then logs
  `QObject::connect: No such signal` (or slot) and does nothing. Check
  `botui.log` after exercising the screen. Function-pointer `connect()` calls
  are checked by the compiler.
- **The UI thread blocks.** Many handlers wait on `QProcess` or D-Bus calls,
  and the Factory screen spins on `processEvents()` while flashing. The
  touchscreen freezes for as long as the command runs.
- **Paths are the Wombat's.** `/home/kipr`, wombat-os, and the system paths
  above are hard-coded. Off the Wombat, most of them don't exist; the image
  provides a stub Wi-Fi mode file and an empty KISS directory.
- **Fixed 800×480 layout.** `RootController::constrain()` fixes every screen at
  that size. Design `.ui` files for it, with touch-sized controls.

## Reference

- [wombat-os](https://github.com/kipr/wombat-os): the Wombat image's services,
  scripts, and update packages.
- [libwallaby](https://github.com/kipr/libwallaby): libkipr, the hardware API
  botui and student programs use.
- [Wombat-Firmware](https://github.com/kipr/Wombat-Firmware): the co-processor
  firmware the Factory screen flashes.
- The [KIPR Development Toolkit](https://github.com/kipr/KIPR-Development-Toolkit)
  has the Wombat Developer Manual.
