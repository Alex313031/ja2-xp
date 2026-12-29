"""The three sectors of the demo: Demoville and the two levels below it"""
import battles as fights
from npc_tools import *


def _here():
    return v('gWorldSectorX'), v('gWorldSectorY'), v('gbWorldSectorZ')


def _below(level):
    return 'FindUnderGroundSector(1,16,%d)' % level


def _hostile():
    return team(const('ENEMY_TEAM')) + team(const('CREATURE_TEAM'))


def _stairs():
    """Tiles that lead to another level, {level: tile}"""
    found = {}
    exit_ = '((EXITGRID*)%d)' % v('(unsigned long)calloc(1,sizeof(EXITGRID))')
    for y in range(8, GRID, 16):
        for x in range(8, GRID, 16):
            grid = call('FindClosestExitGrid(&%s,%d,8)' % (merc(mercs()[0]), y * GRID + x)) & 0xffff
            if on_map(grid) and flag('GetExitGrid(%d,%s)' % (grid, exit_)):
                found.setdefault(v(exit_ + '->ubGotoSectorZ'), grid)
    return found


def _take(level):
    """The whole squad takes the stairs, with the real window"""
    stairs = _stairs()
    say('stairs of', _here(), stairs)
    if not check(level in stairs, 'no way to level', level):
        return False
    grid = stairs[level]
    for i in mercs():
        heal(i)
        stance(i, 6)
        for distance in range(1, 8):
            place = next((p for p in (grid + a + b * GRID for a in range(-distance, distance + 1)
                                      for b in range(-distance, distance + 1))
                          if on_map(p) and flag('NewOKDestination(&%s,%d,1,0)' % (merc(i), p))
                          and v('gubWorldMovementCosts[%d][0][0]' % p) < 200), None)
            if place:
                call('TeleportSoldier(&%s,%d,1)' % (merc(i), place))
                break
    seconds(1)
    call('SelectSoldier(%d,0,1)' % mercs()[0])
    call('InitSectorExitMenu(255,%d)' % grid)
    frames(10)
    if not check(v('gfInSectorExitMenu'), 'no window for the stairs, screen', screen_name()):
        return False
    screenshot('window_%d_to_%d' % (_here()[2], level))
    if not v('gExitDialog.fAllMove'):
        press(v('gExitDialog.uiAllMoveButton'))
    count = len(mercs())
    press(v('gExitDialog.uiOKButton'))
    check(wait(lambda: _here()[2] == level and on('GAME_SCREEN'), 60), 'still in', _here(), screen_name())
    seconds(4)
    screenshot('level_%d' % level)
    check(len(mercs()) == count, 'mercs', mercs(), 'instead of', count)
    return _here()[2] == level


def _fight(rounds):
    """The others play some turns, then the battle ends"""
    silence()
    for i in mercs():
        heal(i)
    if _hostile():
        for i in mercs()[:3]:
            beside(i, _hostile()[0])
        fights._rounds(rounds)
        screenshot('fight_%d' % _here()[2])
    for i in mercs():
        heal(i)
    fights._kill_all()
    silence()
    wait(lambda: not v('gTacticalStatus.uiFlags') & const('INCOMBAT'), 60)
    free('the fight')


@demo_only
def all_levels():
    """Down to the lowest level and back, with battles, saving and loading on every level"""
    screenshot('level_0')
    say('in Demoville', len(team(const('CIV_TEAM'))), 'people', len(_hostile()), 'enemies')
    _fight(3)
    for level in (1, 2):
        if not _take(level):
            return
        say('level', level, 'enemies', len(team(const('ENEMY_TEAM'))), 'creatures', len(team(const('CREATURE_TEAM'))))
        check(_hostile(), 'nobody to fight on level', level)
        _fight(6)
        for field in 'ubNumAdmins ubNumTroops ubNumElites ubNumCreatures'.split():
            check(not v(_below(level) + '->' + field), field, 'left', v(_below(level) + '->' + field))
        save(2, 'level')
        restart()
        load(2)
        check(_here() == (1, 16, level) and len(mercs()) > 0, 'after loading in', _here())
        seconds(3)
        check(not _hostile(), 'enemies are back')
    for level in (1, 0):
        if not _take(level):
            return
        silence()
        check(not _hostile(), 'enemies are back on level', level)


@demo_only
def time():
    """Two days on the map screen, the levels of the map, no assignments"""
    _fight(1)
    map_screen()
    screenshot('map')
    for level in (1, 2, 0):
        call('JumpToLevel(%d)' % level)
        seconds(1)
        screenshot('map_%d' % level)
    for what in 'Doctor Patient Repair Practise TrainTeammates BeTrainedByOther TrainMilitia'.split():
        for i in mercs():
            # the cast is for the release build, where the debugger does not know the type any more
            can = '((unsigned char(*)(void*))CanCharacter%s)((void*)&%s)' % (what, merc(i))
            check(not flag(can), 'the demo offers', what)
    for _ in range(4):
        pass_days(12)
        check(not on('MSG_BOX_SCREEN'), 'a box stays open')
    say('day', *day_hour())
    screenshot('later')
    save(2, 'later')
    restart()
    load(2)
    enter_sector('P1')
    seconds(5)
    screenshot('later_sector')
