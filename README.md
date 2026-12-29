# ja2-cealed

The original source of Jagged Alliance 2 (1999), ported to current systems with SDL2. It stays as close to the
original as possible: same C code, same comments, same game. The demo version, the map editor and all languages of the
source are kept.

| System | State |
|---|---|
| Linux (64 bit) | Works, demo and full game |
| Windows (64 bit, MinGW-w64) | Works in Wine 11, demo and full game. Not tested on a real Windows PC yet |
| macOS | Prepared, not built or tested yet |
| Android, Web | Planned |

## What you need

- The data of the original game: a folder that contains `Data` with the `.slf` files. The source has no game data.
- CMake 3.21 or newer, Ninja, GCC or Clang, and SDL2.
  Debian and Ubuntu: `sudo apt install build-essential cmake ninja-build libsdl2-dev`

## Build and start

```
cmake --preset linux-release
cmake --build --preset linux-release
build/linux-release/bin/ja2 --datadir /path/to/game
```

`/path/to/game` is the folder that contains `Data`. For the demo use the preset `linux-release-demo`, it only works
with the data of the demo. `cmake --list-presets` shows all presets.

### For Windows, built on Linux

Needs `gcc-mingw-w64-x86-64` and the MinGW development package of SDL2 (`SDL2-devel-2.x.x-mingw.tar.gz` from the SDL
releases on GitHub). The path is the folder `x86_64-w64-mingw32` in it:

```
cmake --preset windows-release -DCMAKE_PREFIX_PATH=$HOME/mingw/SDL2-2.32.10/x86_64-w64-mingw32
cmake --build --preset windows-release
```

The result is a single file, `build/windows-release/bin/ja2.exe`. Copy it into the folder that contains `Data` and
start it. For the demo use `windows-release-demo`. With `-DCMAKE_CROSSCOMPILING_EMULATOR=/usr/bin/wine` in the first
command `ctest --test-dir build/windows-release` runs the small tests in Wine.

### Program options

| Program option | Meaning |
|---|---|
| `--datadir <folder>` | Folder that contains `Data`, only read and never changed. Default: the folder of the program, then the current one |
| `--userdir <folder>` | Folder for saved games and settings |
| `--fullscreen` | Full screen |
| `--window` | Window, this is the default. It starts with 640x480 and can be resized |
| `/NOSOUND` | No sound and music |

The map scrolls when the mouse touches the outermost pixel of the picture. In a window the mouse can slip out before it
does, the arrow keys always work.

Without `--userdir` the files are stored where SDL puts them, on Linux in `~/.local/share/ja2-cealed/`,
on Windows in `%APPDATA%\ja2-cealed\`. Saved games are the same on both.

## Build options

Give them to the first command, for example `cmake --preset linux-release -DJA2_LANGUAGE=GERMAN`.

| Option | Meaning |
|---|---|
| `JA2_LANGUAGE` | `ENGLISH`, `GERMAN`, `FRENCH`, `ITALIAN`, `DUTCH`, `POLISH` or `RUSSIAN`. It must match the game data |
| `JA2_DEMO`, `JA2_DEMO_ADS` | Demo version, and its advertisements |
| `JA2_TEST` | Test version with cheats, debug screens and the map editor. The program option `-EDITOR` starts the editor |
| `JA2_BETA`, `JA2_EDITOR` | Parts of the test version. The editor alone cannot be started without `JA2_BETA` |
| `JA2_SANITIZE` | Finds memory errors while playing, slower |

The editor needs its own graphics (`Data/Editor`), which are not part of the normal game data.
Polish and Russian letters are not shown correctly, see [KNOWN_ISSUES](docs/KNOWN_ISSUES.md).

## Tests

```
cmake --preset linux-asan
cmake --build --preset linux-asan
ctest --test-dir build/linux-asan
python3 tools/check_languages.py
```

Tests that play the real game are described in [tests/game](tests/game/README.md).

## Documentation

- [PORTING](docs/PORTING.md): what was replaced and why
- [BUGFIXES](docs/BUGFIXES.md): fixed bugs of the original
- [KNOWN_ISSUES](docs/KNOWN_ISSUES.md): bugs of the original that were left as they are
- [RENAMED_FILES](docs/RENAMED_FILES.md) and [DELETED_FILES](docs/DELETED_FILES.md)

`readme.txt` is the one of the original source release.

## License

**This is a modified version of the original software.** It was changed in 2026, the git history shows every change and its
date. The first commit is the unchanged original.

The game source is covered by [SFI_Source_Code_license_agreement.txt](SFI_Source_Code_license_agreement.txt) (no commercial use),
libsmacker by the [LGPL 2.1 or later](third_party/libsmacker/LICENSE.txt).
