# Fixed bugs of the original source

Only critical bugs are fixed: crashes, hangs, memory errors, corrupt saves and blocked progress.
Everything else that was found is listed in [KNOWN_ISSUES.md](KNOWN_ISSUES.md) and still behaves like in 1999.
Paths are relative to `ja2/Build/`, `SGP/` means `Standard_Gaming_Platform/`.

## Crashes and wrong memory access

| Where | Symptom and cause | Fix |
|---|---|---|
| `SaveLoadScreen.c`, loading and saving the slot list | `memset( &pSaveGameHeader, … )` cleared 432 bytes of the stack instead of the header | Clear the header |
| `TileEngine/Explosion_Control.c`, `SaveExplosionTableToSaveGameFile`, `LoadExplosionTableFromSavedGameFile` | The explosion queue counter has 1 byte, but 4 were read and written. Loading overwrote the 3 bytes behind it | Go through a 4 byte variable, the file stays the same |
| `TileEngine/worlddef.c`, `RecompileLocalMovementCosts` and variants | Signed grid number, so negative numbers at the map edge passed the check and wrote before `gubWorldMovementCosts` | Unsigned like its name says, the existing check now works |
| `Tactical/opplist.c`, `DecayIndividualOpplist` | Loop ran past the end of `bOppList` | Loop ends with the array |
| `TacticalAI/DecideAction.c`, red alert | `inv[ -1 ]` was read for enemies without a long range weapon | Use item 0 (nothing), the same result as in 1999 |
| `Tactical/Interface_Dialogue.c`, giving an item to an NPC | The dialogue queue kept a pointer to a local variable | The item is copied to `gPendingApproachObject` |
| `SGP/vobject_blitters.c`, `Blt8BPPDataTo16BPPBufferOutlineShadowClip` | With clipping at the top a pixel value was used as run length | All blitters share one decoder now, it skips correctly |
| `SGP/vobject_blitters.c`, `Blt8BPPDataTo16BPPBufferTransShadowZNBObscuredClip` | Line flag used without a start value | Set from the first line |
| `TileEngine/renderworld.c`, blitters for wide objects | The table with the Z values per strip was read past its end | Stop at the last strip |
| `SGP/LibraryDataBase.c`, `OpenFileFromLibrary` | The list of open files grew by a number of bytes instead of elements, the new part was not cleared | Correct size, new part cleared |
| `SGP/LibraryDataBase.c`, `InitializeLibrary`, `GetLibraryFileTime` | Memory and file handles were lost after errors | Release them |
| `SGP/FileMan.c` `FilePrintf`, `SGP/Debug.c` `String`, assert texts | Long texts were written past the end of the buffers | Limited to the buffer size |
| `Utils/Text_Input.c` | Text typed by the player was used as format string, `%` could crash the game | Printed with `%s` |
| All callers of `swprintf` and similar functions | No limit for the length of the text | The buffer size is passed (see [PORTING.md](PORTING.md)) |
| `Utils/Cinematics.c`, `SmkCloseFlic` | A missing video, or one that had already ended, was closed again (`Intro.c`) | The state is checked first |
| `Strategic/Creature_Spreading.c`, `InitCreatureQuest` | Wrong constants (`DRASSEN_MINE` = 23 instead of `MINE_DRASSEN` = 1) read far past the table of the six mines. Random memory decided which mines the creatures can infest | Right constants |
| `Credits.c`, `GetAndHandleCreditCodeFromCodeString` | Text colours were read as 4 bytes into variables of 1 byte, which overwrote the variables behind them | Read into a proper variable first |
| Personality test (`Laptop/IMP_*.c`) | One character was measured through the address of a temporary value | Measure a proper string |
| Texts of all languages except English, `gzLateLocalizedString` | The last text ("ceramic plates have been smashed") was missing, the game read past the table when a bullet destroyed them | Added |
| `Utils/_DutchText.c`, `pPersonnelScreenStrings` | One text was missing, the ones behind it were wrong and the last one was outside of the table | Added |
| `Utils/_RussianText.c`, `pTacticalPopupButtonStrings` | A missing comma made one text out of two, with the same result | Comma added |
| `Utils/_FrenchText.c`, `_ItalianText.c`, two texts about money for an NPC | Name and amount in the wrong order, the amount was used as address of a text | Right order |
| `Utils/_GermanText.c`, "has been recruited" | Showed a number of a squad that is not passed | Right text |
| `Utils/_PolishText.c`, militia training message | `%d% lojalności` read a parameter that does not exist | `%%` |

## Hangs

| Where | Symptom and cause | Fix |
|---|---|---|
| `SGP/video.c`, screen updates | DirectDraw calls were repeated until they succeeded, also for errors that never end | No DirectDraw, rectangles are clipped |

## Wrong decisions

| Where | Symptom and cause | Fix |
|---|---|---|
| `SGP/FileMan.c`, free disk space | The 32 bit value overflowed on disks with more than 4 GB, the game could refuse to save | Limited to the largest value |

## Demo only

| Where | Symptom and cause | Fix |
|---|---|---|
| `Utils/Multi_Language_Graphic_Utils.h` | The values `MLG_COLLAGE` and `MLG_AVAILABLE` were missing, the demo could not be compiled | Added |

## Languages and special versions

| Where | Symptom and cause | Fix |
|---|---|---|
| `Utils/_Ja25EnglishText.c` | The texts added in the Gold version only exist in English and German, the other languages could not be linked | They use the English texts |
| `Editor/Editor_Taskbar_Utils.c` | The editor wrote the width of the selection into a text constant, which crashes on current systems | Own buffer |
