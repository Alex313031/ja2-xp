"""Battles against creatures, bloodcats and tanks, gas in small rooms"""
from npc_tools import *

LAIRS = {
    # mine: number, its sectors from the entrance to the queen, the infected one without the creatures of the others
    'drassen': (1, ('D13-1', 'E13-1', 'E13-2', 'F13-2', 'G13-2', 'G13-3', 'F13-3')),
    'cambria': (2, ('H8-1', 'H9-1', 'H9-2', 'H8-2', 'H8-3', 'I8-3', 'J8-3')),
    'alma': (3, ('I14-1', 'J14-1', 'J14-2', 'J13-2', 'J13-3', 'K13-3')),
    'grumm': (4, ('H3-1', 'I3-1', 'I3-2', 'H3-2', 'H4-2', 'H4-3', 'G4-3')),
}


def _below(name):
    place, level = name.split('-')
    return 'FindUnderGroundSector(%d,%d,%s)' % (*sector(place), level)


def _hostile():
    return team(const('ENEMY_TEAM')) + team(const('CREATURE_TEAM'))


def _rounds(count, each=lambda: None):
    """The enemies and creatures play some turns, our mercs only survive"""
    if not v('gTacticalStatus.uiFlags') & const('INCOMBAT'):
        call('EnterCombatMode(gbPlayerNum)')
    for number in range(count):
        for i in mercs():
            heal(i)
            put(merc(i) + '.bActionPoints', 10)
        if not check(wait(lambda: v('gTacticalStatus.ubCurrentTeam') == 0 and not on('MSG_BOX_SCREEN')
                          and not v('gTacticalStatus.ubAttackBusyCount'), 60), 'our turn does not begin'):
            return
        silence()
        each()
        if not v('gTacticalStatus.uiFlags') & const('INCOMBAT') or not _hostile():
            break
        call('EndTurn(gbPlayerNum+1)')
        frames(5)
        for _ in range(60):
            for i in mercs():
                put(merc(i) + '.bLife', m(i, 'bLifeMax'))
            if wait(lambda: v('gTacticalStatus.ubCurrentTeam') == 0 or not on('GAME_SCREEN'), 4):
                break
        else:
            fail('the turn of the others does not end, round', number, 'team', v('gTacticalStatus.ubCurrentTeam'),
                 'busy', v('gTacticalStatus.ubAttackBusyCount'))
            return


def _next_to(who, other):
    """Puts the mercs close to an enemy"""
    for i in who:
        if not beside(i, other):
            say('no place next to', other)


def _kill_all():
    """kill_enemies() is not enough for the queen and for tanks"""
    for _ in range(6):
        for i in _hostile():
            put(merc(i) + '.bLife', min(m(i, 'bLife'), 16))
        kill_enemies()
        if wait(lambda: not _hostile(), 10):
            return True
    return check(False, 'still alive', _hostile())


def _creatures(lair):
    """Creatures in a mine: each level, the queen, the way out"""
    number, levels = LAIRS[lair]
    entrance = levels[0].split('-')[0]
    leave_sector()
    put('gGameOptions.fSciFi', 1)
    put('gfCreatureMeanwhileScenePlayed', 1)
    clear_sector(entrance)
    for i in range(6):
        put('gMineStatus[%d].uiOreRunningOutPoint' % i, 0)
        put('gMineStatus[%d].fAttackedHeadMiner' % i, 0)
    call('InitCreatureQuest()')
    if not check(v('giLairID') == number, 'lair', v('giLairID'), 'instead of', number):
        return
    for _ in range(6):
        call('SpreadCreatures()')
    for name in levels:
        count = v(_below(name) + '->ubNumCreatures')
        if not count:
            put(_below(name) + '->ubNumCreatures', 5)
        say(name, 'creatures', v(_below(name) + '->ubNumCreatures'))
        if not visit(name, clear=False):
            return
        silence()
        found = team(const('CREATURE_TEAM'))
        check(found, 'no creatures in', name)
        queen = name == levels[-1]
        for i in mercs():
            heal(i)
        targets = [i for i in found if m(i, 'ubBodyType') == const('QUEENMONSTER')] if queen else found
        check(targets, 'no queen')
        _next_to(mercs()[:3], targets[0])
        _rounds(4)
        screenshot(name)
        for i in mercs():
            heal(i)
        _kill_all()
        silence()
        wait(lambda: not v('gTacticalStatus.uiFlags') & const('INCOMBAT'), 30)
        free(name)
        check(not v(_below(name) + '->ubNumCreatures'), 'creatures left in', name, v(_below(name) + '->ubNumCreatures'))
        if not queen:
            answer()
            map_screen()
    check(v('giLairID') == -1, 'the lair still exists')
    check(v('gubQuest[QUEST_CREATURES]') == 2, 'quest', v('gubQuest[QUEST_CREATURES]'))
    # The question whether to leave the mine
    seconds(5)
    alive = mercs()     # the queen may have killed somebody
    call('InitSectorExitMenu(1,0)')
    frames(10)
    screenshot('exit')
    if lair in ('cambria', 'alma'):
        # The original mixes up these two mines, see KNOWN_ISSUES.md. The way on foot is free
        check(v('gfInSectorExitMenu'), 'no window to leave the sector')
        key('Escape')
        frames(20)
        map_screen()
        visit(levels[-2], clear=False)
    elif check(on('MSG_BOX_SCREEN'), 'no quick way out of the mine'):
        answer()
        wait(lambda: v('gbWorldSectorZ') == 0 and on('GAME_SCREEN'), 30)
        seconds(4)
        check((v('gWorldSectorX'), v('gWorldSectorY'), v('gbWorldSectorZ')) == (*sector(entrance), 0),
              'the mercs are in', v('gWorldSectorX'), v('gWorldSectorY'), v('gbWorldSectorZ'))
        check(alive and mercs() == alive, 'mercs here', mercs(), 'instead of', alive)
        screenshot('surface')
    map_screen()
    pass_days(30)


@full_only
def creatures_drassen():
    """The mine of Drassen: all levels, the queen, the way out"""
    _creatures('drassen')


@full_only
def creatures_cambria():
    """The mine of Cambria: all levels, the queen, the way out"""
    _creatures('cambria')


@full_only
def creatures_alma():
    """The mine of Alma: all levels, the queen, the way out"""
    _creatures('alma')


@full_only
def creatures_grumm():
    """The mine of Grumm: all levels, the queen, the way out"""
    _creatures('grumm')


def _attack_town(names):
    leave_sector()
    for name in names:
        x, y = sector(name)
        number = (y - 1) * 16 + x - 1
        clear_sector(name)
        teleport(m_first(), name)
        for how in (FIGHT, AUTO):
            for i in range(6):
                heal(i)
            call('CreatureAttackTown(%d,1)' % number)
            frames(5)
            check(v('gfPreBattleInterfaceActive'), 'no attack on', name)
            # A click on the text ends what somebody says
            click(150, 30)
            seconds(1)
            if how == AUTO:
                # Creatures nearly always win an automatic battle, so they are weak here
                press(v('iPBButton[0]'))
                wait(lambda: on('AUTORESOLVE_SCREEN') and v('gpAR') and v('gpAR->fEnteringAutoResolve') == 0, 30)
                for i in range(v('gpAR->ubEnemies')):
                    put('gpEnemies[%d].pSoldier->bLife' % i, 1)
                auto_battle()
            else:
                battle(how)
            pass_days(1)
        # The same while the sector is open
        for i in range(6):
            heal(i)
        enter_sector(name)
        silence()
        call('CreatureAttackTown(%d,1)' % number)
        frames(20)
        check(team(const('CREATURE_TEAM')), 'no creatures in', name)
        _rounds(2)
        screenshot(name)
        kill_enemies()
        silence()
        answer()
        wait(lambda: not v('gTacticalStatus.fEnemyInSector'), 30)
        map_screen()
        pass_days(1)


@full_only
def town_attacks_east():
    """Creatures attack Drassen and Alma: with our mercs on the map and in the sector"""
    _attack_town(('D13', 'C13', 'B13', 'I14', 'I13', 'H14', 'H13'))


@full_only
def town_attacks_west():
    """Creatures attack Cambria and Grumm: with our mercs on the map and in the sector"""
    _attack_town(('H8', 'G8', 'F8', 'G9', 'F9', 'H3', 'H2'))


@full_only
def town_attacks_militia():
    """Creatures attack a town that only has militia, or nobody"""
    leave_sector()
    for name in ('D13', 'H2', 'G2', 'H1', 'G1'):
        x, y = sector(name)
        clear_sector(name)
        for count in (10, 0):
            for rank in range(3):
                put(info(name, 'ubNumberOfCivsAtLevel[%d]' % rank), count if rank else 0)
            call('CreatureAttackTown(%d,1)' % ((y - 1) * 16 + x - 1))
            frames(10)
            if count and wait(lambda: on('AUTORESOLVE_SCREEN'), 20):
                auto_battle()
            pass_days(2)


@full_only
def bloodcats():
    """The lair of the bloodcats, an ambush, and the cats of the arena"""
    leave_sector()
    for name, code in (('I16', 'ENTERING_BLOODCAT_LAIR_CODE'), ('E11', 'BLOODCAT_AMBUSH_CODE'), ('N5', None)):
        clear_sector(name)
        teleport(m_first(), name)
        quiet()
        put(info(name, 'bBloodCats'), 10)
        put('gfAutoAmbush', 1)
        put('gubFact[FACT_PLAYER_KNOWS_ABOUT_BLOODCAT_LAIR]', int(code == 'ENTERING_BLOODCAT_LAIR_CODE'))
        if code:
            check(flag('CheckConditionsForBattle(GetGroup(%d))' % m(m_first(), 'ubGroupID')), 'no battle')
            check(v('gubEnemyEncounterCode') == const(code), 'battle of the kind', v('gubEnemyEncounterCode'))
            frames(5)
            answer()
            wait(lambda: v('gfPreBattleInterfaceActive'), 20)
            seconds(1)
            screenshot(code)
            press(v('iPBButton[1]'))
            wait(lambda: on('GAME_SCREEN') or on('MSG_BOX_SCREEN'), 40)
            seconds(2)
            if v('gfTacticalPlacementGUIActive'):
                press(v('iTPButtons[1]'))
                seconds(1)
                press(v('iTPButtons[0]'))
            seconds(3)
        else:
            enter_sector(name)
        silence()
        found = [i for i in range(20, 156) if m(i, 'bActive') and m(i, 'bInSector')
                 and m(i, 'ubBodyType') == const('BLOODCAT')]
        say(name, code, 'cats', len(found))
        check(found, 'no cats in', name)
        if found:
            _next_to(mercs()[:3], found[0])
            _rounds(4)
            screenshot(name)
        kill_enemies()
        silence()
        answer()
        wait(lambda: not v('gTacticalStatus.fEnemyInSector'), 30)
        map_screen()
        pass_days(1)


@full_only
def tanks():
    """Tanks fire at us and are destroyed"""
    leave_sector()
    for name in ('N4', 'O4', 'P3'):
        enemies(name, 0, 5, 10)
        teleport(m_first(), name)
        enter_sector(name)
        silence()
        found = [i for i in team(1) if m(i, 'ubBodyType') in (const('TANK_NW'), const('TANK_NE'))]
        say(name, 'enemies', len(team(1)), 'tanks', found)
        if not found:
            kill_enemies()
            map_screen()
            continue
        for tank in found[:2]:
            _put_at(mercs()[0], m(tank, 'sGridNo'), 14)
            _put_at(mercs()[1], m(tank, 'sGridNo'), 3)
            for i in mercs():
                heal(i)
            _rounds(3)
            screenshot('%s_%d' % (name, tank))
            who = mercs()[0]
            for _ in range(8):
                if not m(tank, 'bActive') or not m(tank, 'bLife'):
                    break
                put(merc(tank) + '.bLife', 20)
                heal(who)
                _put_at(who, m(tank, 'sGridNo'), 12)
                grid = m(tank, 'sGridNo')
                call('IgniteExplosion(%d,%d,%d,0,%d,HAND_GRENADE,0)' % (who, grid % GRID * 10 + 5, grid // GRID * 10 + 5, grid))
                settle('explosion under the tank')
            check(not m(tank, 'bActive') or not m(tank, 'bLife'), 'the tank is not destroyed, life', m(tank, 'bLife'))
            seconds(3)
            screenshot('%s_%d_destroyed' % (name, tank))
        kill_enemies()
        silence()
        answer()
        map_screen()


def _put_at(who, grid, distance):
    """To a free place about so many tiles away"""
    for d in range(distance, distance + 12):
        for place in (grid + d, grid - d, grid + d * GRID, grid - d * GRID):
            if on_map(place) and flag('NewOKDestination(&%s,%d,1,0)' % (merc(who), place)):
                call('TeleportSoldier(&%s,%d,1)' % (merc(who), place))
                call('EVENT_StopMerc(&%s,%d,%d)' % (merc(who), place, m(who, 'bDirection')))
                frames(3)
                return True
    return False


def small_rooms():
    """Gas and explosives in the smallest rooms of the sector"""
    for i in team(1):
        call('TacticalRemoveSoldier(%d)' % i)
    who = mercs()[0]
    rooms = {}
    data = bytes(gdb.selected_inferior().read_memory(v('(unsigned long)gubWorldRoomInfo'), GRID * GRID))
    for grid, room in enumerate(data):
        if room:
            rooms.setdefault(room, []).append(grid)
    rooms = sorted((grids for grids in rooms.values() if len(grids) >= 6), key=len)[:4]
    check(rooms, 'no rooms')
    for grids in rooms:
        middle = grids[len(grids) // 2]
        for item in ('TEARGAS_GRENADE', 'MUSTARD_GRENADE', 'SMOKE_GRENADE', 'STUN_GRENADE', 'HAND_GRENADE', 'MOLOTOV',
                     'TNT', 'C4'):
            if const(item) is None:
                continue
            for i in mercs():
                heal(i)
            if not mercs():
                return              # nobody has survived
            if who not in mercs():
                who = mercs()[0]
            _put_at(who, middle, 1)
            call('IgniteExplosion(%d,%d,%d,0,%d,%d,0)' % (who, middle % GRID * 10 + 5, middle // GRID * 10 + 5, middle,
                                                           const(item)))
            if not settle('%s in a room of %d tiles' % (item, len(grids))):
                for i in range(20):
                    if m(i, 'bActive'):
                        say(i, 'life', m(i, 'bLife'), 'grid', m(i, 'sGridNo'), 'animation', m(i, 'usAnimState'),
                            'frame', m(i, 'usAniCode'), 'dead', hex(m(i, 'uiStatusFlags')))
            seconds(2)
            answer(False)
        for gas in ('VERY_SMALL_CREATURE_GAS', 'SMALL_CREATURE_GAS', 'LARGE_CREATURE_GAS'):
            call('NewSmokeEffect(%d,%d,0,%d)' % (middle, const(gas), who))
            seconds(3)
        screenshot('room_%d' % middle)
    seconds(30)

