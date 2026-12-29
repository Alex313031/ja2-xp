"""Access to the running game, used by the scenarios. Runs inside of gdb.

The game stands still while a scenario works, frames() and seconds() let it
go on. Between two frames all functions of the game can be called.
"""
import os
import re
import signal
import threading
import time
from pathlib import Path

import gdb

SOURCE = Path(__file__).resolve().parent.parent.parent / 'src'
WORK = os.environ['JA2_TEST_WORK']      # folder of this test
DEMO = os.environ['JA2_TEST_VERSION'] == 'demo'
FRAMES_PER_SECOND = 50                  # see guiDriverFrameTime in driver.c

GRID = 160                              # tiles in one row of a map
HAND, SECOND_HAND, BIG_POCKET, SMALL_POCKET = 5, 6, 7, 11    # inventory slots

_name_cache = {}
_defines = {}


def full_only(test):
    """Mark for tests which the demo has no data for"""
    return test


def demo_only(test):
    return test


class Stop(Exception):
    """The test cannot go on"""


class Dead(Stop):
    """The soldier of the test died"""


def say(*text):
    print(*text)
    gdb.flush()


def fail(*text):
    say('FAIL', *text)


def check(condition, *text):
    if not condition:
        fail(*text)
    return bool(condition)


# --- Values and functions of the game ---

def value(expression):
    return gdb.parse_and_eval(expression)


def v(expression):
    """A value of the game as a number"""
    return int(value(expression))


def _define(name):
    """The value of a #define in the headers, gdb does not know them"""
    if not _defines:
        for path in SOURCE.rglob('*.[ch]'):
            for match in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+([^\r\n]+)',
                                     path.read_text(errors='replace'), re.M):
                # Headers win over definitions in single modules
                if path.suffix == '.h' or match[1] not in _defines:
                    _defines[match[1]] = re.split(r'//|/\*', match[2])[0].strip()
    if name not in _defines:
        return None
    return v(re.sub(r'[A-Za-z_]\w*', lambda m: str(_define(m[0])) if m[0] in _defines else m[0], _defines[name]))


def const(name):
    """A constant of the game, None if this version does not have it"""
    if name not in _name_cache:
        try:
            _name_cache[name] = v(name)
        except gdb.error:
            _name_cache[name] = _define(name)
    return _name_cache[name]


def put(expression, number):
    gdb.execute('set variable %s=%s' % (expression, number))


def call(expression):
    """Calls a function, returns its result as a number (None for void)"""
    result = _guard(lambda: value(expression), 'call of ' + expression)
    if result is None or result.type.strip_typedefs().code == gdb.TYPE_CODE_VOID:
        return None
    return int(result)


def flag(expression):
    """Calls a function that returns a BOOLEAN"""
    return call(expression) & 0xff != 0


def text(expression):
    """A 2 byte string of the game"""
    address, result = v('(unsigned long)(%s)' % expression), ''
    while len(result) < 2000:
        c = v('*(unsigned short*)%d' % address)
        if not c:
            return result
        result += chr(c)
        address += 2
    return result


def wide(string):
    """Address of a new 2 byte string"""
    address = v('(unsigned long)calloc(%d,2)' % (len(string) + 1))
    for i, c in enumerate(string):
        put('((unsigned short*)%d)[%d]' % (address, i), ord(c))
    return '((unsigned short*)%d)' % address


# --- Time ---

def _guard(action, what, limit=60):
    """Runs the game, reports a hang (no progress) or a crash"""
    pid = gdb.selected_inferior().pid
    hung = []

    def interrupt():
        hung.append(1)
        os.kill(pid, signal.SIGINT)
    timer = threading.Timer(limit, interrupt)
    timer.start()
    try:
        result = action()
    except gdb.error as error:
        result, message = None, str(error)
    else:
        message = ''
    timer.cancel()
    if gdb.selected_inferior().pid == 0:
        fail('game ended:', what)
        raise Stop
    at_stop = gdb.newest_frame().name() == 'DriverStop'
    if hung or not at_stop:
        fail('HANG:' if hung else 'CRASH:', what, message.split('\n')[0])
        say(gdb.execute('backtrace 14', to_string=True))
        raise Stop
    if 'while in a function called from GDB' in message:
        # The function came back to the main loop of the game, assertions do that
        fail('ENDED:', what)
        say(gdb.execute('backtrace 14', to_string=True))
        raise Stop
    if message:
        raise gdb.error(message)
    return result


class _Assertions(gdb.Breakpoint):
    """Remembers where an assertion failed, the error screen shows only the line"""
    stack = ''

    def stop(self):
        if not _Assertions.stack:
            _Assertions.stack = gdb.execute('backtrace 8', to_string=True)
        return False


def frames(count=1):
    """Runs the game for some frames. Unexpected assertions and exits stop the test"""
    put('giDriverFrames', count)
    _guard(lambda: gdb.execute('continue', to_string=True), '%d frames on screen %d' % (count, screen()),
           60 + count / 10)
    if on('ERROR_SCREEN'):
        fail('ERROR SCREEN:', value('(char*)gubErrorText').string(errors='replace'))
        say(_Assertions.stack)
        raise Stop


def program_ends(limit=20000):
    """Lets the game run until it ends by itself, True if it ended without an error"""
    for _ in range(limit // 100):
        put('giDriverFrames', 100)
        gdb.execute('continue', to_string=True)
        if not gdb.selected_inferior().pid:
            return v('$_exitcode') == 0
        if gdb.newest_frame().name() != 'DriverStop':
            fail('CRASH:', gdb.execute('backtrace 14', to_string=True))
            raise Stop
    return False


def seconds(time_in_game):
    frames(max(1, int(time_in_game * FRAMES_PER_SECOND)))


def wait(condition, limit=20, step=5):
    """Runs the game until the condition is true, at most limit seconds in the game"""
    for _ in range(int(limit * FRAMES_PER_SECOND / step) + 1):
        if condition():
            return True
        frames(step)
    return False


# --- Input ---

def move(x, y):
    call('DriverMouse(%d,%d)' % (x, y))
    frames(3)


def click(x, y, button=1):
    move(x, y)
    call('DriverButton(%d,1)' % button)
    frames(4)
    call('DriverButton(%d,0)' % button)
    frames(4)


def rclick(x, y):
    click(x, y, 3)


def key(name, *modifiers):
    for k in modifiers + (name,):
        if not call('DriverKey("%s",1)' % k):
            raise Stop('unknown key ' + k)
        frames(2)
    for k in (name,) + modifiers[::-1]:
        call('DriverKey("%s",0)' % k)
        frames(2)


def type_text(string):
    for c in string:
        key('Space' if c == ' ' else c)


def press(button):
    """Clicks a button of the button system, given by its number"""
    area = 'ButtonList[%d]->Area.' % button
    click((v(area + 'RegionTopLeftX') + v(area + 'RegionBottomRightX')) // 2,
          (v(area + 'RegionTopLeftY') + v(area + 'RegionBottomRightY')) // 2)


def region(expression, button=1):
    """Clicks into a mouse region"""
    area = expression + '.'
    click((v(area + 'RegionTopLeftX') + v(area + 'RegionBottomRightX')) // 2,
          (v(area + 'RegionTopLeftY') + v(area + 'RegionBottomRightY')) // 2, button)


def screenshot(name):
    call('DriverScreenshot("%s/%s.bmp")' % (WORK, name))


# --- Screens ---

def screen():
    return v('guiCurrentScreen')


def on(name):
    return screen() == const(name)


def screen_name(number=None):
    return str(value('(enum ScreenTypes)%d' % (screen() if number is None else number)))


def answer(yes=True):
    """Closes a message box. The answer is True, False or 'lie'"""
    if not on('MSG_BOX_SCREEN'):
        return
    questions = 'MSG_BOX_FLAG_YESNO', 'MSG_BOX_FLAG_YESNOCONTRACT', 'MSG_BOX_FLAG_YESNOLIE'
    if any(v('gMsgBox.usFlags') & const(name) for name in questions):
        result = {True: 'MSG_BOX_RETURN_YES', False: 'MSG_BOX_RETURN_NO', 'lie': 'MSG_BOX_RETURN_LIE'}[yes]
    else:
        result = 'MSG_BOX_RETURN_OK'
    put('gMsgBox.bHandled', const(result))
    frames(10)


def no_help():
    """No help screens"""
    put('gGameSettings.fHideHelpInAllScreens', 1)
    put('gHelpScreen.usHasPlayerSeenHelpScreenInCurrentScreen', 0)


# --- Start of the program and of a game ---

def start_program():
    log = os.path.join(WORK, 'game.log')
    for command in ('set pagination off', 'set confirm off', 'set breakpoint pending on', 'set print address off',
                    'handle SIGINT stop nopass', 'handle SIGPIPE nostop pass', 'set debuginfod enabled off',
                    'set exec-wrapper env LD_PRELOAD=' + os.environ['JA2_TEST_PRELOAD'],
                    'set args %s >>%s 2>&1' % (gdb.parameter('args'), log),
                    # Always the same random numbers
                    'tbreak SGPsrand', 'run'):
        gdb.execute(command, to_string=True)
    put('uiSeed', os.environ.get('JA2_TEST_SEED', '1'))
    gdb.Breakpoint('DriverStop').silent = True
    _Assertions('_FailMessage')
    gdb.execute('continue', to_string=True)
    if gdb.selected_inferior().pid == 0:
        raise Stop('the game did not start, see game.log')


def main_menu():
    for _ in range(60):
        if on('MAINMENU_SCREEN') and v('guiSplashFrameFade') == 0 and v('gfMainMenuScreenEntry') == 0:
            frames(10)
            return
        key('Escape')
        frames(10)
    raise Stop('no main menu, screen ' + screen_name())


def save(slot=1, name='test'):
    """Saves the game like DoQuickSave(), but into any slot"""
    # The game does not accept keys while the interface is locked, for example when somebody speaks
    if not wait(lambda: not v('gfDisableRegionActive') and not v('gfUserTurnRegionActive'), 90):
        fail('the interface stays locked')
    put('guiPreviousOptionScreen', screen())
    return flag('SaveGame(%d,%s)' % (slot, wide(name)))


def load(slot=1):
    """Loads a saved game from the main menu, ends on the tactical or map screen"""
    main_menu()
    put('gGameSettings.bLastSavedGameSlot', slot)
    put('gfLoadGameUponEntry', 1)
    press(v('iMenuButtons[1]'))
    if not wait(lambda: (on('GAME_SCREEN') or on('MAP_SCREEN')) and v('gfProgramIsRunning'), 60):
        raise Stop('the saved game was not loaded, screen ' + screen_name())
    no_help()
    seconds(3)


def begin_load(slot):
    """Loads a game like load(), but stops when all values are read and before the game goes on"""
    main_menu()
    put('gGameSettings.bLastSavedGameSlot', slot)
    put('gfLoadGameUponEntry', 1)
    stop = gdb.Breakpoint('LoadSavedGame', internal=True)
    press_only = v('iMenuButtons[1]')
    # press() would report the stop as a crash
    area = 'ButtonList[%d]->Area.' % press_only
    call('DriverMouse(%d,%d)' % (v(area + 'RegionTopLeftX') + 9, v(area + 'RegionTopLeftY') + 9))
    frames(3)
    call('DriverButton(1,1)')
    frames(4)
    call('DriverButton(1,0)')
    put('giDriverFrames', 2000)
    gdb.execute('continue', to_string=True)
    stop.delete()
    if gdb.newest_frame().name() != 'LoadSavedGame':
        raise Stop('loading did not begin, screen ' + screen_name())
    gdb.execute('finish', to_string=True)


def end_load():
    """Lets the game go on after begin_load()"""
    put('giDriverFrames', 5)
    _guard(lambda: gdb.execute('continue', to_string=True), 'end of loading')
    if not wait(lambda: (on('GAME_SCREEN') or on('MAP_SCREEN')) and v('gfProgramIsRunning'), 60):
        raise Stop('the saved game was not loaded, screen ' + screen_name())
    no_help()
    seconds(3)


def restart():
    """Ends the program and starts it again"""
    gdb.execute('kill', to_string=True)
    gdb.execute('delete', to_string=True)
    start_program()


def new_game():
    """Starts a new game with the default options, ends in the laptop (demo: in the first sector)"""
    main_menu()
    no_help()
    press(v('iMenuButtons[0]'))
    wait(lambda: on('GAME_INIT_OPTIONS_SCREEN'))
    frames(20)
    press(v('guiGIODoneButton'))
    start = 'GAME_SCREEN' if DEMO else 'LAPTOP_SCREEN'
    for _ in range(100):
        if on(start):
            break
        if on('MSG_BOX_SCREEN'):
            answer()
        elif on('INTRO_SCREEN'):
            key('Escape')
        elif DEMO:
            key('Return')       # the welcome page
        frames(25)
    else:
        screenshot('end')
        raise Stop('no new game, screen ' + screen_name())
    no_help()
    seconds(3)


# --- Map screen and game time ---

def day_hour():
    return v('guiDay'), v('guiHour')


def map_screen():
    """Goes to the map screen"""
    if on('GAME_SCREEN'):
        call('LeaveTacticalScreen(MAP_SCREEN)')
    elif on('LAPTOP_SCREEN'):
        if v('fNewMailFlag'):
            click(326, 235)
            seconds(1)
        click(66, 392)          # "Shut Down"
    if not wait(lambda: on('MAP_SCREEN'), 20):
        fail('no map screen, but', screen_name())
        return False
    seconds(1.5)
    return True


def pass_time(minutes, each=None):
    """Lets game time pass on the map screen like a player would, with the highest speed.

    Message boxes are answered with yes. each() is called regularly, a true
    result ends the waiting. Returns True if the time has passed.
    """
    end = v('guiGameClock') + minutes * 60
    last, stopped = 0, 0
    while v('guiGameClock') < end:
        now = v('guiGameClock')
        stopped, last = (0 if now > last else stopped + 1), now
        if stopped > 20 and not any(m(i, 'bActive') and m(i, 'bLife') for i in range(20)):
            return False        # without mercs the game does not let time pass
        if stopped > 200:
            screenshot('stuck')
            fail('STUCK: time does not pass, screen', screen_name(), 'day', *day_hour(), 'paused', v('gfGamePaused'),
                 'locked', v('gfLockPauseState'), v('guiLockPauseStateLastReasonId'))
            raise Stop
        if each and each():
            return False
        if on('MSG_BOX_SCREEN'):
            answer()
        elif not on('MAP_SCREEN') or v('gfPreBattleInterfaceActive'):
            return False
        elif not v('gfTimeCompressionOn') or v('gfGamePaused') or v('giTimeCompressMode') < const('TIME_COMPRESS_5MINS'):
            call('RequestIncreaseInTimeCompression()')
            left = end - now
            for level, speed in (('TIME_COMPRESS_60MINS', 7200), ('TIME_COMPRESS_30MINS', 3600),
                                 ('TIME_COMPRESS_5MINS', 0)):
                if left > speed and v('giTimeCompressMode'):
                    call('SetGameTimeCompressionLevel(%s)' % level)
                    break
            frames(10)
        else:
            frames(5)
    return True


def sector(name):
    """Coordinates of a sector: 'A9' -> 9, 1"""
    return int(name[1:]), ord(name[0]) - 64


# --- Soldiers ---

def merc(number):
    return 'Menptr[%d]' % number


def m(number, field):
    return v('Menptr[%d].%s' % (number, field))


def mercs():
    """Numbers of the living mercs in the sector"""
    return [i for i in range(20) if m(i, 'bActive') and m(i, 'bInSector') and m(i, 'bLife') > 0
            and m(i, 'ubBodyType') < 4 and on_map(m(i, 'sGridNo'))]


def on_map(grid):
    return 0 < grid < GRID * GRID


def team(number):
    """Numbers of the living soldiers of another team in the sector"""
    return [i for i in range(20, 156) if m(i, 'bActive') and m(i, 'bInSector') and m(i, 'bLife') > 0
            and m(i, 'bTeam') == number]


def heal(number):
    s = merc(number)
    put(s + '.bLifeMax', max(80, m(number, 'bLifeMax')))
    put(s + '.bLife', m(number, 'bLifeMax'))
    for field, x in (('bBreath', 100), ('bBreathMax', 100), ('sBreathRed', 0), ('bBleeding', 0), ('bActionPoints', 100),
                     ('bCollapsed', 0)):
        put('%s.%s' % (s, field), x)


def give(number, slot, item, count=1):
    """Puts a new item into a slot, None if this version does not have it"""
    item = const(item) if isinstance(item, str) else item
    if item is None:
        return None
    target, old = '%s.inv[%d]' % (merc(number), slot), m(number, 'inv[%d].usItem' % slot)
    call('(void)memset(&%s,0,sizeof(OBJECTTYPE))' % target)
    if item:
        call('CreateItems(%d,100,%d,&%s)' % (item, count, target))
    # The interface does this too, for example it ends the burst mode
    call('HandleTacticalEffectsOfEquipmentChange(&%s,%d,%d,%d)' % (merc(number), slot, old, item))
    return item


def new_object(item, condition=100):
    """Address of a new item that belongs to nobody"""
    address = '((OBJECTTYPE*)%d)' % v('(unsigned long)calloc(1,sizeof(OBJECTTYPE))')
    call('CreateItem(%d,%d,%s)' % (const(item) if isinstance(item, str) else item, condition, address))
    return address


def busy(number=None):
    """True while an attack or an animation that locks the soldier is going on"""
    return (v('gTacticalStatus.ubAttackBusyCount') or v('gubElementsOnExplosionQueue')
            or number is not None and (m(number, 'fInNonintAnim') or m(number, 'fRTInNonintAnim'))) != 0


def settle(name, number=None, limit=25):
    """Waits until an action is over, reports it if it never ends"""
    seconds(2)
    for _ in range(4):
        over = wait(lambda: on('MSG_BOX_SCREEN') or not busy(number), limit)
        if not on('MSG_BOX_SCREEN'):
            break
        answer(False)
        seconds(1)
    if number is not None and not on_map(m(number, 'sGridNo')):
        raise Dead('soldier %d is not on the map any more after %s, life %d' % (number, name, m(number, 'bLife')))
    if over and on('GAME_SCREEN'):
        return True
    fail('STUCK', name, 'busy', v('gTacticalStatus.ubAttackBusyCount'), 'screen', screen_name(),
         'animation', m(number, 'usAnimState') if number is not None else '-')
    put('gTacticalStatus.ubAttackBusyCount', 0)
    if number is not None:
        put(merc(number) + '.fInNonintAnim', 0)
        put(merc(number) + '.fRTInNonintAnim', 0)
    return False


def stance(number, height):
    """6 standing, 3 crouched, 1 lying"""
    call('ChangeSoldierStance(&%s,%d)' % (merc(number), height))
    seconds(1.8)
