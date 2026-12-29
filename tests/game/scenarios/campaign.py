"""Map screen: travelling, battles, assignments, events, long games"""
import campaign_tools
from campaign_tools import *


@full_only
def travel_on_foot():
    """Several sectors with real clicks, then back into a sector"""
    who = mercs()[0]
    leave_sector()
    for name in ('A10', 'B10', 'B11'):
        clear_sector(name)
    if send(who, 'A10', 'B10', 'B11'):
        screenshot('route')
        check(pass_days(24, each=lambda: where(who) == 'B11' and not m(who, 'fBetweenSectors')), 'not arrived')
        check(where(who) == 'B11', 'in the wrong sector', where(who))
    screenshot('arrived')
    enter_sector('B11')
    check(len(mercs()) == 6, 'mercs in the sector:', mercs())


def _attack(how, admins=2, troops=2, elites=0):
    who = mercs()[0]
    leave_sector()
    enemies('A10', admins, troops, elites)
    send(who, 'A10')
    pass_days(6, how, lambda: v('gfPreBattleInterfaceActive'))
    seconds(3)
    screenshot('before_battle')
    result = battle(how)
    say('result', result, 'enemies left', v(info('A10', 'ubNumAdmins')), v(info('A10', 'ubNumTroops')))
    if any(m(i, 'bLife') > 0 for i in range(6)):
        pass_days(12)
    else:
        # The end of the team, but not of the game: new mercs can be hired
        check(on('MAP_SCREEN'), 'after the defeat on', screen_name())
        check(not flag('AllowedToTimeCompress()'), 'time passes without mercs')
        call('RequestTriggerExitFromMapscreen(MAP_EXIT_TO_LAPTOP)')
        check(wait(lambda: on('LAPTOP_SCREEN'), 20), 'no laptop after the defeat')
        seconds(2)
        map_screen()
    for i in range(6):
        say('merc', i, where(i) if m(i, 'bActive') else 'gone', 'life', m(i, 'bLife'))


@full_only
def attack_auto_won():
    """Attack on a weak garrison, automatic battle"""
    _attack(AUTO, 1, 0)


@full_only
def attack_auto_lost():
    """Attack on a much too strong garrison"""
    for i in mercs()[1:]:
        put(merc(i) + '.bLife', 20)
    _attack(AUTO, 0, 0, 30)


@full_only
def attack_fight():
    """Attack on a garrison, fight in the sector"""
    _attack(FIGHT)


@full_only
def attack_retreat():
    """Retreat before the battle"""
    _attack(RETREAT)


def _days(days, difficulty, how=AUTO):
    """The team defends Drassen, the enemy attacks"""
    put('gGameOptions.ubDifficultyLevel', difficulty)
    _start_in('D13')
    for name in ('B13', 'C13'):
        clear_sector(name)
    for name in ('B13', 'C13', 'D13'):
        put(info(name, 'ubNumberOfCivsAtLevel[1]'), 10)
    call('WakeUpQueen()')       # happens after the first battle of the game

    healed = [0]

    def heal():
        hour = v('guiGameClock') // 3600
        if hour == healed[0]:
            return False
        healed[0] = hour
        for i in range(6):
            if m(i, 'bActive') and m(i, 'bLife') and not v('gpAR'):
                for field in ('bLifeMax', 'bLife', 'bBreathMax', 'bBreath'):
                    put(merc(i) + '.' + field, 100)
                put(merc(i) + '.bBleeding', 0)
        return not any(m(i, 'bLife') for i in range(6))
    pass_days(days * 24, how, heal)
    say('day', *day_hour(), 'battles', campaign_tools.battles, 'mercs',
        [(i, where(i), m(i, 'bLife')) for i in range(20) if m(i, 'bActive')],
        'militia', [v(info(s, 'ubNumberOfCivsAtLevel[%d]' % k)) for s in ('B13', 'C13', 'D13') for k in range(3)])
    check(campaign_tools.battles, 'the enemy did nothing')
    screenshot('days')


@full_only
def days_easy():
    """Twenty days with the enemy active, easy"""
    _days(20, 1)


@full_only
def days_hard():
    """Twenty days with the enemy active, hard"""
    _days(20, 3)


def _start_in(name):
    """The team on the map screen in a town, everything around it is free"""
    leave_sector()
    clear_sector(name)
    teleport(m_first(), name)
    for i in range(6):
        put(merc(i) + '.iEndofContractTime', 90 * 1440)


@full_only
def days_60():
    """Sixty days with the enemy active, normal, battles in the sector"""
    _days(60, 2, FIGHT)


@full_only
def assignments():
    """Doctor, patient, repair, training, sleep"""
    _start_in('D13')
    give(5, BIG_POCKET, 'MEDICKIT')
    give(2, BIG_POCKET, 'TOOLKIT')
    for i in (0, 1):
        put(merc(i) + '.bLife', 30)
        put(merc(i) + '.bBleeding', 5)
    put(merc(0) + '.inv[5].bGunStatus', 50)
    doctor = max(range(6), key=lambda i: m(i, 'bMedical'))
    mechanic = max((i for i in range(2, 6) if i != doctor), key=lambda i: m(i, 'bMechanical'))
    trainer, pupil = [i for i in range(2, 6) if i not in (doctor, mechanic)]
    give(doctor, BIG_POCKET, 'MEDICKIT')
    give(mechanic, BIG_POCKET, 'TOOLKIT')
    assign(doctor, 'DOCTOR')
    assign(0, 'PATIENT')
    assign(1, 'PATIENT')
    assign(mechanic, 'REPAIR', 1, 0, -1)
    put('gMercProfiles[%d].bMarksmanship' % m(trainer, 'ubProfile'), 90)
    put(merc(trainer) + '.bMarksmanship', 90)
    put('gMercProfiles[%d].bMarksmanship' % m(pupil, 'ubProfile'), 50)
    put(merc(pupil) + '.bMarksmanship', 50)
    assign(trainer, 'TRAIN_TEAMMATE', const('MARKSMANSHIP'))
    assign(pupil, 'TRAIN_BY_OTHER', const('MARKSMANSHIP'))
    before = m(0, 'bLife')
    pass_days(72)
    check(m(0, 'bLife') > before, 'the doctor does not help', before, m(0, 'bLife'))
    for i in range(6):
        say(i, 'life', m(i, 'bLife'), 'assignment', m(i, 'bAssignment'), 'asleep', m(i, 'fMercAsleep'))
    screenshot('assignments')


@full_only
def militia():
    """Training until the town is full, then an attack on the militia"""
    _start_in('D13')
    call('IncrementTownLoyalty(DRASSEN,8000)')
    for name in ('B13', 'C13'):
        clear_sector(name)
    trainers = sorted(range(6), key=lambda i: -m(i, 'bLeadership'))[:2]
    for turn in range(6):
        for i in trainers:
            if m(i, 'bAssignment') != const('TRAIN_TOWN'):
                select(i)
                call('SetSoldierAssignment(&%s,TRAIN_TOWN,0,0,0)' % merc(i))
                frames(5)
                answer()
                seconds(1)
        pass_days(24)
        say('day', day_hour(), 'militia', [v(info(s, 'ubNumberOfCivsAtLevel[%d]' % k)) for s in ('B13', 'C13', 'D13')
                                          for k in range(3)])
    check(v(info('D13', 'ubNumberOfCivsAtLevel[0]')) + v(info('D13', 'ubNumberOfCivsAtLevel[1]')) > 0, 'no militia')
    # An attack from the neighbour sector
    for name, size in (('D13', 6), ('C13', 12)):
        x, y = sector(name)
        group = '((GROUP*)%d)' % v('(unsigned long)CreateNewEnemyGroupDepartingFromSector(%d,0,%d,2)' % (y * 16 + x - 1, size))
        call('AddWaypointToPGroup(%s,%d,%d)' % (group, x, y))
        pass_days(12)
        say('after attack on', name, [v(info(name, 'ubNumberOfCivsAtLevel[%d]' % k)) for k in range(3)])
    pass_days(24)


@full_only
def mines():
    """Income of a mine, exhausted mine, loss of the town"""
    _start_in('D13')
    call('IncrementTownLoyalty(DRASSEN,8000)')
    mine = 'gMineStatus[MINE_DRASSEN].'
    enter_sector('D13')         # the head miners get their places in the first mine that is visited
    check(flag('CheckFact(FACT_MINERS_PLACED,0)'), 'no head miners')
    map_screen()
    put(mine + 'fSpokeToHeadMiner', 1)
    before = v('LaptopSaveInfo.iCurrentBalance')
    pass_days(48)
    check(v('LaptopSaveInfo.iCurrentBalance') > before, 'the mine earns nothing')
    put(mine + 'uiRemainingOreSupply', 2000)
    put(mine + 'uiOreRunningOutPoint', 3000)
    pass_days(72)
    say('empty', v(mine + 'fEmpty'), 'running out', v(mine + 'fRunningOut'), 'left', v(mine + 'uiRemainingOreSupply'))
    x, y = sector('D13')
    call('SetThisSectorAsEnemyControlled(%d,%d,0,1)' % (x, y))
    pass_days(24)


@full_only
def contracts():
    """All contracts run out, two each day"""
    _start_in('B13')
    for i in range(6):
        put(merc(i) + '.iEndofContractTime', 'GetWorldTotalMin()+%d' % (1440 * (1 + i // 2)))
        put(merc(i) + '.iTotalContractLength', 1)
    put('LaptopSaveInfo.iCurrentBalance', 10)
    # Without mercs no time passes, so it ends there
    pass_days(5 * 24, each=lambda: not any(m(i, 'bActive') for i in range(6)))
    say('day', *day_hour(), 'money', v('LaptopSaveInfo.iCurrentBalance'))
    check(not any(m(i, 'bActive') for i in range(6)), 'mercs without a contract stay')


@full_only
def helicopter():
    """Skyrider: flights, hovering, refuelling, no money, shot at by air defence"""
    _start_in('B13')
    call('SetFactTrue(FACT_SKYRIDER_USED_IN_MAPSCREEN)')
    call('SetUpHelicopterForPlayer(13,2)')
    heli = v('iHelicopterVehicleId')
    for i in range(4):
        check(flag('AddSoldierToHelicopter(&%s)' % merc(i)), 'merc', i, 'cannot board')
    put('fShowAircraftFlag', 1)
    for target, hover in (('C12', 0), ('D9', 60), ('B13', 0), ('N14', 0), ('B13', 0)):
        x, y = sector(target)
        call('PlotPathForHelicopter(%d,%d)' % (x, y))
        put('fPlotForHelicopter', 1)
        check(flag('CheckIfClickOnLastSectorInPath(%d,%d)' % (x, y)), 'no start to', target)
        put('fPlotForHelicopter', 0)
        frames(10)
        screenshot('to_' + target)

        def arrived():
            return not v('pVehicleList[%d].fBetweenSectors' % heli) and \
                (v('pVehicleList[%d].sSectorX' % heli), v('pVehicleList[%d].sSectorY' % heli)) == (x, y) \
                or v('fHelicopterDestroyed') or v('pVehicleList[%d].fDestroyed' % heli)
        pass_days(12, each=arrived)
        say(target, 'at', v('pVehicleList[%d].sSectorX' % heli), v('pVehicleList[%d].sSectorY' % heli), 'flying',
            v('fHelicopterIsAirBorne'), 'hits', v('gubHelicopterHitsTaken'), 'destroyed', v('fHelicopterDestroyed'),
            'costs', v('iTotalAccumulatedCostByPlayer'), 'passengers', v('GetNumberOfPassengersInHelicopter()'))
        if v('fHelicopterDestroyed'):
            break
        pass_days(1 + hover // 60)
    pass_days(24)


@full_only
def helicopter_estoni():
    """Captured air defence and the second refuelling site"""
    _start_in('B13')
    for name in ('D2', 'D15', 'I8', 'N4', 'I6'):
        clear_sector(name)
    call('UpdateAirspaceControl()')
    call('SetFactTrue(FACT_SKYRIDER_USED_IN_MAPSCREEN)')
    call('SetFactTrue(FACT_ESTONI_REFUELLING_POSSIBLE)')
    call('UpdateRefuelSiteAvailability()')
    check(v('fRefuelingSiteAvailable[0]') and v('fRefuelingSiteAvailable[1]'), 'refuelling is not possible')
    call('SetUpHelicopterForPlayer(13,2)')
    heli = 'pVehicleList[%d].' % v('iHelicopterVehicleId')
    for i in range(4):
        check(flag('AddSoldierToHelicopter(&%s)' % merc(i)), 'merc', i, 'cannot board')
    put('fShowAircraftFlag', 1)
    for target in ('I6', 'K10', 'I6', 'B13'):
        x, y = sector(target)
        call('PlotPathForHelicopter(%d,%d)' % (x, y))
        put('fPlotForHelicopter', 1)
        check(flag('CheckIfClickOnLastSectorInPath(%d,%d)' % (x, y)), 'no start to', target)
        put('fPlotForHelicopter', 0)
        pass_days(12, each=lambda: not v(heli + 'fBetweenSectors') and
                  (v(heli + 'sSectorX'), v(heli + 'sSectorY')) == (x, y))
        check((v(heli + 'sSectorX'), v(heli + 'sSectorY')) == (x, y), 'does not arrive in', target)
        check(not v('gubHelicopterHitsTaken'), 'shot at above captured air defence')
        pass_days(1)
        say(target, 'flying', v('fHelicopterIsAirBorne'), 'costs', v('iTotalAccumulatedCostByPlayer'))


def _vehicle(name, neighbour, profile, fact):
    leave_sector()
    call('SetFactTrue(%s)' % fact)
    if not visit(name):
        return
    car = [i for i in range(156) if m(i, 'bActive') and m(i, 'ubProfile') == const(profile)]
    if not check(car, 'no vehicle in', name):
        return
    screenshot('vehicle')
    number = m(car[0], 'bVehicleID')
    for i in mercs()[:4]:
        check(flag('PutSoldierInVehicle(&%s,%d)' % (merc(i), number)), 'merc', i, 'cannot get in')
    seconds(2)
    screenshot('inside')
    car = v('GetSoldierStructureForVehicle(%d)->ubID' % number)
    say('vehicle', number, 'soldier', car, 'passengers', v('GetNumberInVehicle(%d)' % number))
    # Drives in the sector
    call('EVENT_InternalGetNewSoldierPath(&%s,%d,WALKING,0,1)' % (merc(car), m(car, 'sGridNo') + 5 * GRID))
    seconds(8)
    call('SetCurrentSquad(0,1)')
    if not map_screen():
        return
    for target in (neighbour, name):
        clear_sector(target)
        if send(car, target):
            pass_days(8, each=lambda: where(car) == target and not m(car, 'fBetweenSectors'))
        say('at', where(car), 'fuel', m(car, 'sBreathRed'))
    # Without fuel
    put(merc(car) + '.sBreathRed', 0)
    put(merc(car) + '.bBreath', 0)
    check(not send(car, neighbour, allowed=False), 'the vehicle drives without fuel')
    pass_days(6)
    say('without fuel at', where(car))
    seconds(1)
    put(merc(car) + '.sBreathRed', 3000)
    enter_sector(where(car))
    inside = [i for i in range(20) if m(i, 'bActive') and m(i, 'bAssignment') == const('VEHICLE')]
    say('inside', inside)
    for i in inside:
        check(flag('ExitVehicle(&%s)' % merc(i)), 'merc', i, 'cannot get out')
        seconds(1)
    screenshot('outside')
    # The vehicle explodes with one merc inside
    call('PutSoldierInVehicle(&%s,%d)' % (merc(inside[0]), number))
    seconds(1)
    call('VehicleTakeDamage(%d,%d,250,%d,%d)' % (number, const('TAKE_DAMAGE_EXPLOSION'),
                                                       m(car, 'sGridNo'), const('NOBODY')))
    seconds(8)
    check(v('pVehicleList[%d].fDestroyed' % number) or not v('pVehicleList[%d].fValid' % number), 'not destroyed')
    check(not m(inside[0], 'bLife'), 'the merc inside survives')
    screenshot('destroyed')
    map_screen()
    pass_days(5)


@full_only
def vehicle_truck():
    """The ice cream truck: driving, no fuel, explosion"""
    _vehicle('F12', 'G12', 'PROF_ICECREAM', 'FACT_OK_USE_ICECREAM')


@full_only
def vehicle_hummer():
    """The same with the Hummer"""
    _vehicle('L10', 'L11', 'PROF_HUMMER', 'FACT_OK_USE_HUMMER')


def _event(name, parameter=0, minutes=1):
    call('AddStrategicEvent(%s,GetWorldTotalMin()+%d,%s)' % (name, minutes, parameter))


# Events without a parameter or with one that is always valid. Others belong to the tests for the laptop, for NPCs and
# for "Meanwhile" scenes, or happen in the tests above
EVENTS = '''CHECKFORQUESTS DAILY_UPDATE_BOBBY_RAY_INVENTORY DAILY_UPDATE_OF_MERC_SITE DAY3_ADD_EMAIL_FROM_SPECK
    HANDLE_INSURED_MERCS MERC_DAILY_UPDATE MERC_ABOUT_TO_LEAVE HOURLY_UPDATE MINUTE_UPDATE QUARTER_HOUR_UPDATE
    HANDLE_MINE_INCOME SETUP_MINE_INCOME SETUP_TOWN_OPINION HANDLE_TOWN_OPINION SECOND_AIRPORT_ATTENDANT_ARRIVED
    BANDAGE_BLEEDING_MERCS DAILY_EARLY_MORNING_EVENTS GROUP_ABOUT_TO_ARRIVE CREATURE_SPREAD DECAY_CREATURES
    CREATURE_NIGHT_PLANNING EVALUATE_QUEEN_SITUATION TURN_ON_NIGHT_LIGHTS TURN_OFF_NIGHT_LIGHTS TURN_ON_PRIME_LIGHTS
    TURN_OFF_PRIME_LIGHTS INTERRUPT_TIME ENRICO_MAIL KEITH_GOING_OUT_OF_BUSINESS MERC_SITE_BACK_ONLINE
    CHECK_IF_MINE_CLEARED BEGIN_CONTRACT_RENEWAL_SEQUENCE HAVENT_MADE_IMP_CHARACTER_EMAIL MERC_SITE_NEW_MERC_AVAILABLE
    '''.split()


def _events(run):
    for name in EVENTS:
        _event('EVENT_' + name)
        run(name)
    for hour in range(0, 16, 3):
        _event('EVENT_CHANGELIGHTVAL', hour)
        _event('EVENT_TEMPERATURE_UPDATE', hour % 3)
    for i in mercs():
        _event('EVENT_MERC_COMPLAIN_EQUIPMENT', m(i, 'ubProfile'))
        _event('EVENT_ADDSOLDIER_TO_UPDATE_BOX', i)
    run('mercs')
    for i in range(0, 20, 4):
        _event('EVENT_MAKE_CIV_GROUP_HOSTILE_ON_NEXT_SECTOR_ENTRANCE', i)
    run('groups')


@full_only
def events_map():
    """Every timed event on the map screen"""
    _start_in('D13')
    _events(lambda name: pass_days(1))
    # All garrisons of the enemy, then the creatures in all mines
    for i in range(v('giGarrisonArraySize')):
        _event('EVENT_CHECK_ENEMY_CONTROLLED_SECTOR', v('gGarrisonGroup[%d].ubSectorID' % i), 1 + i)
        _event('EVENT_INVESTIGATE_SECTOR', v('gGarrisonGroup[%d].ubSectorID' % i), 2 + i)
    pass_days(4)
    call('InitCreatureQuest()')
    # The creatures come into towns without mercs, the last one is defended
    for name in ('H3', 'I14', 'H8', 'D13'):
        x, y = sector(name)
        clear_sector(name)
        _event('EVENT_CREATURE_ATTACK', (y - 1) * 16 + x - 1)
        pass_days(2, FIGHT)


@full_only
def events_sector():
    """Every timed event while a sector is open"""
    seconds(2)
    kill_enemies()

    def run(name):
        before = v('GetWorldTotalMin()')
        call('WarpGameTime(180,1)')
        seconds(1)
        for _ in range(20):
            if on('GAME_SCREEN') and not v('gfDisableRegionActive'):
                break
            if not box_or_update():
                map_screen() if on('LAPTOP_SCREEN') else seconds(1)
            if on('MAP_SCREEN'):
                enter_sector('A9')
        check(v('GetWorldTotalMin()') > before, 'no time passes at', name)
    _events(run)


@full_only
def events_npc():
    """Everything that the quests do with a delay"""
    _start_in('D13')
    for fact in ('PABLOS_BRIBED', 'REALLY_NEW_BOBBYRAY_SHIPMENT_WAITING', 'SHIPMENT_DELAYED_24_HOURS',
                 '24_HOURS_SINCE_DOCTOR_TALKED_TO', '24_HOURS_SINCE_JOEY_RESCUED', 'KINGPIN_KNOWS_MONEY_GONE'):
        _event('EVENT_SET_BY_NPC_SYSTEM', 'FACT_' + fact)
        pass_days(1)
    call('SetFactTrue(FACT_KINGPIN_KNOWS_MONEY_GONE)')
    for _ in range(2):
        _event('EVENT_SET_BY_NPC_SYSTEM', 'FACT_KINGPIN_KNOWS_MONEY_GONE')
        pass_days(1)
    for action in ('RETURN_STOLEN_SHIPMENT_ITEMS', 'SET_RANDOM_PACKAGE_DAMAGE_TIMER', 'ENABLE_CAMBRIA_DOCTOR_BONUS',
                   'TRIGGER_END_OF_FOOD_QUEST', 'DELAYED_MAKE_BRENDA_LEAVE', 'SET_DELAY_TILL_GIRLS_AVAILABLE',
                   'READY_ROBOT', 'ADD_JOEY_TO_WORLD', 'FREE_KIDS', 'KROTT_ALIVE_LOYALTY_BOOST',
                   'SEND_ENRICO_MIGUEL_EMAIL', 'TIMER_FOR_VEHICLE'):
        _event('EVENT_SET_BY_NPC_SYSTEM', '%d+NPC_ACTION_%s' % (const('NPC_SYSTEM_EVENT_ACTION_PARAM_BONUS'), action))
        pass_days(1)
    # The assassins look for the player
    for _ in range(3):
        call('DecideOnAssassin()')
    pass_days(24)


@full_only
def vehicle_after_helicopter():
    """The helicopter is shot down, then a third vehicle joins"""
    _start_in('B13')
    call('SetUpHelicopterForPlayer(13,2)')
    call('SetFactTrue(FACT_OK_USE_ICECREAM)')
    call('SetFactTrue(FACT_OK_USE_HUMMER)')
    visit('F12')
    truck = next(i for i in range(156) if m(i, 'bActive') and m(i, 'ubProfile') == const('PROF_ICECREAM'))
    number = m(truck, 'bVehicleID')
    check(flag('PutSoldierInVehicle(&%s,%d)' % (merc(5), number)), 'cannot get in')
    seconds(2)
    truck = v('GetSoldierStructureForVehicle(%d)->ubID' % number)
    map_screen()
    call('SkyriderDestroyed()')
    say('vehicles', [v('pVehicleList[%d].fValid' % i) for i in range(v('ubNumberOfVehicles'))])
    visit('L10')
    say('vehicles', [v('pVehicleList[%d].fValid' % i) for i in range(v('ubNumberOfVehicles'))])
    check(number < v('ubNumberOfVehicles') and v('pVehicleList[%d].ubProfileID' % number) == const('PROF_ICECREAM'),
          'the truck is lost')
    map_screen()
    send(truck, 'G12')
    pass_days(5)
    say('truck in', where(truck))
