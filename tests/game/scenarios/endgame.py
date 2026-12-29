"""The scenes with the queen, capture, the end of the game and defeat"""
from npc_tools import *
from battles import _rounds, _put_at, _kill_all
from combat import _structures

SCENES = {
    # scene: (function that plans it, sector that has to belong to us)
    'END_OF_PLAYERS_FIRST_BATTLE': ('HandleFirstBattleVictory()', None),
    'DRASSEN_LIBERATED': ('HandleMeanWhileEventPostingForTownLiberation(DRASSEN)', 'D13'),
    'CAMBRIA_LIBERATED': ('HandleMeanWhileEventPostingForTownLiberation(CAMBRIA)', 'H8'),
    'ALMA_LIBERATED': ('HandleMeanWhileEventPostingForTownLiberation(ALMA)', 'I14'),
    'GRUMM_LIBERATED': ('HandleMeanWhileEventPostingForTownLiberation(GRUMM)', 'H3'),
    'CHITZENA_LIBERATED': ('HandleMeanWhileEventPostingForTownLiberation(CHITZENA)', 'B2'),
    'BALIME_LIBERATED': ('HandleMeanWhileEventPostingForTownLiberation(BALIME)', 'L11'),
    'NW_SAM': ('HandleMeanWhileEventPostingForSAMLiberation(0)', 'D2'),
    'NE_SAM': ('HandleMeanWhileEventPostingForSAMLiberation(1)', 'D15'),
    'CENTRAL_SAM': ('HandleMeanWhileEventPostingForSAMLiberation(2)', 'I8'),
    'FLOWERS': ('HandleFlowersMeanwhileScene(0)', None),
    'LOST_TOWN': ('HandleMeanWhileEventPostingForTownLoss(DRASSEN)', None),
    'CREATURES': ('HandleCreatureRelease()', None),
    'KILL_CHOPPER': ('HandleKillChopperMeanwhileScene()', None),
    'AWOL_SCIENTIST': ('HandleScientistAWOLMeanwhileScene()', None),
    'OUTSKIRTS_MEDUNA': ('HandleOutskirtsOfMedunaMeanwhileScene()', None),
}


def _watch(name):
    """Plays a scene until it ends by itself"""
    for _ in range(150):
        if not v('gfInMeanwhile'):
            break
        if on('GAME_SCREEN') and v('gfInTalkPanel'):
            _watch.seen = True
            if _ == 6:
                screenshot(name)
            call('ShutupaYoFace(gTalkPanel.iFaceIndex)')
        elif on('MSG_BOX_SCREEN'):
            answer()
        seconds(1)
    else:
        screenshot(name + '_hangs')
        fail('scene', name, 'does not end, references', v('giNPCReferenceCount'), 'panel', v('gfInTalkPanel'),
             'event', v('guiCurrentEvent'))
        key('Escape')
        seconds(3)


def _scenes(names, in_sector):
    leave_sector()
    clear_sector('B13')
    visit('B13')
    if not in_sector:
        map_screen()
    for name in names:
        plan, town = SCENES[name]
        if town:
            clear_sector(town)
        put('uiMeanWhileFlags', 0)
        # No other events, they are tested elsewhere
        call('DeleteAllStrategicEventsOfType(EVENT_MEANWHILE)')
        call(plan)
        for _ in range(400):
            if v('gfMeanwhileTryingToStart') or v('gfInMeanwhile') or on('MSG_BOX_SCREEN'):
                break
            call('WarpGameTime(300,1)')
            frames(5)
        _watch.seen = False
        for _ in range(40):
            if v('gfInMeanwhile'):
                break
            answer()
            seconds(1)
        if not check(v('gfInMeanwhile'), 'scene', name, 'does not begin, screen', screen_name(), 'trying',
                     v('gfMeanwhileTryingToStart')):
            return
        _watch(name)
        wait(lambda: not v('gfFadeIn') and not v('gfFadeOut'), 20)
        seconds(4)
        for _ in range(5):
            answer()
        check(_watch.seen, 'nobody spoke in', name)
        check(on('GAME_SCREEN' if in_sector else 'MAP_SCREEN'), 'after', name, 'on', screen_name())
        check(not v('gTacticalStatus.uiFlags') & (const('ENGAGED_IN_CONV') | const('SHOW_ALL_MERCS')), 'flags after', name)
        check(not v('gfLockPauseState'), 'time stands still after', name)
        check((v('gWorldSectorX'), v('gWorldSectorY')) == (13, 2), 'other sector after', name)
        if in_sector:
            check(len(mercs()) == 6, 'mercs after', name, mercs())
        kill_enemies() if on('GAME_SCREEN') and team(1) else None
    map_screen()
    pass_days(12)


@full_only
def scenes_map_1():
    """The first half of the "Meanwhile" scenes, seen from the map"""
    _scenes(list(SCENES)[:8], False)


@full_only
def scenes_map_2():
    """The second half of the "Meanwhile" scenes, seen from the map"""
    _scenes(list(SCENES)[8:], False)


@full_only
def scenes_sector_1():
    """The first half of the "Meanwhile" scenes while a sector is open"""
    _scenes(list(SCENES)[:8], True)


@full_only
def scenes_sector_2():
    """The second half of the "Meanwhile" scenes while a sector is open"""
    _scenes(list(SCENES)[8:], True)


def _split(count):
    """Only so many mercs go on, the others stay behind"""
    for i in mercs()[count:] if on('GAME_SCREEN') else range(count, 6):
        call('AddCharacterToSquad(&%s,1)' % merc(i))


def _enter(name):
    """Into a sector where a message is shown on arrival"""
    click_sector(name)
    seconds(1)
    press(v('guiMapBottomExitButtons[%d]' % const('MAP_EXIT_TO_TACTICAL')))
    check(wait(lambda: on('MSG_BOX_SCREEN'), 40), 'no message on arrival in', name)
    answer()
    check(wait(lambda: on('GAME_SCREEN'), 40), 'sector', name, 'does not open')
    seconds(3)


def _lose(name, who):
    """The mercs are unconscious between enemies, the enemies take them away"""
    enemies(name, 0, 12, 0)
    teleport(who[0], name)
    enter_sector(name)
    silence()
    call('EnterCombatMode(gbPlayerNum)')
    seconds(2)
    for i in who:
        put(merc(i) + '.bLife', 10)
        put(merc(i) + '.bBleeding', 0)
        put(merc(i) + '.bCollapsed', 1)
    call('CheckForEndOfBattle(0)')
    for _ in range(40):
        seconds(1)
        answer()
        if on('MAP_SCREEN'):
            break
    check(on('MAP_SCREEN'), 'not on the map but', screen_name())


@full_only
def captured():
    """Three mercs are captured and freed in Alma, then captured again, interrogated, and escape"""
    leave_sector()
    _split(3)
    who = [0, 1, 2]
    enemies('I13', 0, 8, 0)
    _lose('C13', who)
    for i in who:
        check(m(i, 'bAssignment') == const('ASSIGNMENT_POW'), 'merc', i, 'is not captured')
        check(where(i) == 'I13', 'merc', i, 'is in', where(i))
    check(v('gubQuest[QUEST_HELD_IN_ALMA]') == 1, 'quest', v('gubQuest[QUEST_HELD_IN_ALMA]'))
    pass_days(12)
    teleport(3, 'I13')
    _enter('I13')
    silence()
    screenshot('prison')
    kill_enemies()
    silence()
    # The cells are opened
    doors = [grid for grid, address in _structures(m(who[0], 'sGridNo'), 15, lambda flags, wall: flags & 1 and flags & 4)
             if v('((STRUCTURE*)%d)->fFlags' % address) & const('STRUCTURE_ANYDOOR')]
    check(doors, 'no doors in the prison')
    for grid in doors:
        call('HandleDoorChangeFromGridNo(&%s,%d,0)' % (merc(3), grid))
        seconds(1)
        silence()
    seconds(3)
    screenshot('freed')
    check(all(m(i, 'bAssignment') != const('ASSIGNMENT_POW') for i in who), 'still captured',
          [m(i, 'bAssignment') for i in who])
    map_screen()
    check(v('gubQuest[QUEST_HELD_IN_ALMA]') == 2, 'quest', v('gubQuest[QUEST_HELD_IN_ALMA]'))
    for i in who:
        heal(i)
        call('AddCharacterToSquad(&%s,2)' % merc(i))
    _lose('C13', who)
    check(v('gubQuest[QUEST_INTERROGATION]') == 1, 'second quest', v('gubQuest[QUEST_INTERROGATION]'))
    for _ in range(200):
        if v('gfInMeanwhile'):
            break
        answer()
        if v('gfTimeCompressionOn') == 0:
            pass_time(30, lambda: v('gfMeanwhileTryingToStart') or v('gfInMeanwhile'))
        frames(20)
    check(v('gfInMeanwhile'), 'no interrogation')
    seconds(3)
    check(len(mercs()) == 3, 'mercs in the cell', mercs())
    _watch('INTERROGATION')
    seconds(3)
    check(on('GAME_SCREEN') and v('gWorldSectorX') == 7 and v('gWorldSectorY') == 14, 'not in the cell but', screen_name())
    silence()
    free('interrogation')
    screenshot('cell')
    for i in mercs():
        heal(i)
    _rounds(2)
    kill_enemies()
    silence()
    map_screen()
    pass_days(24)


@full_only
def captured_with_robot():
    """The robot is taken away together with three mercs, there are only three cells"""
    leave_sector()
    _split(4)
    enemies('I13', 0, 8, 0)
    put('gMercProfiles[%d].ubBodyType' % m(3, 'ubProfile'), const('ROBOTNOWEAPON'))
    for name in ('C13', 'D13'):
        _lose(name, [0, 1, 2, 3])
        check(v('gStrategicStatus.ubNumCapturedForRescue') == 4, 'captured', v('gStrategicStatus.ubNumCapturedForRescue'))
        for i in range(4):
            check(on_map(m(i, 'usStrategicInsertionData')), 'merc', i, 'is outside of the map')
        # As if they had been freed
        put('gubQuest[QUEST_HELD_IN_ALMA]', 2)
        for i in range(4):
            heal(i)
            call('AddCharacterToSquad(&%s,2)' % merc(i))


@full_only
def palace_reinforcements():
    """The queen wakes up while the palace itself has too few soldiers"""
    leave_sector()
    enemies('P3', 0, 5, 0)
    put('gfQueenAIAwake', 0)
    put('gfMassFortificationOrdered', 0)
    call('WakeUpQueen()')
    check(v(info('P3', 'ubNumElites')) > 0, 'no new soldiers in the palace')
    pass_days(24)


def _kill(profile):
    """A merc shoots somebody"""
    other = person(profile)
    if not check(other is not None, name_of(profile), 'is not here'):
        return
    who = mercs()[0]
    for _ in range(12):
        if person(profile) is None:
            break
        call('EVENT_SoldierGotHit(&%s,%d,120,10,0,300,%d,0,0,0,%d)' % (merc(other), const('C7'), who, m(other, 'sGridNo')))
        seconds(2)
    check(person(profile) is None, name_of(profile), 'is still alive')


def _after_the_queen():
    """Speeches, the last conversation, the films, the names, the menu and a new game"""
    for _ in range(200):
        if on('INTRO_SCREEN'):
            break
        if on('MSG_BOX_SCREEN'):
            answer()
        elif on('GAME_SCREEN') and v('gfInTalkPanel'):
            call('ShutupaYoFace(gTalkPanel.iFaceIndex)')
        elif on('GAME_SCREEN'):
            call('StopAnyCurrentlyTalkingSpeech()')
        if _ == 20:
            screenshot('speeches')
        seconds(1)
    if not check(on('INTRO_SCREEN'), 'no film but', screen_name(), 'panel', v('gfInTalkPanel'), 'in',
                 v('gWorldSectorX'), v('gWorldSectorY')):
        return
    seconds(4)
    screenshot('film')
    check(wait(lambda: not on('INTRO_SCREEN'), 600, 50), 'the films do not end')
    check(on('CREDIT_SCREEN'), 'no names but', screen_name())
    seconds(20)
    screenshot('names')
    for i in range(v('sizeof(gCrdtMouseRegions)/sizeof(gCrdtMouseRegions[0])')):
        region('gCrdtMouseRegions[%d]' % i)
    if not wait(lambda: not on('CREDIT_SCREEN'), 700, 100):
        fail('the names do not end')
        key('Escape')
    wait(lambda: on('MAINMENU_SCREEN'), 20)
    main_menu()
    screenshot('menu')
    new_game()
    map_screen()
    screenshot('new_game')
    check(not any(m(i, 'bActive') for i in range(156)), 'soldiers of the last game')
    check(v('gubQuest[QUEST_CREATURES]') == 0 and not v('gubFact[FACT_QUEEN_DEAD]'), 'values of the last game')


@full_only
def queen_palace():
    """The queen dies in her palace, up to the films, the names and a new game"""
    leave_sector()
    enemies('P3', 0, 5, 10)
    teleport(m_first(), 'P3')
    enter_sector('P3')
    silence()
    say('people', sorted(people()))
    screenshot('palace')
    _put_at(mercs()[0], m(person(const('QUEEN')), 'sGridNo'), 2)
    _rounds(2)
    for i in mercs():
        heal(i)
    _kill(const('QUEEN'))
    _after_the_queen()


@full_only
def queen_first_then_creatures():
    """The queen dies while the creatures still live, then their queen"""
    leave_sector()
    clear_sector('D13')
    put('gGameOptions.fSciFi', 1)
    put('gfCreatureMeanwhileScenePlayed', 1)
    for i in range(6):
        put('gMineStatus[%d].uiOreRunningOutPoint' % i, 0)
        put('gMineStatus[%d].fAttackedHeadMiner' % i, 0)
    call('InitCreatureQuest()')
    call('StartQuest(QUEST_CREATURES,13,4)')
    enemies('P3', 0, 5, 5)
    teleport(m_first(), 'P3')
    enter_sector('P3')
    silence()
    _kill(const('QUEEN'))
    for _ in range(120):
        if v('gubFact[FACT_QUEEN_DEAD]') and not v('gTacticalStatus.uiFlags') & (
                const('ENGAGED_IN_CONV') | const('IN_DEIDRANNA_ENDGAME')) and not v('gfInTalkPanel'):
            break
        if on('GAME_SCREEN') and v('gfInTalkPanel'):
            call('ShutupaYoFace(gTalkPanel.iFaceIndex)')
        elif on('GAME_SCREEN'):
            call('StopAnyCurrentlyTalkingSpeech()')
        elif on('MSG_BOX_SCREEN'):
            answer()
        seconds(1)
    check(on('GAME_SCREEN'), 'the game ended too early, screen', screen_name())
    silence()
    free('the queen')
    screenshot('goes_on')
    map_screen()
    pass_days(12)
    put('FindUnderGroundSector(13,6,3)->ubNumCreatures', 6)
    visit('F13-3', clear=False)
    silence()
    _kill_all()
    check(v('giLairID') == -1, 'the lair still exists')
    _after_the_queen()


@full_only
def bosses():
    """Every important enemy dies, with people around"""
    leave_sector()
    for name, *bosses_here in (('D5', 'KINGPIN'), ('L11',), ('J9', 'WARDEN'), ('P3', 'JOE', 'ELLIOT')):
        clear_sector(name)
        teleport(m_first(), name)
        enter_sector(name)
        silence()
        here = people()
        say(name, 'people', sorted(here))
        for profile in bosses_here:
            _kill(const(profile))
            i = person(const(profile))
            check(wait(lambda: v('gMercProfiles[%d].bMercStatus' % const(profile)) == const('MERC_IS_DEAD'), 20), profile, 'is not dead', i,
                  i is not None and m(i, 'bLife'), v('gMercProfiles[%d].bMercStatus' % const(profile)), v('gMercProfiles[%d].bLife' % const(profile)))
            silence()
            _rounds(2)
        for i in mercs():
            heal(i)
        kill_enemies()
        silence()
        answer()
        if on('GAME_SCREEN'):
            free(name)
        map_screen()
        pass_days(2)
    # Mike comes with the soldiers
    call('SetFactTrue(FACT_MIKE_AVAILABLE_TO_ARMY)')
    enemies('N5', 0, 5, 10)
    teleport(m_first(), 'N5')
    enter_sector('N5')
    silence()
    mike = person(const('MIKE'))
    say('Mike is', mike)
    if mike is not None:
        _kill(const('MIKE'))
    kill_enemies()
    silence()


@full_only
def defeat():
    """All mercs die in a battle, no money, and the game still goes on"""
    leave_sector()
    call('AddTransactionToPlayersBook(1,0,GetWorldTotalMin(),%d)' % -v('LaptopSaveInfo.iCurrentBalance'))
    enemies('C13', 0, 12, 0)
    teleport(m_first(), 'C13')
    enter_sector('C13')
    silence()
    call('EnterCombatMode(gbPlayerNum)')
    seconds(2)
    for i in mercs():
        call('EVENT_SoldierGotHit(&%s,%d,200,10,0,300,%d,0,0,0,%d)' % (merc(i), const('C7'), team(1)[0], m(i, 'sGridNo')))
        seconds(2)
    for _ in range(60):
        seconds(1)
        answer()
        if on('MAP_SCREEN'):
            break
    screenshot('defeat')
    check(on('MAP_SCREEN'), 'not on the map but', screen_name())
    seconds(5)
    pass_days(2)
    check(save(3, 'defeat'), 'saving')
    restart()
    load(3)
    check(on('MAP_SCREEN'), 'after loading on', screen_name())
    call('LeaveTacticalScreen(MAINMENU_SCREEN)') if on('GAME_SCREEN') else None


@full_only
def defeat_auto():
    """Defeat and capture in automatic battles, until nobody is left"""
    leave_sector()
    _split(3)
    clear_sector('C13')
    x, y = sector('C13')
    call('CreateNewEnemyGroupDepartingFromSector(%d,0,14,6)' % ((y - 1) * 16 + x - 1))
    teleport(0, 'C13')
    call('CheckConditionsForBattle(GetGroup(%d))' % m(0, 'ubGroupID'))
    wait(lambda: v('gfPreBattleInterfaceActive') and not v('gfIgnoreAllInput'), 20)
    seconds(1)
    check(v('ButtonList[iPBButton[0]]->uiFlags') & const('BUTTON_ENABLED'), 'no automatic battle possible')
    press(v('iPBButton[0]'))
    wait(lambda: on('AUTORESOLVE_SCREEN') and v('gpAR') and v('gpAR->fEnteringAutoResolve') == 0, 30)
    seconds(1)
    call('SetupSurrenderInterface()')
    frames(10)
    screenshot('surrender')
    press(v('gpAR->iButton[%d]' % const('YES_BUTTON')))
    seconds(1)
    press(v('gpAR->iButton[%d]' % const('DONELOSE_BUTTON')))
    wait(lambda: on('MAP_SCREEN'), 20)
    seconds(2)
    for i in (0, 1, 2):
        check(m(i, 'bAssignment') == const('ASSIGNMENT_POW'), 'merc', i, 'is not captured but', m(i, 'bAssignment'))
    pass_days(12)
    # The others lose
    teleport(3, 'C13')
    call('CheckConditionsForBattle(GetGroup(%d))' % m(3, 'ubGroupID'))
    battle(AUTO)
    seconds(5)
    check(not any(m(i, 'bLife') for i in (3, 4, 5)), 'the others have survived')
    check(not flag('AllowedToTimeCompress()'), 'time passes without mercs')
    check(save(3, 'prisoners'), 'saving')
    restart()
    load(3)
    check(all(m(i, 'bAssignment') == const('ASSIGNMENT_POW') for i in (0, 1, 2)), 'the prisoners are gone after loading')
