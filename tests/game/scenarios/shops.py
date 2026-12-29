"""All traders and repairmen: buying, selling, repairs, leaving in the middle of a trade"""
from npc_tools import *

SLOTS, DEALER_SLOTS = 12, 15        # SKI_NUM_TRADING_INV_SLOTS, SKI_NUM_ARMS_DEALERS_INV_SLOTS
GOODS = 'GLOCK_17', 'C7', 'FLAK_JACKET', 'STEEL_HELMET', 'FIRSTAIDKIT', 'TOOLKIT', 'HAND_GRENADE', 'WINE', 'CANTEEN', \
    'SILENCER', 'NIGHTGOGGLES', 'JAR_CREATURE_BLOOD', 'COMBAT_KNIFE', 'CLIP9_15', 'MORTAR_SHELL', 'VIDEO_CAMERA'


def _dealer(profile):
    return call('GetArmsDealerIDFromMercID(%d)' % profile)


def _open(who, profile, item=None):
    """Enters the shop, optionally by handing over an item"""
    call('SelectSoldier(%d,0,1)' % who)
    beside(who, person(profile))
    if item:
        # The same as a conversation that ends with giving an item to a trader
        call('EnterShopKeeperInterfaceScreen(%d)' % profile)
        call('AddItemToPlayersOfferAreaAfterShopKeeperOpen(&%s.inv[%d],-1)' % (merc(who), item))
        call('DeleteObj(&%s.inv[%d])' % (merc(who), item))
    else:
        call('EnterShopKeeperInterfaceScreen(%d)' % profile)
    if not check(wait(lambda: on('SHOPKEEPER_SCREEN') and v('gpTempDealersInventory') + 1, 20),
                 'the shop does not open, screen', screen_name()):
        raise Stop
    seconds(1)
    _quiet()


def _quiet(yes=True):
    for _ in range(60):
        if on('MSG_BOX_SCREEN'):
            answer(yes)
        elif v('gfIsTheShopKeeperTalking'):
            call('ShutUpShopKeeper()')
        elif flag('DialogueQueueIsEmpty()'):
            return
        frames(10)
    fail('the trader does not stop talking')


def _close(name):
    """With the button, items on the table are returned at the second click"""
    for _ in range(5):
        if on('SHOPKEEPER_SCREEN'):
            press(v('guiSKI_DoneButton'))
            _quiet()
            seconds(1)
    if not check(wait(lambda: on('GAME_SCREEN'), 15), 'the shop of', name, 'does not close, screen', screen_name()):
        raise Stop
    seconds(1)
    check(v('gpItemPointer') == 0, 'an item is left at the cursor')
    free(name)


def _offered(area='PlayersOfferArea'):
    return [i for i in range(SLOTS) if v('%s[%d].fActive' % (area, i))]


def _trade(yes=True):
    if v('ButtonList[guiSKI_TransactionButton]->uiFlags') & const('BUTTON_ENABLED'):
        press(v('guiSKI_TransactionButton'))
        frames(20)
        _quiet(yes)
        seconds(1)
        _quiet(yes)


def _take_all(who):
    """Moves everything on the table of the player into the pockets, then back to the owner with right clicks"""
    for i in _offered():
        if not v('PlayersOfferArea[%d].fActive' % i):
            continue
        region('gPlayersOfferSlotsMouseRegions[%d]' % i)
        for pocket in range(BIG_POCKET, 19):
            if v('gpItemPointer') and not m(who, 'inv[%d].usItem' % pocket):
                region('gSMInvRegion[%d]' % pocket)
                break
        if v('gpItemPointer'):
            region('gPlayersOfferSlotsMouseRegions[%d]' % i)
    for i in _offered():
        region('gPlayersOfferSlotsMouseRegions[%d]' % i, 3)


def _fill(who, goods, condition=100):
    """Fills all pockets"""
    for pocket, item in zip(list(range(BIG_POCKET, 19)) + [HAND, SECOND_HAND], goods):
        if give(who, pocket, item):
            put('%s.inv[%d].bStatus[0]' % (merc(who), pocket), condition)


def _money():
    return v('LaptopSaveInfo.iCurrentBalance')


def _buy(who, name):
    """Every page and slot: look, take one, take all, put back, buy with and without enough money"""
    _fill(who, [0] * 14)
    pages = max(1, v('gSelectArmsDealerInfo.ubNumberOfPages'))
    for page in range(pages):
        for slot in range(DEALER_SLOTS):
            area = 'gDealersInventoryMouseRegions[%d]' % slot
            region(area)
            if slot % 4 == 0:
                region(area, 3)             # description
                frames(10)
                if v('InItemDescriptionBox()'):
                    rclick(320, 240)
                    if v('InItemDescriptionBox()'):
                        call('DeleteItemDescriptionBox()')
                frames(5)
            if slot % 5 == 1:
                call('DriverKey("Left Shift",1)')
                frames(3)
                region(area)
                call('DriverKey("Left Shift",0)')
                frames(3)
        if page == 0:
            screenshot('table_' + name.split()[0])
            for i in _offered('ArmsDealerOfferArea')[:3]:
                region('gDealersOfferSlotsMouseRegions[%d]' % i)
        for i in _offered('ArmsDealerOfferArea')[10 - len(_offered()):]:     # places for the goods and the change
            region('gDealersOfferSlotsMouseRegions[%d]' % i)
        before, money, left = len(_offered('ArmsDealerOfferArea')), _money(), len(_offered())
        put('LaptopSaveInfo.iCurrentBalance', 0)
        _trade()
        check(len(_offered()) == left, 'things without money from', name)
        put('LaptopSaveInfo.iCurrentBalance', money)
        seconds(1)                          # the button follows the money
        _trade(False)
        check(len(_offered()) == left, 'things without an agreement from', name)
        seconds(1)
        _trade(True)
        say('     page', page + 1, 'of', pages, 'offered', before, 'paid', money - _money(), 'bought', len(_offered()) - left)
        check(not before or len(_offered()) - left == before and _money() < money, 'nothing is bought from', name)
        _take_all(who)
        for i in _offered('ArmsDealerOfferArea'):
            region('gDealersOfferSlotsMouseRegions[%d]' % i)
        if v('ButtonList[guiSKI_InvPageDownButton]->uiFlags') & const('BUTTON_ENABLED'):
            press(v('guiSKI_InvPageDownButton'))


def _sell(who, name, condition):
    """Offers everything in the pockets"""
    _fill(who, GOODS, condition)
    frames(10)
    for pocket in list(range(BIG_POCKET, 19)) + [HAND]:
        region('gSMInvRegion[%d]' % pocket)
        _quiet()
        if v('gpItemPointer'):              # no room on the table
            region('gSMInvRegion[%d]' % pocket)
    before = len(_offered()) + len(_offered('ArmsDealerOfferArea'))
    if condition == 100:
        screenshot('sell_' + name.split()[0])
    _trade()
    _trade()
    say('     offered', before, 'left', len(_offered()))
    for i in _offered():
        region('gPlayersOfferSlotsMouseRegions[%d]' % i, 3)


def _repair(who, profile, name):
    """Leaves broken things there and collects them some days later"""
    dealer = _dealer(profile)
    _open(who, profile)
    _sell(who, name, 40)
    _close(name)
    waiting = call('CountTotalItemsRepairDealerHasInForRepairs(%d)' % dealer)
    say('     in repair', waiting)
    for hours in (1, 72):
        call('WarpGameTime(%d,%d)' % (hours * 3600, const('WARPTIME_PROCESS_EVENTS_NORMALLY')))
        seconds(2)
        silence()
        if person(profile) is None:
            return say('     the repairman is not here any more')
        # with another full stack, which needs many places on the table
        stack = give(who, BIG_POCKET, 'HAND_GRENADE', 4)
        _open(who, profile, BIG_POCKET if stack else None)
        say('     after', hours, 'hours on the table', len(_offered()))
        _close(name)


def _traders(profiles):
    """Everything with these traders"""
    who = mercs()[0]
    for profile in profiles:
        other = person(profile)
        name = name_of(profile)
        if other is None:
            fail(name, 'is not here')
            continue
        remember()
        say('  ', name, 'dealer', _dealer(profile))
        kind = v('ArmsDealerInfo[%d].ubTypeOfArmsDealer' % _dealer(profile))
        if kind != const('ARMS_DEALER_REPAIRS'):
            _open(who, profile)
            _buy(who, name)
            _close(name)
            for condition in (100, 30):
                _open(who, profile)
                _sell(who, name, condition)
                _close(name)
            # Only money is a present
            give(who, BIG_POCKET, 'MONEY')
            put(merc(who) + '.inv[7].uiMoneyAmount', 500)
            _open(who, profile, BIG_POCKET)
            _trade()
            _close(name)
        else:
            _repair(who, profile, name)
        go_back()


def _shop(*places):
    leave_sector()
    until(15)
    for place, profiles in places:
        visit(place)
        _traders(profiles)
        map_screen()


@demo_only
def demo_village():
    """Jake. Gabby does not trade in the demo"""
    _traders([113])


@full_only
def weapons():
    """Tony, Devin"""
    _shop(('C5', [91]), ('H2', [61]))


@full_only
def balime():
    """Franz, Howard, Sam"""
    _shop(('L12', [124, 125, 126]))


@full_only
def second_hand():
    """Keith, Jake, Gabby"""
    _shop(('G9', [147]), ('I6', [113]), ('H11', [104]))


@full_only
def bars_north():
    """Herve, Peter and Micky in Drassen"""
    _shop(('C13', [151]), ('D13', [152, 96]))


@full_only
def bars_west():
    """Frank, Alberto, Carlo, Manny, Elgin"""
    _shop(('C5', [92]), ('C6', [153]), ('D5', [154]), ('H2', [155, 112]))


@full_only
def repairs():
    """Arnie, Fredo, Perko"""
    _shop(('H1', [128, 130]), ('G9', [74]))


def _owned():
    """{item: number} of everything the mercs carry and what lies on the ground"""
    found = {}
    for i in mercs():
        for slot in range(19):
            item, count = m(i, 'inv[%d].usItem' % slot), m(i, 'inv[%d].ubNumberOfObjects' % slot)
            if item:
                found[item] = found.get(item, 0) + count
    for i in range(v('guiNumWorldItems')):
        if v('gWorldItems[%d].fExists' % i):
            item = v('gWorldItems[%d].o.usItem' % i)
            found[item] = found.get(item, 0) + v('gWorldItems[%d].o.ubNumberOfObjects' % i)
    return found


def _stacks(who, profile, whole):
    """Broken things in full stacks: single pieces of them with clicks, or whole stacks that are handed over"""
    dealer = _dealer(profile)
    items = sorted((-v('Item[%d].ubPerPocket' % i), i) for i in range(1, const('MAXITEMS'))
                   if v('Item[%d].ubPerPocket' % i) > 1 and v('Item[%d].usItemClass' % i) != const('IC_AMMO')
                   and flag('CanDealerRepairItem(%d,%d)' % (dealer, i)))
    say('  ', name_of(profile), 'whole stacks' if whole else 'single pieces', [(i, -count) for count, i in items[:4]])
    _fill(who, [0] * 14)
    sent = 0
    for slot, (count, item) in zip(range(BIG_POCKET, 19), (items * 12)[:12]):
        give(who, slot, item, -count)
        for i in range(-count):
            put('%s.inv[%d].bStatus[%d]' % (merc(who), slot, i), 20 + 9 * i)
        sent -= count
    before = _owned()
    # When whole stacks are handed over the second one finds a repairman who has enough to do
    for number in range(2 if whole else 1):
        _open(who, profile, BIG_POCKET + number if whole else None)
        if not whole:
            for slot in range(BIG_POCKET, 19):
                region('gSMInvRegion[%d]' % slot)
                _quiet()
                if v('gpItemPointer'):              # no room on the table
                    region('gSMInvRegion[%d]' % slot)
        screenshot('stacks_%d_%d' % (profile, number + whole))
        offered = len(_offered('ArmsDealerOfferArea'))
        say('     offered', offered, 'refused', len(_offered()))
        check(offered == (0 if number else 4), 'offered', offered)
        _trade()
        _trade()
        _close(name_of(profile))
    waiting = call('CountTotalItemsRepairDealerHasInForRepairs(%d)' % dealer)
    after = _owned()
    missing = {i: before[i] - after.get(i, 0) for i in before if before[i] != after.get(i, 0)}
    say('     in repair', waiting, 'of', sent, 'missing', missing)
    check(waiting == 4 and sum(missing.values()) == waiting, 'things are lost or double')
    save(4, 'stacks')
    call('WarpGameTime(%d,%d)' % (200 * 3600, const('WARPTIME_PROCESS_EVENTS_NORMALLY')))
    seconds(2)
    silence()
    if not check(person(profile) is not None, 'the repairman is not here any more'):
        return
    after = _owned()
    _open(who, profile)                             # the pockets are still full
    back = [v('PlayersOfferArea[%d].ItemObject.bStatus[0]' % i) for i in _offered()]
    say('     repaired', back, 'still there', call('CountTotalItemsRepairDealerHasInForRepairs(%d)' % dealer))
    check(len(back) == waiting and all(x >= 90 for x in back), 'not everything is repaired')
    _close(name_of(profile))
    end = _owned()
    check(all(end.get(i, 0) == after.get(i, 0) + count for i, count in missing.items()), 'things do not come back')


@full_only
def repair_stacks():
    """Full stacks of broken things for Arnie, Fredo and Perko"""
    leave_sector()
    until(15)
    for place, profiles in (('H1', [128, 130]), ('G9', [74])):
        visit(place)
        for profile in profiles:
            for whole in (False, True):
                remember()
                _stacks(mercs()[0], profile, whole)
                go_back()
        map_screen()
