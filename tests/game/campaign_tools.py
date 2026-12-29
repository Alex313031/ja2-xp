"""Playing on the map screen: travelling, battles, days of game time"""
from game import *

AUTO, FIGHT, RETREAT = 'auto', 'fight', 'retreat'


def clear_sector(name):
    """No enemies here any more, the sector belongs to the player"""
    x, y = sector(name)
    call('EliminateAllEnemies(%d,%d)' % (x, y))
    call('SetThisSectorAsPlayerControlled(%d,%d,0,1)' % (x, y))


def info(name, field):
    """A value of a sector on the surface"""
    x, y = sector(name)
    return 'SectorInfo[%d].%s' % ((y - 1) * 16 + x - 1, field)


def enemies(name, admins=0, troops=0, elites=0):
    """Sets the enemies of a garrison"""
    for field, count in (('ubNumAdmins', admins), ('ubNumTroops', troops), ('ubNumElites', elites)):
        put(info(name, field), count)
    x, y = sector(name)
    call('SetThisSectorAsEnemyControlled(%d,%d,0,1)' % (x, y))


def where(number):
    """Sector of a soldier"""
    return chr(64 + m(number, 'sSectorY')) + str(m(number, 'sSectorX'))


def leave_sector():
    """From the starting sector to the map, without enemies"""
    kill_enemies()
    wait(lambda: not v('gfDisableRegionActive') and not v('gTacticalStatus.fEnemyInSector'), 60)
    answer(False)
    check(not v('gTacticalStatus.fEnemyInSector'), 'the battle does not end, enemies', team(const('ENEMY_TEAM')))
    if not map_screen():
        raise Stop('no map screen')


def teleport(number, name):
    """Puts the group of a merc into another sector, only on the map screen"""
    x, y = sector(name)
    if where(number) == name:
        return
    call('PlaceGroupInSector(%d,%d,%d,%d,%d,0,0)' % (m(number, 'ubGroupID'), x, y - 1 if y > 1 else 2, x, y))
    frames(5)
    check(where(number) == name, 'merc is in', where(number), 'instead of', name)


def visit(name, clear=True):
    """The whole team goes to a sector without the way there, 'A10-1' is the level below A10"""
    name, _, level = name.partition('-')
    if clear:
        clear_sector(name)
    # everybody who is with the first merc, escorted people may be in another squad
    start = where(m_first())
    together = [i for i in range(20) if m(i, 'bActive') and m(i, 'bLife') > 0 and where(i) == start and m(i, 'ubGroupID')
                and m(i, 'bAssignment') < const('ON_DUTY')]
    if not level:
        for i in together:
            teleport(i, name)
        return enter_sector(name)
    x, y = sector(name)
    if clear and v('(long)FindUnderGroundSector(%d,%d,%s)' % (x, y, level)):
        for field in ('ubNumAdmins', 'ubNumTroops', 'ubNumElites', 'ubNumCreatures'):
            put('FindUnderGroundSector(%d,%d,%s)->%s' % (x, y, level, field), 0)
    for group in {m(i, 'ubGroupID') for i in together}:
        call('PlaceGroupInSector(%d,%d,%d,%d,%d,%s,0)' % (group, x, y - 1 if y > 1 else 2, x, y, level))
    frames(5)
    return enter_sector(name, level)


def until(hour):
    """Lets time pass until the next full hour of this kind. Many people are only there at some times of the day"""
    minutes = (hour * 60 - v('guiGameClock') // 60 % (24 * 60)) % (24 * 60)
    if minutes:
        pass_days(minutes / 60)
    end_meanwhile()


def end_meanwhile():
    """Ends a "Meanwhile" scene with Escape and goes back to the map"""
    for _ in range(20):
        if not v('gfMeanwhileTryingToStart') and not v('gfInMeanwhile'):
            break
        if v('gfInMeanwhile') and on('GAME_SCREEN'):
            key('Escape')
        seconds(2)
    wait(lambda: on('GAME_SCREEN') or on('MAP_SCREEN'), 20)
    if not on('MAP_SCREEN'):
        map_screen()


def m_first():
    return next(i for i in range(20) if m(i, 'bActive') and m(i, 'bLife') > 0)


def select(number):
    """Selects a merc in the list of the map screen"""
    for line in range(20):
        if v('gCharactersList[%d].fValid' % line) and v('gCharactersList[%d].usSolID' % line) == number:
            call('ChangeSelectedInfoChar(%d,1)' % line)
            put('bSelectedAssignChar', line)
            put('fSelectedListOfMercsForMapScreen[%d]' % line, 1)
            return line
    raise Stop('soldier %d is not in the list of the map screen' % number)


def assign(number, assignment, a=0, b=0, c=0):
    """Gives a merc something to do, like the menu of the map screen"""
    code = const(assignment)
    select(number)
    call('SetSoldierAssignment(&%s,%d,%d,%d,%d)' % (merc(number), code, a, b, c))
    frames(5)
    if on('MSG_BOX_SCREEN'):
        answer()
        seconds(1)
    return check(m(number, 'bAssignment') == code, 'merc', number, 'does not start', assignment)


def click_sector(name):
    x, y = sector(name)
    click(270 + x * 21 + 10, 10 + y * 18 + 9)


def quiet():
    """Waits until nobody speaks and no message is open"""
    for _ in range(40):
        if box_or_update():
            continue
        if flag('DialogueQueueIsEmptyOrSomebodyTalkingNow()') and not v('gfLockPauseState'):
            return
        seconds(1)


def send(number, *route, allowed=True):
    """Plans a way on the map with real clicks: first the destination column of a merc, then sectors"""
    for line in range(20):
        if v('gCharactersList[%d].fValid' % line) and v('gCharactersList[%d].usSolID' % line) == number:
            break
    else:
        raise Stop('soldier %d is not in the list of the map screen' % number)
    quiet()
    region('gTeamListDestinationRegion[%d]' % line)
    if not allowed and v('bSelectedDestChar') != line:
        screenshot('refused')
        return False
    if not check(v('bSelectedDestChar') == line, 'no way can be planned for', number, 'assignment',
                 m(number, 'bAssignment'), 'screen', screen_name()):
        return False
    for name in route:
        click_sector(name)
        quiet()
    click_sector(route[-1])     # the second click confirms
    if check(v('bSelectedDestChar') == -1, 'the way was not accepted'):
        return True
    screenshot('no_way')
    return False


def enter_sector(name, level=0):
    """From the map into a sector, with the button"""
    quiet()
    if level or v('iCurrentMapSectorZ'):
        call('ChangeSelectedMapSector(%d,%d,%s)' % (*sector(name), level))
    else:
        click_sector(name)
    if v('fShowUpdateBox') or not v('bSelectedDestChar') == -1:
        key('Escape')
    seconds(1)
    press(v('guiMapBottomExitButtons[%d]' % const('MAP_EXIT_TO_TACTICAL')))
    if not wait(lambda: on('GAME_SCREEN'), 40):
        fail('sector', name, 'does not open, screen', screen_name())
        return False
    seconds(3)
    return True


def box_or_update():
    """Closes everything that stops the time"""
    if on('MSG_BOX_SCREEN'):
        answer()
    elif v('fShowUpdateBox'):
        call('EndUpdateBox(1)')
        frames(5)
    elif v('fShowContractMenu'):
        # A merc whose contract ends asks. The menu stays until there is an answer, otherwise the time stands still
        if v('gfInContractMenuFromRenewSequence'):
            key('Escape')
            click(600, 20)
            click(600, 20)
            check(v('fShowContractMenu'), 'the contract menu closes without an answer')
            region('gContractMenuRegion[CONTRACT_MENU_CANCEL]')
        else:
            key('Escape')
        frames(10)
    elif v('fShowMapScreenHelpText'):
        put('fShowMapScreenHelpText', 0)
    else:
        return False
    return True


def auto_battle(limit=60):
    """The automatic battle, with its buttons"""
    if not wait(lambda: on('AUTORESOLVE_SCREEN') and v('gpAR') and v('gpAR->fEnteringAutoResolve') == 0, 30):
        fail('no automatic battle but', screen_name())
        return None
    seconds(1.5)
    press(v('gpAR->iButton[%d]' % const('FINISH_BUTTON')))
    for _ in range(limit):
        if not v('gpAR'):
            return const('BATTLE_VICTORY')      # nothing left to do, the screen closed itself
        if v('gpAR->fPendingSurrender'):
            press(v('gpAR->iButton[%d]' % const('NO_BUTTON')))
        if v('gpAR->ubBattleStatus'):
            break
        seconds(1)
    else:
        fail('the automatic battle does not end')
        return None
    result = v('gpAR->ubBattleStatus')
    alive = v('gpAR->ubAliveMercs')
    seconds(1)
    won = result == const('BATTLE_VICTORY') and alive
    if won and v('ButtonList[gpAR->iButton[%d]]->uiFlags' % const('BANDAGE_BUTTON')) & const('BUTTON_ENABLED'):
        press(v('gpAR->iButton[%d]' % const('BANDAGE_BUTTON')))
        seconds(5)
    if on('AUTORESOLVE_SCREEN'):
        press(v('gpAR->iButton[%d]' % const('DONEWIN_BUTTON' if won else 'DONELOSE_BUTTON')))
    if not wait(lambda: not on('AUTORESOLVE_SCREEN'), 20):
        fail('the automatic battle screen stays')
    return result


def kill_enemies():
    """Ends a battle in the sector by killing all enemies the way a shot does"""
    for _ in range(10):
        wait(lambda: not v('gTacticalStatus.ubAttackBusyCount'), 20)
        left = team(const('ENEMY_TEAM')) + team(const('CREATURE_TEAM'))
        if not left:
            break
        shooter = mercs()[0] if mercs() else 0
        for soldier in left:
            call('EVENT_SoldierGotHit(&%s,%d,200,10,0,300,%d,0,0,0,%d)' % (merc(soldier), const('C7'), shooter,
                                                                       m(soldier, 'sGridNo')))
            frames(5)
        seconds(3)
    seconds(3)
    return not team(const('ENEMY_TEAM'))


battles = 0


def battle(how):
    """Handles the screen before a battle"""
    global battles
    battles += 1
    if not wait(lambda: v('gfPreBattleInterfaceActive') and not v('gfIgnoreAllInput'), 20):
        fail('no screen before the battle')
        return
    seconds(1)
    say('battle in', chr(64 + v('gubPBSectorY')) + str(v('gubPBSectorX')), how, 'code', v('gubEnemyEncounterCode'), 'day', *day_hour())
    number = {AUTO: 0, FIGHT: 1, RETREAT: 2}[how]
    if not v('ButtonList[iPBButton[%d]]->uiFlags' % number) & const('BUTTON_ENABLED'):
        number = 0 if number else 1
        if not v('ButtonList[iPBButton[%d]]->uiFlags' % number) & const('BUTTON_ENABLED'):
            number = 1 - number
        say('button not possible, using', number)
    press(v('iPBButton[%d]' % number))
    if number == 0:
        return auto_battle()
    if number == 1:
        if not wait(lambda: on('GAME_SCREEN') or on('MSG_BOX_SCREEN'), 40):
            fail('the sector is not entered, screen', screen_name())
            return
        seconds(2)
        if v('gfTacticalPlacementGUIActive'):
            screenshot('placement')
            press(v('iTPButtons[1]'))       # spread
            seconds(1)
            press(v('iTPButtons[0]'))       # done
            check(wait(lambda: not v('gfTacticalPlacementGUIActive'), 20), 'the placement screen stays')
        seconds(3)
        say('fight, enemies', len(team(const('ENEMY_TEAM'))), 'mercs', mercs())
        kill_enemies()
        for _ in range(4):
            answer(False)
            seconds(2)
        map_screen()


def pass_days(hours, how=AUTO, each=None):
    """Lets hours pass and plays everything that happens"""
    end = v('guiGameClock') + hours * 3600
    fights = idle = 0
    while v('guiGameClock') < end:
        if each and each():
            return True
        before = v('guiGameClock')
        if idle > 3 and not any(m(i, 'bActive') and m(i, 'bLife') for i in range(20)):
            say('no mercs left, the time stands still on day', *day_hour())
            return False
        if box_or_update():
            pass
        elif on('AUTORESOLVE_SCREEN'):
            auto_battle()
        elif v('gfPreBattleInterfaceActive'):
            battle(how)
            fights += 1
        elif not any(m(i, 'bActive') and m(i, 'bLife') for i in range(20)):
            seconds(1)
        elif on('MAP_SCREEN'):
            pass_time(min(60 * 6, int(end - before) // 60 + 1),
                      lambda: v('fShowUpdateBox') or v('fShowContractMenu') or v('fShowMapScreenHelpText') or each and each())
        elif on('GAME_SCREEN'):
            if v('gfInMeanwhile'):
                key('Escape')
                seconds(1)
            elif wait(lambda: not v('gfDisableRegionActive') and not v('gfInMeanwhile'), 5):
                if team(const('ENEMY_TEAM')):
                    kill_enemies()
                map_screen()
        elif on('LAPTOP_SCREEN'):
            map_screen()
        else:
            seconds(1)
        idle = 0 if v('guiGameClock') > before else idle + 1
        if idle > 60:
            screenshot('stuck')
            fail('STUCK: day', *day_hour(), 'screen', screen_name())
            return False
    return True
