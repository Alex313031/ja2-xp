# Deleted files of the original source

Names as in the original. Paths starting with `SGP/` mean `Standard Gaming Platform/`.

| File | Reason |
|---|---|
| `SGP/ddraw.h`, `ddraw.lib`, `dsound.h` | DirectX SDK, replaced by SDL2 |
| `SGP/DirectX Common.c/.h` | Error messages for DirectX return codes only |
| `SGP/Mss.h`, `Mss-old.h`, `mss32.lib` | Miles Sound System (proprietary), replaced by SDL2 audio |
| `SGP/SMACK.H`, `RAD.H`, `SMACKW32.LIB`, `ja2/Build/Utils/RADMAL.I`, `RADMALW.I` | Smacker video library (proprietary) |
| `SGP/ExceptionHandling.cpp/.h` | Windows crash reports (C++ and x86 assembler), was disabled in the original |
| `SGP/RegInst.c/.h`, `Install.c/.h` | Windows registry access, the game stores nothing there |
| `SGP/WinFont.c/.h` | Windows fonts, only used by the Taiwanese version (`WINFONTS` is not defined) |
| `SGP/DbMan.c/.h` | Old database manager, not used by JA2 (replaced by `LibraryDataBase.c`) |
| `SGP/Mutex Manager.c/.h` | Not used, all calls were commented out |
| `SGP/video_private.h` | Access to DirectDraw objects, not used |
| `SGP/Flic.c`, `flic.h` | FLIC video player, not part of the original project files |
| `SGP/Compression.c/.h`, `ZLIB.H`, `ZCONF.H` | Only used without `NO_ZLIB_COMPRESSION`, which the original always defines. The zlib library itself was missing |
| `ja2/Build/Utils/Win Util.c/.h`, `dsutil.c/.h` | Microsoft DirectSound sample code, not used |
| `ja2/Build/VtuneApi.h` | Intel VTune profiler, only used in comments |
| `*.dsp`, `*.dsw`, `*.ncb`, `*.opt` | Visual C++ 6 project files, replaced by CMake |

## Kept, but not compiled

These were not part of the original project files either:
`ja2/Build/Laptop/GunEmporium.c`, `ja2/Build/Utils/_TaiwaneseText.c`.

`Ja2_Libs.c` and `Render_Z.c` are also not compiled on their own, but included by
`LibraryDataBase.c` and `renderworld.c`.
