# FS1 Enhanced (the launcher)

`FS1 Enhanced.exe` starts `fs1-enhanced` with the options chosen in its window. It is built with
[wxWidgets](https://www.wxwidgets.org/) 3.2 from the platform's own controls and follows the launcher of
Aces of the Pacific Enhanced.

## The window

The window shows the game's files and **Play**. Everything else is under the **Game settings** menu: each item
shows its page in the window in place of the main one, with **Apply** (keeps the changes and saves them in
`settings.ini`) and **Cancel** or Esc (goes back without them); the menu is greyed out while a page is open. The
window keeps the same width on every page (Key bindings is wider) and only its height changes.

* **Game files** (the main page)
  * **Disk image**: the 160K PC disk image of Microsoft Flight Simulator 1.05 (`.ima` / `.img`, 163840 bytes).
    Default: the first one in the launcher's folder or its `original` folder. Left empty, the game looks
    beside itself and in `original/` as it always does.
  * **Program**: `fs1-enhanced.exe` (default: beside the launcher). **Play** stays greyed out until the program
    is there and the disk image, if one is named, is a disk image.
* **Game settings > Flight**
  * **Start location** (`--start N`): one of the game's ten *user modes*, presets of position, altitude, time
    and weather held on the disk and normally recalled in the editor (Esc, the User mode field). The game
    recalls the chosen one as soon as the start-up menus (A, B) are over. The first entry, Meigs Field, is the
    game's own start and passes nothing. The labels come from the positions the presets hold (Chicago, Los
    Angeles, Seattle, New York / Boston, the 1917 war scenery); the tooltip names the user mode number.
* **Game settings > Graphics**
  * **Line width** (`--line-width`, default 2): thickness of the sharp 3D view's lines in window pixels, 0 =
    hairlines.
  * **Smooth motion** (default on; off = `--smooth off`): the game draws its 3D view about five times a second;
    smooth motion moves the view on at every display frame between the last two pictures the game drew (one game
    picture late), off shows each picture until the next. The simulation is the same either way.
  * **Start on the RGB monitor** (`--rgb`); F11 in the game cycles sharp, composite and RGB.
* **Game settings > Sound**
  * **Sound**: off starts the game with `SDL_AUDIO_DRIVER=dummy`.

## Game settings > Key bindings

The menu's **Game settings > Key bindings…** shows the game's keys in the window in place of the launcher: one button per
action, on one tab per group: Flying (elevator, ailerons, rudder, centre, trim, brakes, gear, slew), Throttle, flaps and engine
(the five throttle keys, the five flap settings, carburettor heat, lights), Instruments and radios (heading gyro,
altimeter, COM, NAV, OBI, transponder, decrease / increase) and War mode and game (guns, bomb, status line, pause,
restart), with "Keys that keep their job" below the tabs. Click a button and press the new key (Esc cancels, **No key** leaves the action without one); a key
already used by another action asks first and takes it from that one. Keys that differ from the game's own are
shown in bold. **Default** puts every key back, **Apply** keeps the keys (saved in `settings.ini`, section `Keys`)
and **Cancel** or Esc goes back without changing them.

Keys are the keyboard's places, whatever its layout. The game doesn't tell the arrows, Home, End, Page Up, Page
Down, Insert and Delete from the keypad's keys, so they are one key here too, and it reads keys on their own (no
Shift, Ctrl or Alt combinations). "Keys that keep their job" lists the ones that can't be changed: 1 - 5 and 0
(magnetos), Esc and Enter (the editor), Num Lock and Scroll Lock (radar, view direction), Left Shift + keypad
(view direction), Alt (slew), Tab, Ctrl+Alt+Del, F11 and F12.

The actions not on their default keys are passed to the game as `--keys name=0xCODE,...` (XT scancodes, 0 = no
key). The game sends a bound key as the action's own key while it flies, so the original code sees its original
keys; the start-up menus and the editor get the keys as they are.

Settings are kept in `%APPDATA%\FS1 Enhanced\settings.ini` (`~/.config/fs1-enhanced` on Linux). A disk image or
program left at its default is stored empty, so it follows the launcher if the folder moves.

## Building

Needs CMake 3.24, a C++17 compiler and wxWidgets 3.2 (MSYS2 `mingw64`: `mingw-w64-x86_64-wxwidgets3.2-msw`;
Debian and Ubuntu: `libwxgtk3.2-dev`). The main project builds it beside `fs1-enhanced.exe` by default
(`-DFS1_LAUNCHER=OFF` leaves it out). On Windows the build copies the DLLs the launcher needs beside it
(`copy_dlls.cmake`); keep them with the `.exe` in a release.

## Files

`app.cpp` the application, `launcher.cpp/.h` the window (the main page with the game files, the Flight, Graphics, Sound and Key
bindings pages) and the About box, `keys.cpp/.h`
the game's actions and their keys, their names and the "Press new key" prompt, `game.cpp/.h` the disk check, the start
locations table and starting the game, `settings.cpp/.h` `settings.ini`, `icon.cpp/.h` the icon drawn in code
(`make_icon.py` writes the same drawing to `app.ico`), `app.rc`, `app.manifest`, `version.h`, `copy_dlls.cmake`.

More options (smooth frame rate, gamepad) are added as the game gets them (PLAN.md S3.2, S4, S5.1).
