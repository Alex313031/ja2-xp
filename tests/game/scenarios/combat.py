"""Weapons, explosives, items, doors, fences and roofs"""
import gdb

from game import *

GUNS = ('GLOCK_17', 'C7', 'MINIMI', 'M870', 'ROCKET_LAUNCHER', 'GLAUNCHER', 'MORTAR')
GRENADES = ('HAND_GRENADE', 'MINI_GRENADE', 'STUN_GRENADE', 'TEARGAS_GRENADE', 'MUSTARD_GRENADE', 'SMOKE_GRENADE',
            'BREAK_LIGHT', 'MOLOTOV_COCKTAIL', 'CREATURE_COCKTAIL')
EXPLOSIVES = ('MINI_GRENADE', 'STUN_GRENADE', 'TEARGAS_GRENADE', 'MUSTARD_GRENADE', 'SMOKE_GRENADE', 'TNT', 'C4', 'MINE',
              'SHAPED_CHARGE', 'BIG_TEAR_GAS', 'STRUCTURE_IGNITE', 'VEHICLE_EXPLOSION')


def _use(number, grid):
    """Uses the item in the hand on a tile, like a click"""
    call('HandleItem(&%s,%d,0,%s.inv[5].usItem,1)' % (merc(number), grid, merc(number)))


def _peace():
    """Nobody disturbs the test"""
    for i in team(1):
        call('TacticalRemoveSoldier(%d)' % i)


def _explode(owner, grid, item):
    call('IgniteExplosion(%d,%d,%d,0,%d,%d,0)' % (owner, grid % GRID * 10 + 5, grid // GRID * 10 + 5, grid, item))


def _distance(a, b):
    return max(abs(a % GRID - b % GRID), abs(a // GRID - b // GRID))


def guns():
    """Every kind of gun, standing, crouched and lying, single shots and bursts"""
    _peace()
    who = mercs()[0]
    for gun in GUNS:
        for height in (6, 3, 1):
            heal(who)
            stance(who, height)
            if not give(who, HAND, gun):
                continue
            if gun == 'GLAUNCHER':
                put(merc(who) + '.inv[5].usAttachItem[0]', const('GL_HE_GRENADE'))
                put(merc(who) + '.inv[5].bAttachStatus[0]', 100)
            for burst in (0, 1) if gun in ('C7', 'MINIMI') else (0,):
                put(merc(who) + '.bDoBurst', burst)
                _use(who, m(who, 'sGridNo') - 8)
                settle('%s height %d burst %d' % (gun, height, burst), who)


def throwing():
    """All grenades and thrown items"""
    _peace()
    who = mercs()[0]
    stance(who, 6)
    for item in GRENADES:
        heal(who)
        if give(who, HAND, item):
            _use(who, m(who, 'sGridNo') - 10)
            settle(item, who)


def melee():
    """Blades, fists and first aid against a neighbour, in all stances of both"""
    _peace()
    victim, who = mercs()[:2]
    for item in ('CROWBAR', 'BRASS_KNUCKLES', 'COMBAT_KNIFE', 'THROWING_KNIFE', 0, 'MEDICKIT'):
        for height in (6, 3, 1):
            for other in (6, 1):
                put(merc(victim) + '.bLifeMax', 100)
                heal(victim)
                heal(who)
                give(victim, HAND, 0)       # some mercs shoot back when a friend hits them
                stance(who, height)
                stance(victim, other)
                call('TeleportSoldier(&%s,%d,1)' % (merc(victim), m(who, 'sGridNo') + 1))
                frames(20)
                if give(who, HAND, item) is not None:
                    _use(who, m(victim, 'sGridNo'))
                    settle('%s height %d against %d' % (item, height, other), who)


def explosions():
    """All explosives, on open ground and next to walls"""
    _peace()
    who = mercs()[0]
    start = m(who, 'sGridNo')
    for item in EXPLOSIVES:
        if const(item):
            heal(who)
            _explode(who, start - 15, const(item))
            settle('explosion ' + item, who)
    for gas in ('VERY_SMALL_CREATURE_GAS', 'SMALL_CREATURE_GAS', 'LARGE_CREATURE_GAS'):
        if const(gas):
            call('NewSmokeEffect(%d,%s,0,%d)' % (start - 15, gas, const('NOBODY')))
            settle(gas, who)
    walls = [grid for grid, _ in _structures(start, 40, lambda flags, wall: wall)]
    places = [g for n, g in enumerate(walls) if all(abs(g - o) > 4 for o in walls[:n])
              and all(_distance(g, m(i, 'sGridNo')) > 12 for i in mercs())][:8]
    check(places, 'no walls found')
    for grid in places:
        for item in ('SMOKE_GRENADE', 'TNT', 'HAND_GRENADE'):
            for d in (0, 1):
                if const(item):
                    _explode(who, grid + d, const(item))
            frames(12)
        settle('explosions at the wall %d' % grid, who)
        heal(who)


def _structures(center, radius, wanted):
    """(tile, address) of all structures near a tile, the nearest first"""
    first = value('&((MAP_ELEMENT*)0)->pStructureHead')
    size, offset, start = v('sizeof(MAP_ELEMENT)'), int(first), v('(unsigned long)gpWorldLevelData')
    memory = bytes(gdb.selected_inferior().read_memory(start, size * GRID * GRID))
    found = []
    for grid in sorted(range(GRID * GRID), key=lambda g: _distance(g, center)):
        if _distance(grid, center) > radius:
            break
        address = int.from_bytes(memory[grid * size + offset:grid * size + offset + 8], 'little')
        if not 3 < grid % GRID < GRID - 3:
            continue
        while address:
            structure = value('*(STRUCTURE*)%d' % address)
            if wanted(int(structure['fFlags']), int(structure['ubWallOrientation'])):
                found.append((grid, address))
            address = int(structure['pNext'])
    return found


def _doors_and_containers(height):
    """Opens and closes the nearest doors and containers with all entries of the menu"""
    _peace()
    who, n = mercs()[0], 0
    directions = v('(unsigned long)calloc(1,4)')
    openable = _structures(m(who, 'sGridNo'), 45, lambda flags, wall: flags & 1 and flags & 4)
    doors = [s for s in openable if v('((STRUCTURE*)%d)->fFlags' % s[1]) & const('STRUCTURE_ANYDOOR')]
    boxes = [s for s in openable if s not in doors]
    say('doors', len(doors), 'containers', len(boxes))
    check(doors and boxes, 'nothing to open')
    for grid, address in doors[:8] + boxes[:6]:
        heal(who)
        stance(who, height)
        near = call('FindAdjacentGridEx(&%s,%d,(unsigned char*)%d,(short*)0,0,1)' % (merc(who), grid, directions))
        if near <= 0:
            continue
        call('TeleportSoldier(&%s,%d,1)' % (merc(who), near))
        frames(15)
        call('InteractWithInteractiveObject(&%s,(STRUCTURE*)%d,%d)' %
             (merc(who), address, v('*(unsigned char*)%d' % directions)))
        frames(60)
        if v('gfInOpenDoorMenu'):
            n += 1
            call('CancelOpenDoorMenu()')
            call('HandleOpenDoorMenu()')
            put(merc(who) + '.ubDoorHandleCode', 1 + n % 7)
            call('InteractWithClosedDoor(&%s,%d)' % (merc(who), 1 + n % 7))
        seconds(1)
        answer()
        if v('gfInItemPickupMenu'):
            call('RemoveItemPickupMenu()')
        settle('object at %d height %d' % (grid, height), who)


def doors_standing():
    """Doors and containers, standing"""
    _doors_and_containers(6)


def doors_crouched():
    """Doors and containers, crouched"""
    _doors_and_containers(3)


def fences_and_roofs():
    """Jumps over fences in all directions, climbs up and down a roof"""
    _peace()
    who = mercs()[0]
    me, start, seen = merc(who), m(who, 'sGridNo'), set()
    free = lambda grid: flag('NewOKDestination(&%s,%d,1,0)' % (me, grid))
    for grid, _ in _structures(start, 110, lambda flags, wall: flags & 0xC00):
        if len(seen) == 4:
            break
        if not flag('IsJumpableFencePresentAtGridno(%d)' % grid):
            continue
        for direction, step in ((0, -GRID), (2, 1), (4, GRID), (6, -1)):
            if direction in seen or not free(grid - step) or not free(grid + step):
                continue
            seen.add(direction)
            heal(who)
            stance(who, 6)
            call('TeleportSoldier(&%s,%d,1)' % (me, grid - step))
            call('EVENT_SetSoldierDirection(&%s,%d)' % (me, direction))
            call('EVENT_SetSoldierDesiredDirection(&%s,%d)' % (me, direction))
            frames(20)
            call('BeginSoldierClimbFence(&%s)' % me)
            settle('fence at %d direction %d' % (grid, direction), who)
            check(m(who, 'sGridNo') == grid + step, 'did not jump over the fence', grid, direction)
            break
    check(len(seen) >= 2, 'too few fences', seen)
    result = v('(unsigned long)calloc(1,4)')
    for grid in sorted({g + d for g, _ in _structures(start, 45, lambda f, wall: wall) for d in (1, -1, GRID, -GRID)}):
        if free(grid) and flag('FindHeigherLevel(&%s,%d,0,(signed char*)%d)' % (me, grid, result)):
            stance(who, 6)
            call('TeleportSoldier(&%s,%d,1)' % (me, grid))
            frames(20)
            call('BeginSoldierClimbUpRoof(&%s)' % me)
            settle('climbing up at %d' % grid, who)
            check(m(who, 'bLevel') == 1, 'not on the roof')
            call('BeginSoldierClimbDownRoof(&%s)' % me)
            settle('climbing down', who)
            check(m(who, 'bLevel') == 0, 'still on the roof')
            return
    fail('no roof found')


def _panel(who):
    """Shows the inventory of a merc"""
    call('SelectSoldier(%d,0,1)' % who)
    put('gfSwitchPanel', 1)
    put('gbNewPanel', 0)
    put('gubNewPanelParam', who)
    frames(15)


def _all_items(action, part, parts):
    """Calls the action with each item of the game"""
    _peace()
    who = mercs()[0]
    _panel(who)
    items = [i for i in range(1, const('MAXITEMS')) if v('Item[%d].usItemClass' % i) not in (0, 1)]
    for item in items[part::parts]:
        for i in mercs():
            heal(i)
        try:
            action(who, item)
        except Dead:
            # Some bombs may explode while they are armed, the next one goes on
            say('merc', who, 'died from item', item)
            seconds(5)
            who = mercs()[0]
            _panel(who)
        answer(False)
        if not check(on('GAME_SCREEN'), 'item', item, 'ended on', screen_name()):
            return


def _hold(who, item):
    """Both hands, interface functions, description"""
    me, grid = merc(who), m(who, 'sGridNo') + 8
    for slot in (HAND, SECOND_HAND):
        give(who, slot, item)
    call('HandleCompatibleAmmoUI(&%s,5,1)' % me)
    call('HandleCompatibleAmmoUI(&%s,5,0)' % me)
    call('DisplayRangeToTarget(&%s,%d)' % (me, grid))
    call('ChangeWeaponMode(&%s)' % me)
    call('ReloadWeapon(&%s,5)' % me)
    frames(2)
    call('MinAPsToAttack(&%s,%d,1)' % (me, grid))
    call('GetAPsToAutoReload(&%s)' % me)
    call('InternalInitItemDescriptionBox(&%s.inv[5],200,100,0,&%s)' % (me, me))
    frames(3)
    call('DeleteItemDescriptionBox()')
    frames(1)


# These cannot be used through the interface: used up launchers, single launcher grenades, creature gas
# The flamethrower was never finished, the others are only effects
_HIDDEN = ('FLAMETHROWER', 'TANK_SHELL', 'STRUCTURE_IGNITE', 'STRUCTURE_EXPLOSION',
           'GREAT_BIG_EXPLOSION', 'VEHICLE_EXPLOSION', 'BIG_TEAR_GAS')
_LAUNCHERS = {47, 48, 49, 50, 51}
_NOT_USABLE = {40, 41, 47, 50, 147, 148, 149, 150, 158, 159, 160}


def _use_item(who, item):
    """Uses an item on the neighbouring tile and further away"""
    if item in _NOT_USABLE or item in [const(name) for name in _HIDDEN]:
        return
    start = m(who, 'sGridNo')
    for distance in (10, 12) if item in _LAUNCHERS else (1, 6):
        give(who, HAND, item)
        frames(1)
        _use(who, start + distance)
        frames(20)
        answer(False)
        settle('item %d on a tile %d away' % (item, distance), who)
        if v('gfInItemPickupMenu'):
            call('RemoveItemPickupMenu()')
        heal(who)
        if m(who, 'sGridNo') != start:
            call('TeleportSoldier(&%s,%d,1)' % (merc(who), start))
        frames(2)


def hold_items_1():
    """The first half of all items in the hands and in the description window"""
    _all_items(_hold, 0, 2)


def hold_items_2():
    """The second half of all items in the hands and in the description window"""
    _all_items(_hold, 1, 2)


def use_items_1():
    """A sixth of all items used on tiles"""
    _all_items(_use_item, 0, 6)


def use_items_2():
    """A sixth of all items used on tiles"""
    _all_items(_use_item, 1, 6)


def use_items_3():
    """A sixth of all items used on tiles"""
    _all_items(_use_item, 2, 6)


def use_items_4():
    """A sixth of all items used on tiles"""
    _all_items(_use_item, 3, 6)


def use_items_5():
    """A sixth of all items used on tiles"""
    _all_items(_use_item, 4, 6)


def use_items_6():
    """A sixth of all items used on tiles"""
    _all_items(_use_item, 5, 6)


def inventory_clicks():
    """Swaps items between pocket and hand with the mouse, for example TNT for a gun"""
    _peace()
    who = mercs()[0]
    _panel(who)
    slots = (HAND, SECOND_HAND, 12, 13)
    for item in ('TNT', 'HAND_GRENADE', 'COMBAT_KNIFE', 'MEDICKIT', 'KEVLAR_VEST', 'GLOCK_17', 'MORTAR'):
        for gun in ('GLOCK_17', 'C7', 'ROCKET_LAUNCHER'):
            for slot in slots:
                give(who, slot, 0)
            if not give(who, HAND, gun) or not give(who, 12, item):
                continue
            frames(5)
            for slot in (12, HAND, 13):
                region('gSMInvRegion[%d]' % slot)
            frames(5)
            put('gpItemPointer', 0)
            answer(False)


@full_only
def deaths():
    """All mercs of the team die, one after the other"""
    _peace()
    for who in mercs():
        if m(who, 'bLife') <= 0 or not on_map(m(who, 'sGridNo')):
            continue            # the last explosion was too close
        call('SelectSoldier(%d,0,1)' % who)
        put(merc(who) + '.bLife', 16)
        frames(20)
        _explode(who, m(who, 'sGridNo'), const('TNT'))
        for _ in range(12):
            seconds(1)
            answer()
        check(m(who, 'bLife') <= 0 or not m(who, 'bActive') or m(who, 'bLife') < 15, 'merc', who, 'is still well')


def many_corpses():
    """The list of corpses is full, then more people die"""
    enemies = team(const('ENEMY_TEAM')) or mercs()[1:4]     # the demo starts without enemies
    _hit(enemies[0])
    check(v('giNumRottingCorpse') > 0, 'no corpse')
    while v('giNumRottingCorpse') < const('MAX_ROTTING_CORPSES'):
        call('AddRottingCorpse(&gRottingCorpse[0].def)')
    for who in enemies[1:]:
        _hit(who)
        check(not m(who, 'bActive') or not m(who, 'bLife'), 'enemy', who, 'lives')


def _hit(who):
    call('EVENT_SoldierGotHit(&%s,1,200,0,%d,0,0,%d,0,0,0)' % (merc(who), m(who, 'bDirection'), mercs()[0]))
    seconds(6)
