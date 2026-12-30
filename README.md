Resident Evil 3: Nemesis (GameCube)
===================================

A matching decompilation of Resident Evil 3: Nemesis for the GameCube.

This repository does **not** contain the game's disc files. An existing copy of the game is required.

Supported versions:

- `GLEE08`: Rev 0 (USA)

It builds the following file:

- `main.dol`: `sha1: 5c77bbebef74a732747bfe82bc779a6a07cf038a`

All code is linked into `main.dol`; there are no RELs:

| Range (.text)             | Contents |
|---------------------------|----------|
| `0x80006760–0x8018F7E4`   | Game code (CAPCOM, built Nov 26 2002; CVS `$Id` tags name e.g. `main.c`, `snd.c`, `tmd.c`, `shi_tsk.c`) |
| `0x8018F7E4–`             | Runtime/MSL, Dolphin SDK (Jun 5 2002), MusyX, HAL sysdolphin (HSD), HVQM4, MetroTRK |

Dependencies
============

Windows
-------

On Windows, it's **highly recommended** to use native tooling. WSL or msys2 are **not** required.
When running under WSL, [objdiff](#diffing) is unable to get filesystem notifications for automatic rebuilds.

- Install [Python](https://www.python.org/downloads/) and add it to `%PATH%`.
- Download [ninja](https://github.com/ninja-build/ninja/releases) and add it to `%PATH%`.
  - Quick install via pip: `pip install ninja`

macOS
-----

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages):

  ```sh
  brew install ninja
  ```

[wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

Linux
-----

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages).

[wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

Building
========

- Clone the repository.

- Copy your game's disc image to `orig/GLEE08`.
  - Supported formats: ISO (GCM), RVZ, WIA, WBFS, CISO, NFS, GCZ, TGC
  - After the initial build, the disc image can be deleted to save space.

- Configure:

  ```sh
  python configure.py
  ```

- Build:

  ```sh
  ninja
  ```

  The last step compares `main.dol` with `config/GLEE08/build.sha1`. When it is identical to the original, it prints
  `OK`, followed by the progress percentages. If it differs, it prints `FAILED` and the build stops.

Diffing
=======

Once the initial build succeeds, an `objdiff.json` should exist in the project root.

Download the latest release from [encounter/objdiff](https://github.com/encounter/objdiff). Under project settings, set
`Project directory`. The configuration should be loaded automatically.

Select an object from the left sidebar to begin diffing. Changes to the project will rebuild automatically: changes to source
files, headers, `configure.py`, `splits.txt` or `symbols.txt`.
