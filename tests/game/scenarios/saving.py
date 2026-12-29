"""Saving and loading: everything has to be the same afterwards"""
import os
import re

import gdb

import state
from game import *

# The demo does not allow saving on the map
PLACES = ('sector',) if DEMO else ('sector', 'map')


def _quick_save():
    put('guiPreviousOptionScreen', screen())
    return flag('DoQuickSave()')


def _loaded():
    return v('gubSaveGameLoc') != 200 and (on('GAME_SCREEN') or on('MAP_SCREEN'))


def in_sector():
    """Hurt mercs, items on the ground, armed bombs, smoke, light, open quests"""
    who = mercs()
    for i, slot in ((0, BIG_POCKET), (1, HAND), (2, SECOND_HAND)):
        put(merc(who[min(i, len(who) - 1)]) + '.bBleeding', 5)
        give(who[0], slot, 'TNT' if i else 'C7')
    grid = m(who[0], 'sGridNo')
    for i, item in enumerate(('C7', 'HAND_GRENADE', 'FIRSTAIDKIT', 'TNT')):
        if const(item) is not None:
            call('AddItemToPool(%d,%s,1,0,0,0)' % (grid - GRID * 3 + i, new_object(item, 60 + i)))
    call('ArmBomb(&%s.inv[5],50)' % merc(who[0]))
    call('NewSmokeEffect(%d,%d,0,%d)' % (grid - 10, const('TEARGAS_GRENADE'), who[0]))
    call('NewLightEffect(%d,%d)' % (grid - 12, const('LIGHT_FLARE_MARK_1')))
    call('StartQuest(1,9,1)')
    call('SetFactTrue(50)')
    seconds(1)
    state.roundtrip('sector')
    state.roundtrip('again')


def in_combat():
    """In turn-based combat, on the turn of the player"""
    call('EnterCombatMode(gbPlayerNum)')
    wait(lambda: v('gTacticalStatus.ubCurrentTeam') == 0 and not on('MSG_BOX_SCREEN'), 40)
    seconds(1)
    put(merc(mercs()[0]) + '.bActionPoints', 7)
    call('ChangeSoldierStance(&%s,1)' % merc(mercs()[-1]))
    seconds(2)
    before = v('gTacticalStatus.uiFlags') & (const('TURNBASED') | const('INCOMBAT'))
    state.roundtrip('combat')
    check(v('gTacticalStatus.uiFlags') & (const('TURNBASED') | const('INCOMBAT')) == before, 'combat is over')
    key('d')                        # end of the turn
    check(wait(lambda: v('gTacticalStatus.ubCurrentTeam') == 0, 90), 'the turn of the others does not end')


def flying_grenade():
    """While a grenade flies and explodes, twice"""
    who = mercs()[0]
    for item, moment in (('HAND_GRENADE', 60), ('HAND_GRENADE', 90)):
        if not give(who, HAND, item):
            item = 'MINI_GRENADE'
            give(who, HAND, item)
        call('HandleItem(&%s,%d,0,%s.inv[5].usItem,1)' % (merc(who), m(who, 'sGridNo') - 10, merc(who)))
        wait(lambda: any(v('ObjectSlots[%d].fAllocated' % i) for i in range(5)), 10, 1)
        frames(moment // 10)
        check(save(3, 'grenade'), 'saving')
        restart()
        load(3)
        settle('grenade after loading', who)


def quick_keys():
    """Quick save and quick load with the keys, in a sector and on the map"""
    for place in PLACES:
        if place == 'map' and not map_screen():
            return
        here = screen()
        key('s', 'Left Alt')
        for _ in range(4):
            if on('MSG_BOX_SCREEN'):
                answer()
            seconds(1)
        path = os.path.join(WORK, 'user/SavedGames')
        check(os.path.exists(path + '/QuickSave.sav') or os.listdir(path), 'no quick save in', place, os.listdir(path))
        before = v('guiGameClock')
        put('gubSaveGameLoc', 200)
        key('l', 'Left Alt')
        check(wait(lambda: _loaded() and screen() == here, 40),
              'quick load in', place, 'ends on', screen_name())
        seconds(3)
        check(abs(v('guiGameClock') - before) < 120, 'the time is wrong')


def quick_load_inventory():
    """Quick load with the key while the inventory of a merc is open"""
    check(_quick_save(), 'saving')
    who = mercs()[0]
    call('SelectSoldier(%d,0,1)' % who)
    frames(10)
    put('gbNewPanel', const('SM_PANEL'))
    put('gubNewPanelParam', who)
    put('gfSwitchPanel', 1)
    frames(20)
    check(v('gsCurInterfacePanel') == const('SM_PANEL') and v('gpSMCurrentMerc->ubID') == who, 'the inventory is not open')
    put('gubSaveGameLoc', 200)
    key('l', 'Left Alt')
    check(wait(_loaded, 40), 'not loaded, screen', screen_name())
    seconds(3)


def save_screen():
    """The screen for saving and loading, with real clicks"""
    for place in PLACES:
        if place == 'map' and not map_screen():
            return
        here = screen()
        key('s', 'Left Ctrl')
        check(wait(lambda: on('SAVE_LOAD_SCREEN'), 10), 'no save screen from', place, screen_name())
        seconds(1)
        screenshot('saving_' + place)
        region('gSelectedSaveRegion[%d]' % (5 if place == 'map' else 4))
        seconds(1)
        type_text('test')
        key('Return')
        seconds(1)
        for _ in range(3):
            answer()
            seconds(1)
        check(wait(lambda: screen() == here, 20), 'saving on', place, 'ends on', screen_name())
        seconds(2)
        key('l', 'Left Ctrl')
        check(wait(lambda: on('SAVE_LOAD_SCREEN'), 10), 'no load screen from', place, screen_name())
        seconds(1)
        screenshot('loading_' + place)
        region('gSelectedSaveRegion[%d]' % (5 if place == 'map' else 4))
        seconds(1)
        press(v('guiSlgSaveLoadBtn'))
        seconds(1)
        for _ in range(3):
            answer()
            seconds(1)
        check(wait(lambda: screen() == here and v('gfProgramIsRunning'), 40), 'loading on', place, 'ends on', screen_name())
        seconds(3)


def _memory():
    with open('/proc/%d/status' % gdb.selected_inferior().pid) as status:
        return int(re.search(r'VmRSS:\s+(\d+)', status.read())[1]) // 1024


def _many_loads(count):
    used = []
    for _ in range(count):
        put('gubSaveGameLoc', 200)
        if on('GAME_SCREEN'):
            call('LeaveTacticalScreen(GAME_SCREEN)')     # like the key does
        call('DoQuickLoad()')
        if not wait(_loaded, 60):
            raise Stop('not loaded, screen ' + screen_name())
        seconds(2)
        used.append(_memory())
    say('memory in MB', used)


def many_loads():
    """Loads one game again and again without leaving the program"""
    check(_quick_save(), 'saving')
    _many_loads(25)
    check(len(mercs()) > 0, 'no mercs')
    state.roundtrip('after_many')


def many_loads_map():
    """The same on the map screen"""
    if map_screen():
        check(_quick_save(), 'saving')
        _many_loads(25)


def _damaged(part, parts=4):
    """Shortened and changed files: a message is fine, a crash is not"""
    folder = os.path.join(WORK, 'user/SavedGames')
    check(save(4, 'complete'), 'saving')
    name = max((os.path.join(folder, n) for n in os.listdir(folder)), key=os.path.getmtime)
    data = open(name, 'rb').read()
    total = 24
    for i in range(part, total, parts):
        size = len(data) * i // total
        with open(name, 'wb') as file:
            file.write(data[:size])
        restart()
        main_menu()
        put('gGameSettings.bLastSavedGameSlot', 4)
        put('gfLoadGameUponEntry', 1)
        press(v('iMenuButtons[1]'))
        wait(lambda: on('MSG_BOX_SCREEN') or on('GAME_SCREEN') or on('MAP_SCREEN'), 15)
        say('size', size, 'of', len(data), 'screen', screen_name())
        if size:
            check(on('MSG_BOX_SCREEN'), 'no message about a damaged file of size', size)
            key('Return')
            check(wait(lambda: on('MAINMENU_SCREEN'), 10), 'no main menu after a damaged file of size', size)


def damaged_1():
    """Shortened saved games"""
    _damaged(0)


def damaged_2():
    """Shortened saved games"""
    _damaged(1)


def damaged_3():
    """Shortened saved games"""
    _damaged(2)


def damaged_4():
    """Shortened saved games"""
    _damaged(3)
