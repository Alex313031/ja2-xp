# Automatic game tests

These scripts play the game without a screen and report crashes, memory errors, hangs and wrong results. They need the
data of the original game. The small tests without game data are in the folder above and run with `ctest`.

Only for Linux. Needs Python 3 and `gdb`.

## Run

```
cmake --preset linux-asan
cmake --build --preset linux-asan
cmake --build --preset linux-asan --target ja2driver
python3 tests/game/run.py full --datadir /path/to/game
```

For the demo use the preset `linux-asan-demo` and `run.py demo`.

The release build can be tested too, it only needs debug information (`-DJA2_DEMO=ON` for the demo):

```
cmake -G Ninja -B build/rel-full -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-g3
cmake --build build/rel-full
cmake --build build/rel-full --target ja2driver
python3 tests/game/run.py full --build rel-full --datadir /path/to/game
```

Some functions do not exist on their own there. A test that calls one stops with a message of the debugger
("unknown return type", "optimized out", "no symbol"), which is not a mistake of the game.

| Command | Meaning |
|---|---|
| `run.py full --list` | Show all tests |
| `run.py full combat campaign.travel --datadir …` | Only one file or one test |
| `run.py full -j 2 --datadir …` | Number of tests at the same time. Without it: one for each processor core, as long as there is 1 GB of free memory for each |
| `run.py full --seed 2 --datadir …` | Other random numbers. Without it a test always runs in the same way |
| `run.py full --proof --datadir …` | Checks the tests: all mistakes made on purpose must be found |

The results are in `build/gametest/<version>/<test>/`: `output.txt` of the test, `game.log` of the game, screenshots, and
in `user` the saved games.

## How it works

- `run.py` starts each test in its own process with its own folder for saved games. The first one, `start.new_game`,
  plays the start of a campaign. All others begin with its saved game.
- `driver.c` is loaded in front of SDL. It replaces clock, sound, window and input. Time only passes when the game draws
  the next frame, so the tests are faster than playing and can be repeated exactly.
- `game.py` runs inside of `gdb` and gives the tests access to the game: let time pass, click, press keys, read and change
  values, call functions of the game.
- `state.py` compares the whole state of a campaign before saving and after loading.
- `campaign_tools.py` plays on the map screen: travelling, battles, days of game time.
- `npc_tools.py` talks to people, gives them items, and uses single records of their dialogue files.
- Reports of bugs that are described in `docs/KNOWN_ISSUES.md` do not count (`KNOWN` in `run.py`).
- The program itself contains no code for the tests.

## A new test

Each function in `scenarios/*.py` whose name does not start with `_` is a test:

```python
from game import *

def shoot():
    """One shot at the ground"""
    who = mercs()[0]
    give(who, HAND, 'C7')
    call('HandleItem(&Menptr[%d],%d,0,C7,1)' % (who, m(who, 'sGridNo') - 8))
    settle('shot', who)                     # reports it if the shot never ends
    check(m(who, 'bLife') > 0, 'the merc died')
```

Tests can bring the game into a state that a player never reaches. Check that first before looking for a bug.
