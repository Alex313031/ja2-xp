"""Whole quests from start to end, in the way a player does them"""
from npc_tools import *

DONE, OPEN = 2, 1


def _quest(name):
    return v('gubQuest[%d]' % const('QUEST_' + name))


def _finished(name, result=DONE):
    check(_quest(name) == result, 'quest', name, 'has the state', _quest(name), 'instead of', result)


def _friend():
    """Everybody likes to talk to us"""
    call('IncrementTownLoyaltyEverywhere(100000)')
    for who in mercs():
        put(merc(who) + '.bLeadership', 100)
        put('gMercProfiles[%d].bLeadership' % m(who, 'ubProfile'), 100)
    for profile in range(57, 156):
        put('gMercProfiles[%d].bApproached' % profile, 0)


def _speak(profile, *approaches, until=lambda: False, who=None):
    """A conversation, choices in this order"""
    other = person(profile)
    if not check(other is not None, name_of(profile), 'is not here'):
        raise Stop
    who = mercs()[0] if who is None else who
    if start_talking(who, other):
        for approach in approaches:
            if until() or not v('gfInTalkPanel'):
                break
            choose(approach)
        if v('gfInTalkPanel'):
            stop_talking()
    silence()


def _wait_near(profile, condition, limit=60):
    """Stays close to a person until something has happened"""
    for _ in range(limit):
        if condition():
            return True
        silence()
        other = person(profile)
        if other is not None and on('GAME_SCREEN'):
            beside(mercs()[0], other)
        seconds(2)
    return condition()


def _put_near(who, grid):
    """To a free place near a point of the map"""
    for distance in range(2, 15):
        for place in (grid + distance, grid - distance, grid + distance * GRID, grid - distance * GRID):
            if on_map(place) and flag('NewOKDestination(&%s,%d,1,0)' % (merc(who), place)):
                call('TeleportSoldier(&%s,%d,1)' % (merc(who), place))
                call('EVENT_StopMerc(&%s,%d,%d)' % (merc(who), place, m(who, 'bDirection')))
                return


def _arrive(profile, grid, done, others=()):
    """An escorted person walks to the goal, a merc and the others are close"""
    for _ in range(6):
        if done() or person(profile) is None:
            break
        for who in [mercs()[0]] + [person(i) for i in others] + [person(profile)]:
            if who is not None:
                _put_near(who, grid)
        frames(10)
        walk_near(person(profile), grid, 2)
        for _ in range(8):
            seconds(1)
            silence()
    return done()


def _in_team(profile):
    other = person(profile)
    return other is not None and other < 20


def _on_team_anywhere(profile):
    return any(m(i, 'bActive') and m(i, 'ubProfile') == profile for i in range(20))


def _days(hours):
    """Time passes on the map, messages are closed"""
    pass_days(hours)
    end_meanwhile()


def _go(name):
    """To another sector, with all who are in the squad"""
    if not map_screen():
        raise Stop
    visit(name)
    silence()


@full_only
def letter():
    """The letter for Miguel, food for Omerta, Ira joins"""
    LETTER = const('LETTER')
    leave_sector()
    until(15)
    visit('A9')
    _friend()
    who = mercs()[0]
    hand_over(who, person(101), LETTER)
    say('letter shown', v('gubFact[13]'))
    _wait_near(101, lambda: person(101) is None, 90)
    say('Fatima has left', person(101) is None)
    _go('A10')
    check(_wait_near(101, lambda: v('gbWorldSectorZ') == 1 or not on('GAME_SCREEN'), 90), 'Fatima does not lead us into the hideout')
    wait(lambda: on('GAME_SCREEN') and not v('gfFadeIn'), 30)
    seconds(3)
    check(v('gbWorldSectorZ') == 1, 'not in the hideout')
    _wait_near(57, lambda: v('gubFact[22]'), 40)
    hand_over(mercs()[0], person(57), LETTER)
    _wait_near(57, lambda: v('gubFact[27]'), 40)
    _finished('DELIVER_LETTER') if v('gubFact[27]') else fail('Miguel does not trust us')
    screenshot('hideout')
    _speak(59, 'recruit', 'recruit')
    _wait_near(59, lambda: _in_team(59), 20)
    check(_in_team(59), 'Ira does not join')
    free('Miguel')
    save(5, 'hideout')
    _go('D13')
    _friend()
    _speak(100, 'friendly', 'direct', 'friendly', 'direct', until=lambda: v('gubFact[49]'))
    check(v('gubFact[49]'), 'the priest does not help Omerta')
    map_screen()
    _days(48)
    _finished('FOOD_ROUTE')


@full_only
def skyrider_speaks():
    """Opening the map while somebody speaks who is not here"""
    call('SetUpHelicopterForPlayer(13,2)')
    call('InitalizeStaticExternalNPCFaces()')
    call('HeliCharacterDialogue(pSkyRider,%d)' % const('HOVERING_A_WHILE'))
    check(wait(lambda: v('gpCurrentTalkingFace') != 0, 10), 'nobody speaks')
    frames(10)
    key('m')
    check(wait(lambda: on('MAP_SCREEN'), 10), 'no map')
    seconds(2)


@full_only
def skyrider():
    """Escorting Skyrider to his helicopter, with a stop in the wrong sector"""
    leave_sector()
    until(15)
    visit('C16')
    _friend()
    _speak(97, 'friendly', 'direct', 'friendly', 'direct', until=lambda: _in_team(97))
    if not check(_in_team(97), 'Skyrider does not come with us'):
        return
    _finished('ESCORT_SKYRIDER', OPEN)
    _speak(97)              # he answers as a member of the team
    _go('C15')
    # An old body on the way
    grid = m(person(97), 'sGridNo')
    place = next(g for g in range(grid + 2, grid + 8) if flag('NewOKDestination(&%s,%d,1,0)' % (merc(person(97)), g)))
    body = '((ROTTING_CORPSE_DEFINITION*)%d)' % v('(unsigned long)calloc(1,sizeof(ROTTING_CORPSE_DEFINITION))')
    for field, x in (('ubType', const('ROTTING_STAGE2')), ('sGridNo', place), ('ubProfile', NOBODY_SPECIAL),
                     ('bVisible', 1)):
        put('%s->%s' % (body, field), x)
    call('AddRottingCorpse(%s)' % body)
    call('LookForAndMayCommentOnSeeingCorpse(&%s,%d,0)' % (merc(person(97)), place))
    _go('B13')
    seconds(5)
    silence()
    _arrive(97, 8842, lambda: _quest('ESCORT_SKYRIDER') == DONE)
    _finished('ESCORT_SKYRIDER')
    check(not _in_team(97), 'Skyrider is still in the team')
    free('Skyrider')


@full_only
def tourists():
    """John and Mary to the airport"""
    leave_sector()
    until(15)
    visit('A2')
    _friend()
    _speak(118, 'friendly', 'direct', 'friendly')
    if not check(_in_team(118) and _in_team(119), 'John and Mary do not come with us'):
        return
    _finished('ESCORT_TOURISTS', OPEN)
    map_screen()
    save(5, 'tourists')
    visit('B13')
    _arrive(118, 8228, lambda: _quest('ESCORT_TOURISTS') == DONE, (119,))
    _finished('ESCORT_TOURISTS')
    check(not _on_team_anywhere(118) and not _on_team_anywhere(119), 'John or Mary is still in the team')
    free('John')
    map_screen()
    _days(30)


@full_only
def abandon():
    """Sending escorted people away, on the map and in the sector, and taking them along again"""
    leave_sector()
    until(15)
    visit('A2')
    _friend()
    _speak(118, 'friendly', 'direct', 'friendly')
    if not check(_in_team(118) and _in_team(119), 'John and Mary do not come with us'):
        return
    remember()
    for profile in (118, 119):
        # In the open sector they leave after an answer
        call('UnEscortEPC(&%s)' % merc(person(profile)))
        silence()
        say(name_of(profile), 'sent away here, in the team', _in_team(118), _in_team(119))
        free('abandoned')
        go_back()
    for profile in (118, 119):
        _go('B2')
        map_screen()
        call('UnEscortEPC(&%s)' % merc(person(profile)))
        check(wait(lambda: not _on_team_anywhere(118) and not _on_team_anywhere(119), 30), 'they are still in the team')
        seconds(3)
        save(6, 'abandoned')
        enter_sector('B2')
        silence()
        say('after', name_of(profile), 'here', person(118), person(119))
        for other in (118, 119):
            if check(person(other) is not None, name_of(other), 'has disappeared'):
                _speak(other, 'friendly', 'direct', 'recruit')
        say('again in the team', _in_team(118), _in_team(119))
        free('taken along again')
        go_back()


def _tourists(people, vehicles, fits):
    """John and Mary are asked to come along, with so many people and vehicles in the team"""
    for name, model in (('F12', 'ICECREAM'), ('L10', 'HUMMER'))[:vehicles]:
        call('SetFactTrue(FACT_OK_USE_%s)' % model)
        clear_sector(name)
        visit(name)
        car = next(i for i in range(156) if m(i, 'bActive') and m(i, 'ubProfile') == const('PROF_' + model))
        check(flag('PutSoldierInVehicle(&%s,%d)' % (merc(5), m(car, 'bVehicleID'))), 'cannot get into the car')
        seconds(2)
        check(flag('ExitVehicle(&%s)' % merc(5)), 'cannot get out')
        seconds(2)
        map_screen()
    visit('A2')
    _friend()
    who = mercs()[0]
    for profile in list(range(0, 40)):
        if v('CountNonVehiclesOnPlayerTeam()') >= people:
            break
        if v('gMercProfiles[%d].bMercStatus' % profile) != 0 or _on_team_anywhere(profile):
            continue
        address = '((MERC_HIRE_STRUCT*)%d)' % v('(unsigned long)calloc(1,sizeof(MERC_HIRE_STRUCT))')
        for field, x in (('ubProfileID', profile), ('sSectorX', 2), ('sSectorY', 1), ('fUseLandingZoneForArrival', 0),
                         ('ubInsertionCode', const('INSERTION_CODE_CENTER')), ('iTotalContractLength', 7)):
            put('%s->%s' % (address, field), x)
        call('HireMerc(%s)' % address)
        answer()
    frames(20)
    slots = [i for i in range(20) if m(i, 'bActive')]
    cars = [i for i in slots if m(i, 'uiStatusFlags') & const('SOLDIER_VEHICLE')]
    say('team', v('CountNonVehiclesOnPlayerTeam()'), 'cars', cars)
    check(len(slots) == people + vehicles and len(cars) == vehicles, 'slots', slots)
    remember()
    for profile, records_ in ((118, 10), (119, 16)):
        force(who, profile, records_)
        seconds(2)
        silence()
        say(name_of(profile), 'team', v('CountNonVehiclesOnPlayerTeam()'), 'John', _in_team(118), 'Mary', _in_team(119))
        check(_in_team(118) == _in_team(119), 'only one of the two is in the team')
        check(bool(_in_team(118)) == fits, 'John in the team', _in_team(118), 'but there is room:', fits)
        check(person(118) is not None and person(119) is not None, 'one of the two is gone')
        screenshot('asked_%d' % profile)
        go_back()


@full_only
def tourists_full_team():
    """John and Mary, when there is only one free place in the team"""
    leave_sector()
    until(15)
    _tourists(17, 0, True)


@full_only
def tourists_vehicles():
    """John and Mary, 16 people and two vehicles: the last two places"""
    leave_sector()
    until(15)
    _tourists(16, 2, True)


@full_only
def tourists_no_place():
    """John and Mary, 17 people and two vehicles: only one place"""
    leave_sector()
    until(15)
    _tourists(17, 2, False)


@full_only
def joey():
    """Martha's son, who has to be frightened into coming home"""
    leave_sector()
    until(15)
    visit('G8')
    _friend()
    _speak(109, 'friendly', 'direct', 'friendly', 'direct', until=lambda: _quest('RUNAWAY_JOEY') == OPEN)
    _finished('RUNAWAY_JOEY', OPEN)
    map_screen()
    visit('D4-1')
    if not check(person(90) is not None, 'Joey is not in the mine of San Mona'):
        return
    _friend()
    _speak(90, 'friendly', 'direct', 'threaten', 'threaten', 'recruit', 'recruit', until=lambda: _in_team(90))
    if not _in_team(90):
        force(mercs()[0], 90, 7)
        seconds(2)
        silence()
    if not check(_in_team(90), 'Joey does not come with us'):
        return
    _go('G8')
    _arrive(90, m(person(109), 'sGridNo'), lambda: _quest('RUNAWAY_JOEY') == DONE)
    _finished('RUNAWAY_JOEY')
    check(not _on_team_anywhere(90), 'Joey is still in the team')
    stop_talking()
    free('Martha')


@full_only
def maria():
    """The vest of Angel, his sister Maria in the house of Madame Layla"""
    leave_sector()
    until(15)
    visit('C6')
    _friend()
    who = mercs()[0]
    _speak(89, 'friendly', 'friendly', 'direct')
    if v('gubFact[114]'):
        hand_over(who, person(89), const('MONEY'), v('Item[LEATHER_JACKET_W_KEVLAR].usPrice'))
        seconds(4)
        silence()
    _friend()
    _speak(89, 'friendly', 'direct', 'friendly')
    if _quest('RESCUE_MARIA') != OPEN:
        force(who, 89, 11)
        silence()
    _finished('RESCUE_MARIA', OPEN)
    _go('C5')
    who = next(i for i in mercs() if m(i, 'ubBodyType') < 3)       # only men are let in
    _speak(107, 'friendly', 'direct', who=who)
    hand_over(who, person(107), const('MONEY'), 400)
    seconds(8)
    silence()
    say('paid', v('gubFact[94]'))
    _speak(88, 'friendly', 'direct', 'recruit', until=lambda: _in_team(88), who=who)
    seconds(3)
    silence()
    if not check(_in_team(88), 'Maria does not come with us'):
        return
    save(5, 'maria')
    _go('C6')
    _arrive(88, m(person(89), 'sGridNo'), lambda: _quest('RESCUE_MARIA') == DONE)
    _finished('RESCUE_MARIA')
    seconds(20)
    silence()
    free('Angel')


@full_only
def dynamo():
    """The prison: Dynamo is freed, paid and joins, his brother Matt is happy"""
    leave_sector()
    until(15)
    visit('I14')
    _friend()
    _speak(148, 'friendly', 'direct', 'friendly', 'direct')
    say('quest', _quest('FREE_DYNAMO'))
    _go('J9')
    _friend()
    other = person(66)
    put(merc(other) + '.bLife', m(other, 'bLifeMax'))
    put(merc(other) + '.bBleeding', 0)
    for _ in range(4):
        _speak(66, 'friendly', 'direct', 'recruit', until=lambda: _in_team(66))
        seconds(2)
        silence()
        if _in_team(66):
            break
    check(_in_team(66), 'Dynamo does not join')
    _go('I14')
    _speak(148, 'friendly', 'direct')
    seconds(3)
    silence()
    free('Matt')


@full_only
def marriage():
    """A woman of the team marries Daryl"""
    leave_sector()
    until(15)
    visit('F10')
    _friend()
    who = next((i for i in mercs() if v('gMercProfiles[%d].bSex' % m(i, 'ubProfile')) == const('FEMALE')), None)
    if who is None:
        return fail('no woman in the team')
    profile, before = m(who, 'ubProfile'), len(mercs())
    _speak(150, 'friendly', 'direct', 'friendly', who=who)
    if v('gMercProfiles[150].bNPCData') != profile:
        force(who, 150, 10)
        silence()
    for _ in range(40):
        silence()
        seconds(2)
        if not _on_team_anywhere(profile):
            break
    check(not _on_team_anywhere(profile), 'she is still in the team')
    check(len(mercs()) == before - 1, 'mercs', len(mercs()))
    seconds(10)
    silence()
    free('Daryl')
    map_screen()
    _days(24)
    visit('F10')
    seconds(5)


@full_only
def hospital():
    """Wounded mercs are treated, for money"""
    leave_sector()
    until(15)
    visit('F8')
    _friend()
    for i in mercs()[:3]:
        put(merc(i) + '.bLife', 40)
    hurt = mercs()[:3]
    for doctor in (80, 69):
        if person(doctor) is None or any(m(i, 'bAssignment') == const('ASSIGNMENT_HOSPITAL') for i in hurt):
            continue
        for i in hurt[::-1]:
            beside(i, person(doctor))
        _speak(doctor, 'direct', 'friendly', 'direct', who=hurt[0])
        if v('gubFact[149]'):
            hand_over(hurt[0], person(doctor), const('MONEY'), 100)
            hand_over(hurt[0], person(doctor), const('MONEY'), 3000)
        seconds(5)
        silence()
        say(name_of(doctor), [m(i, 'bAssignment') for i in hurt])
    if check(any(m(i, 'bAssignment') == const('ASSIGNMENT_HOSPITAL') for i in hurt), 'nobody is treated'):
        save(5, 'hospital')
        map_screen()
        _days(3 * 24)
        say('life', [m(i, 'bLife') for i in hurt], [m(i, 'bAssignment') for i in hurt])
        check(all(m(i, 'bLife') > 45 for i in hurt if m(i, 'bAssignment') != const('ASSIGNMENT_HOSPITAL')), 'no better health')


@full_only
def boxing():
    """Three fights in the club of Kingpin, then the boxers are dead when we come again"""
    leave_sector()
    until(15)
    visit('D5')
    _friend()
    who = mercs()[0]
    home = m(person(87), 'sGridNo')
    ring = next(g for g in range(8000, 14000) if v('gubWorldRoomInfo[%d]' % g) == const('BOXING_RING'))
    inside = [g for g in range(8000, 14000) if v('gubWorldRoomInfo[%d]' % g) == const('BOXING_RING')
              and flag('NewOKDestination(&%s,%d,1,0)' % (merc(who), g))]
    x, y = home % GRID, home // GRID
    corner = min(inside, key=lambda g: (g % GRID - x) ** 2 + (g // GRID - y) ** 2)
    say('ring', ring, len(inside), 'Darren', home, 'corner', corner)
    won = 0
    for fight in range(3):
        _friend()
        _speak(87, 'friendly', 'direct', who=who)
        if not v('gubFact[99]'):
            force(who, 87, 13)
        hand_over(who, person(87), const('MONEY'), 2000)
        started = _wait_near(87, lambda: v('gTacticalStatus.bBoxingState') != 0, 40)
        if not started:
            say('Darren does not start by himself')
            force(who, 87, 20)
        if not check(wait(lambda: v('gTacticalStatus.bBoxingState') != 0, 20), 'no fight', fight + 1):
            return
        for slot in (HAND, SECOND_HAND):
            give(who, slot, 0)
        put(merc(who) + '.bStrength', 100)
        call('TeleportSoldier(&%s,%d,1)' % (merc(who), corner))
        call('BoxingMovementCheck(&%s)' % merc(who))
        check(wait(lambda: v('gTacticalStatus.bBoxingState') == const('BOXING'), 60), 'the boxer does not come, state',
              v('gTacticalStatus.bBoxingState'))
        screenshot('fight_%d' % (fight + 1))
        boxer = next((i for i in range(20, 156) if m(i, 'bActive') and m(i, 'uiStatusFlags') & const('SOLDIER_BOXER')), None)
        say('fight', fight + 1, 'boxer', boxer, 'state', v('gTacticalStatus.bBoxingState'))
        if boxer is not None:
            for _ in range(30):
                if v('gTacticalStatus.bBoxingState') != const('BOXING'):
                    break
                heal(who)
                put(merc(who) + '.bActionPoints', 25)       # with 100 left over the merc loses all breath
                if v('gTacticalStatus.ubCurrentTeam') == 0:
                    # the last one dies in the ring
                    call('EVENT_SoldierGotHit(&%s,0,%d,30,2,320,%d,%d,0,0,0)' % (
                        merc(boxer), 90 if fight == 2 else 20, who, const('FIRE_WEAPON_NO_SPECIAL')))
                    seconds(3)
                    if v('gTacticalStatus.uiFlags') & const('INCOMBAT') and v('gTacticalStatus.ubCurrentTeam') == 0:
                        key('d')
                seconds(2)
        check(wait(lambda: v('gTacticalStatus.bBoxingState') == 0, 120), 'the fight does not end, state',
              v('gTacticalStatus.bBoxingState'))
        silence()
        won += v('gfLastBoxingMatchWonByPlayer')
        say('won', v('gfLastBoxingMatchWonByPlayer'), 'life and breath of the merc', m(who, 'bLife'), m(who, 'bBreath'),
            'boxer', boxer is not None and (m(boxer, 'bLife'), m(boxer, 'bBreath')))
        if v('gfLastBoxingMatchWonByPlayer') and fight < 2:
            # Darren climbs over the ropes if the merc stands behind the ring, then he forgets it (KNOWN_ISSUES.md)
            d = person(87)
            check(wait(lambda: v('FindObj(&%s,MONEY)' % merc(who)) != -1, 60), 'no winnings, Darren', m(d, 'sGridNo'),
                  'action', m(d, 'ubPendingAction'), 'merc', m(who, 'sGridNo'), 'money',
                  [m(d, 'inv[%d].uiMoneyAmount' % i) for i in range(19) if m(d, 'inv[%d].usItem' % i) == const('MONEY')])
        for slot in range(BIG_POCKET, 19):
            give(who, slot, 0)
        seconds(3)
        silence()
        stop_talking()
        free('fight %d' % (fight + 1))
    check(won >= 2, 'only', won, 'fights are won')
    _go('C6')
    _go('D5')
    _speak(87, 'friendly', 'direct', who=mercs()[0])
    free('Darren')


@full_only
def boxers_missing():
    """Darren without boxers"""
    leave_sector()
    until(15)
    visit('D5')
    who = mercs()[0]
    for i in range(3):
        boxer = v('WhoIsThere2(gsBoxerGridNo[%d],0)' % i)
        if boxer != const('NOBODY'):
            call('TacticalRemoveSoldier(%d)' % boxer)
        put('gubBoxerID[%d]' % i, const('NOBODY'))
    _speak(87, 'friendly', 'direct', 'friendly', 'direct', who=who)
    _speak(86, 'friendly', 'direct', who=who)
    free('Darren')


@full_only
def terrorists():
    """Carmen, the files in the laptop, and the heads of the terrorists"""
    leave_sector()
    until(15)
    visit('C13')
    if person(78) is None:
        return say('Carmen is not here')
    _friend()
    who = mercs()[0]
    _speak(78, 'friendly', 'direct', 'friendly', 'direct', until=lambda: _quest('KILL_TERRORISTS') == OPEN)
    _finished('KILL_TERRORISTS', OPEN)
    heads = [const('HEAD_%d' % i) for i in range(2, 8)]
    for head in heads:
        if person(78) is None:
            map_screen()
            _days(26)
            visit('C13')
        if person(78) is None:
            say('Carmen has left before head', head, 'heads to go', v('gMercProfiles[78].bNPCData'))
            break
        hand_over(mercs()[0], person(78), head)
        seconds(15)
        silence()
        say('head', head, 'left', v('gMercProfiles[78].bNPCData'), 'Carmen', person(78))
    map_screen()
    visit('C13')
    seconds(3)
    silence()
    if person(78) is not None:
        _speak(78, 'friendly', 'direct')
    free('Carmen')


@full_only
def robot():
    """The scientist builds the robot, which joins"""
    leave_sector()
    until(15)
    name = move_scientist()
    visit(name)
    _friend()
    who = mercs()[0]
    for _ in range(3):
        _speak(146, 'friendly', 'direct', 'friendly', 'direct', until=lambda: v('gubFact[198]'))
    if not check(v('gubFact[198]'), 'he does not talk about his robot'):
        return
    for item in ('C7', 'VIDEO_CAMERA'):
        hand_over(who, person(146), const(item))
        seconds(3)
        silence()
        hand_over(who, person(146), const(item))        # he asks first if it is meant
    say('robot parts', v('gubFact[199]'), v('gubFact[204]'))
    map_screen()
    _days(40)
    visit(name)
    _friend()
    _speak(146, 'friendly', 'direct')
    seconds(5)
    silence()
    check(any(m(i, 'bActive') and m(i, 'uiStatusFlags') & const('SOLDIER_ROBOT') for i in range(20)), 'no robot in the team')
    screenshot('robot')
    free('Madlab')
    save(5, 'robot')
    map_screen()
    _days(1)


@full_only
def vehicle():
    """Dave sells the Hummer"""
    leave_sector()
    until(15)
    visit('L10')
    _friend()
    who = mercs()[0]
    _speak(115, 'friendly', 'direct', 'friendly', 'direct')
    hand_over(who, person(115), const('MONEY'), 10000)
    seconds(5)
    silence()
    map_screen()
    _days(26)
    visit('L10')
    _speak(115, 'friendly', 'direct')
    say('vehicles', v('ubNumberOfVehicles'))
    free('Dave')


@full_only
def empty_cabinet():
    """Armand and Sergeant Krott want to give us something from a cabinet that we have emptied before"""
    leave_sector()
    until(15)
    for name, profile, item, record in (('L11', 122, 219, 5), ('H13', 121, 55, 7)):
        clear_sector(name)
        visit(name)
        _friend()
        who, places = mercs()[0], []
        for i in range(v('guiNumWorldItems')):
            if v('gWorldItems[%d].fExists' % i) and v('gWorldItems[%d].o.usItem' % i) == item:
                places.append(v('gWorldItems[%d].sGridNo' % i))
                call('RemoveItemFromPool(%d,%d,0)' % (places[-1], i))
        check(places, 'item', item, 'is not in', name)
        say(name_of(profile), 'item', item, 'was at', places)
        if profile == 122:
            _speak(profile, 'threaten')
        else:
            force(who, profile, record)
        seconds(30)
        silence()
        free(name_of(profile))
        screenshot(name)
        map_screen()
