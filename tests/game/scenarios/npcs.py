"""Talking to all people in the campaign"""
from npc_tools import *

MONEY_AMOUNTS = 100, 500, 1000, 5000, 20000


def _used(profile):
    return [i for i, r in records(profile).items() if v(r + 'fFlags') & 1]


def _talk(who, profile):
    """All choices of the panel, several times"""
    name = name_of(profile)
    if start_talking(who, person(profile)):
        for approach in ('friendly', 'friendly', 'repeat', 'direct', 'direct', 'threaten', 'recruit', 'recruit'):
            if not v('gfInTalkPanel') or not on('GAME_SCREEN'):
                break
            choose(approach)
        if v('gfInTalkPanel'):
            stop_talking()
    say('  ', name, 'records', _used(profile), screen_name())
    free(name)


def _gifts(who, profile):
    """All items that this person knows, money, and something useless"""
    items = {v(r + 'sRequiredItem') for r in records(profile).values()} - {const('MONEY')}
    gifts = [(const('MONEY'), x) for x in MONEY_AMOUNTS] + [(const('STRING'), 0)] + \
            [({ANY_ITEM: const('CANTEEN'), ANY_RIFLE: const('C7')}.get(i, i), 0) for i in sorted(items) if i > 0]
    for item, money in gifts:
        other = person(profile)
        if other is None or not on('GAME_SCREEN') or not m(other, 'bNeutral') or v('gTacticalStatus.uiFlags') & const('INCOMBAT'):
            go_back()
            other = person(profile)
        hand_over(who, other, item, money)
        if v('gfInTalkPanel'):
            stop_talking()
        free('%s got %d %d' % (name_of(profile), item, money))
    say('  ', name_of(profile), 'after', len(gifts), 'gifts', _used(profile), screen_name())


def _effects(profile):
    """Says what a record has changed, for reading the results"""
    other = person(profile)
    if on('MSG_BOX_SCREEN'):
        say('     -> message')
        screenshot('message_%d' % profile)
        silence()
    if not on('GAME_SCREEN'):
        say('     ->', screen_name())
    elif other is None:
        say('     -> gone')
    elif other < 20:
        say('     -> in the team')
    elif not m(other, 'bNeutral') or v('gTacticalStatus.uiFlags') & const('INCOMBAT'):
        say('     -> hostile')


def _records(who, profile):
    """Each record of the dialogue file, those with an action start from the saved game"""
    name, clean = name_of(profile), True
    # Read before the first one is used, the dialogue file of somebody who joins the team is removed
    todo = [(number, v(r + 'sActionData'), v(r + 'ubStartQuest') not in (0, 255) or v(r + 'usGiftItem'))
            for number, r in records(profile).items()]
    for number, action, more in todo:
        if action == const('NPC_ACTION_END_DEMO'):
            continue
        special = action or more
        for yes in (True, False) + (('lie',) if action == const('NPC_ACTION_PROMPT_PLAYER_TO_LIE') else ()):
            other = person(profile)
            if special and not clean or other is None or not on('GAME_SCREEN') or not m(other, 'bNeutral') or \
                    v('gTacticalStatus.uiFlags') & const('INCOMBAT'):
                go_back()
            clean = not special
            say('  ', name, 'record', number, 'action', action, {True: '', False: 'no'}.get(yes, yes))
            asked = force(who, profile, number, yes)
            seconds(2)
            silence(yes=yes)
            if v('gfInTalkPanel') and on('GAME_SCREEN'):
                stop_talking()
            seconds(1)
            _effects(profile)
            if not asked:
                break


def _all(only=None):
    """Everything with all people of this sector"""
    remember()
    say(*map(name_of, people()))
    for profile in people():
        if only and profile not in only:
            continue
        for part in (_talk, _gifts, _records):
            part(mercs()[0], profile)
            go_back()


def _sectors(*names, only=None):
    leave_sector()
    until(15)
    for name in names:
        visit(name)
        say(name)
        _all(only)
        map_screen()


@demo_only
def demo_village():
    """Jake and Gabby"""
    _all()


@demo_only
def demo_end():
    """Gabby ends the demo and the program"""
    remember()
    number = next(i for i, r in records(104).items() if v(r + 'sActionData') == const('NPC_ACTION_END_DEMO'))
    beside(mercs()[0], person(104))
    force(mercs()[0], 104, number)
    check(wait(lambda: on('DEMO_EXIT_SCREEN'), 20), 'the demo does not end, screen', screen_name())
    seconds(16)
    screenshot('demo_end')
    check(program_ends(), 'the program does not end properly')


@demo_only
def demo_basement():
    """Dynamo. There are enemies in view on arrival"""
    call('PlaceGroupInSector(%d,1,15,1,16,1,0)' % m(m_first(), 'ubGroupID'))
    call('SetCurrentWorldSector(1,16,1)')           # like at the end of the stairs
    check(wait(lambda: v('gTacticalStatus.uiFlags') & const('INCOMBAT'), 20), 'the enemies do not see us')
    put('gfEnteringMapScreen', 0)                   # only because we did not use the stairs
    seconds(3)
    silence()
    kill_enemies()
    wait(lambda: not v('gTacticalStatus.uiFlags') & const('INCOMBAT'), 60)
    silence()
    _all()


@full_only
def omerta():
    """People in Omerta"""
    _sectors('A10', 'A9')


@full_only
def omerta_basement():
    """People in the hideout below Omerta"""
    _sectors('A10-1')


@full_only
def drassen():
    """People in Drassen"""
    _sectors('B13', 'C13')


@full_only
def drassen_mine():
    """The priest, the workers and the head of a mine"""
    _sectors('D13', 'C16')


@full_only
def san_mona():
    """People in San Mona"""
    _sectors('C6')


@full_only
def san_mona_west():
    """The house of Madame Layla and the shops"""
    _sectors('C5')


@full_only
def san_mona_south():
    """Kingpin, his club and the fighters"""
    _sectors('D5', 'D4')


@full_only
def cambria():
    """People in Cambria"""
    _sectors('G8', 'G9')


@full_only
def cambria_hospital():
    """The hospital"""
    _sectors('F8', 'F9')


@full_only
def cambria_mine():
    """The mine of Cambria and the farms"""
    _sectors('H8', 'F10', 'F12', 'H11')


@full_only
def estoni():
    """People in Estoni"""
    _sectors('I6')


@full_only
def tixa():
    """The prison"""
    _sectors('J9', 'J9-1')


@full_only
def alma():
    """Officers in Alma"""
    _sectors('H13')


@full_only
def alma_mine():
    """The mine of Alma"""
    _sectors('I14')


@full_only
def grumm():
    """People in Grumm"""
    _sectors('H1', 'H2', 'H3')


@full_only
def chitzena():
    """People in Chitzena"""
    _sectors('A2', 'B2')


@full_only
def balime():
    """People in Balime"""
    _sectors('L11', 'L12')


@full_only
def orta():
    """The laboratory and its guard"""
    _sectors('K4', 'K4-1')


@full_only
def gas_station():
    """The car dealer"""
    _sectors('L10')


def _place_of(profile):
    x, y, z = (v('gMercProfiles[%d].%s' % (profile, f)) for f in ('sSectorX', 'sSectorY', 'bSectorZ'))
    return chr(64 + y) + str(x) + ('-%d' % z if z else '') if x > 0 else None


@full_only
def terrorists():
    """The terrorists, who are in other places in each campaign"""
    guests = {}
    for i in range(6):
        profile = v('gubTerrorists[%d]' % i)
        place = profile and _place_of(profile)
        if place:
            guests.setdefault(place, []).append(profile)
    say({k: [name_of(i) for i in x] for k, x in guests.items()})
    check(guests, 'there are no terrorists')
    for place, profiles in guests.items():
        _sectors(place, only=profiles)


@full_only
def scientist():
    """The scientist with the robot, who comes later"""
    move_scientist()
    _sectors(_place_of(146), only=[146])


@full_only
def later_guests():
    """Joey in the mine and the rat catcher"""
    call('HandleNPCDoAction(75,%d,0)' % const('NPC_ACTION_ADD_RAT'))
    for field, x in (('sSectorX', 4), ('sSectorY', 4), ('bSectorZ', 1)):
        put('gMercProfiles[90].' + field, x)
    say('rat', _place_of(81))
    _sectors(_place_of(90), only=[90])
    if check(_place_of(81), 'the rat catcher does not come'):
        _sectors(_place_of(81), only=[81])


@full_only
def target_leaves():
    """The one who should get an item goes away, or somebody else stands there"""
    leave_sector()
    visit('A9')
    who, instead = mercs()[:2]
    other = person(101)
    home = m(other, 'sGridNo')
    away = next(g for g in range(home + GRID * 6, home + GRID * 12) if on_map(g) and
                flag('NewOKDestination(&%s,%d,1,0)' % (merc(other), g)))
    for moment in ('at the start', 'in the animation'):
        for somebody in (False, True):
            for slot in (HAND, -1):         # out of the inventory or directly from the cursor
                case = '%s, %s, slot %d' % (moment, 'another one there' if somebody else 'nobody there', slot)
                say(case)
                call('TeleportSoldier(&%s,%d,1)' % (merc(instead), away + 3))
                call('TeleportSoldier(&%s,%d,1)' % (merc(other), home))
                beside(who, other)
                give(who, HAND, 'CANTEEN')
                if moment == 'in the animation':
                    call('SoldierGiveItem(&%s,&%s,&%s.inv[5],%d)' % (merc(who), merc(other), merc(who), slot))
                    call('SetEngagedInConvFromPCAction(&%s)' % merc(who))
                    check(wait(lambda: m(who, 'usAnimState') == const('GIVE_ITEM'), 10, 1), 'the item is not given,', case)
                call('TeleportSoldier(&%s,%d,1)' % (merc(other), away))
                if somebody:
                    call('TeleportSoldier(&%s,%d,1)' % (merc(instead), home))
                if moment == 'at the start':
                    # As if it had been given before the walk
                    put(merc(who) + '.pTempObject', v('(unsigned long)%s' % new_object('CANTEEN')))
                    for field, x in (('sPendingActionData2', home), ('bPendingActionData3', 0),
                                     ('uiPendingActionData4', other), ('bPendingActionData5', slot)):
                        put('%s.%s' % (merc(who), field), x)
                    for i in (who, other):
                        put(merc(i) + '.uiStatusFlags', m(i, 'uiStatusFlags') | const('SOLDIER_ENGAGEDINACTION'))
                    call('EVENT_SoldierBeginGiveItem(&%s)' % merc(who))
                seconds(3)
                silence()
                check(not m(who, 'pTempObject'), 'the item is still used,', case)
                for i in (who, other):
                    check(not m(i, 'uiStatusFlags') & const('SOLDIER_ENGAGEDINACTION'), 'soldier', i, 'stays engaged,', case)
                free(case)
