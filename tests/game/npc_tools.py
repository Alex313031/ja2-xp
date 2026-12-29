"""Talking to people: conversations, gifts and the records of the dialogue files"""
from campaign_tools import *

APPROACHES = ('repeat', 'friendly', 'direct', 'threaten', 'give', 'recruit')   # order in the panel
NOBODY_SPECIAL = 200        # ubProfile of soldiers without a profile
ANY_ITEM, ANY_RIFLE = 1000, 1001


def people():
    """{profile: soldier number} of all people with a name in the sector who are not in the team"""
    return {m(i, 'ubProfile'): i for i in range(20, 156)
            if m(i, 'bActive') and m(i, 'bInSector') and m(i, 'bLife') > 0 and m(i, 'ubProfile') != NOBODY_SPECIAL}


def person(profile):
    """Soldier number of a person, None if not here"""
    return next((i for i in range(156) if m(i, 'bActive') and m(i, 'bInSector') and m(i, 'bLife') > 0
                 and m(i, 'ubProfile') == profile), None)


def name_of(profile):
    return '%d %s' % (profile, text('gMercProfiles[%d].zNickname' % profile))


# --- Fast saving and loading inside of the program ---

def remember():
    if not wait(lambda: not v('gfDisableRegionActive') and not v('gfUserTurnRegionActive'), 60):
        fail('the interface stays locked')
    put('guiPreviousOptionScreen', screen())
    check(flag('DoQuickSave()'), 'saving')


def go_back():
    """Loads the game of remember()"""
    answer(False)
    for _ in range(8):
        if not on('SHOPKEEPER_SCREEN'):
            break
        call('ExitSKIRequested()')
        frames(30)
        call('ShutUpShopKeeper()')
        frames(30)
    wait(lambda: not v('gfFadeIn') and not v('gfFadeOut'), 20)
    # A player cannot load in the middle of a scene, so the game does not clear these
    put('giNPCReferenceCount', 0)
    put('giNPCSpecialReferenceCount', 0)
    put('gubSaveGameLoc', 200)
    if on('GAME_SCREEN'):
        call('LeaveTacticalScreen(GAME_SCREEN)')
    call('DoQuickLoad()')
    if not wait(lambda: v('gubSaveGameLoc') != 200 and (on('GAME_SCREEN') or on('MAP_SCREEN')), 60):
        raise Stop('not loaded, screen ' + screen_name())
    seconds(1)


# --- People who come later ---

def move_scientist():
    """The scientist and the robot appear in one of four places, like after the "Meanwhile" scene about them"""
    for x, y in ((7, 8), (16, 8), (11, 9), (4, 5)):
        if v('SectorInfo[%d].uiFlags' % ((y - 1) * 16 + x - 1)) & const('SF_USE_ALTERNATE_MAP'):
            call('StartQuest(%d,-1,-1)' % const('QUEST_FIND_SCIENTIST'))
            for profile in (146, 62):
                for field, value_ in (('sSectorX', x), ('sSectorY', y), ('bSectorZ', 0)):
                    put('gMercProfiles[%d].%s' % (profile, field), value_)
            return chr(64 + y) + str(x)
    fail('there is no place for the scientist')
    raise Stop


# --- Conversations ---

def beside(who, other):
    """Puts a merc next to somebody, close enough to talk"""
    grid, level = m(other, 'sGridNo'), m(other, 'bLevel')
    places = sorted((max(abs(dx), abs(dy)), abs(dx) + abs(dy), grid + dy * GRID + dx)
                    for dx in range(-4, 5) for dy in range(-4, 5) if dx or dy)
    for distance, _, place in places:
        if on_map(place) and v('gubWorldRoomInfo[%d]' % place) != const('BOXING_RING') and \
                flag('NewOKDestination(&%s,%d,1,%d)' % (merc(who), place, level)):
            call('TeleportSoldier(&%s,%d,1)' % (merc(who), place))
            call('EVENT_StopMerc(&%s,%d,%d)' % (merc(who), place, m(who, 'bDirection')))
            if flag('SoldierTo3DLocationLineOfSightTest(&%s,%d,%d,3,12,1)' % (merc(who), grid, level)):
                frames(5)
                return True
    return False


def walk_near(who, other, distance=3):
    """Walks to somebody. Some quests end while a person walks"""
    grid = m(other, 'sGridNo') if other < 156 else other
    for step in range(distance, 12):
        for place in (grid + step, grid - step, grid + step * GRID, grid - step * GRID):
            if on_map(place) and place != m(who, 'sGridNo') and \
                    flag('NewOKDestination(&%s,%d,1,%d)' % (merc(who), place, m(who, 'bLevel'))) and \
                    flag('EVENT_InternalGetNewSoldierPath(&%s,%d,%d,1,1)' % (merc(who), place, const('WALKING'))):
                wait(lambda: m(who, 'sGridNo') == place or not on('GAME_SCREEN') or v('gfInTalkPanel'), 20)
                return True
    return False


def silence(limit=90, yes=True):
    """Until everybody has finished speaking. Speech is skipped like with the space bar, questions are answered.

    Returns the number of questions."""
    asked = 0
    for _ in range(int(limit * 5)):
        if on('MSG_BOX_SCREEN'):
            asked += v('gMsgBox.usFlags') & (const('MSG_BOX_FLAG_YESNO') | const('MSG_BOX_FLAG_YESNOLIE')) != 0
            answer(yes)
        elif not on('GAME_SCREEN'):
            return asked
        elif flag('DialogueQueueIsEmpty()') and not v('gfConversationPending') and not v('gfWaitingForTriggerTimer') \
                and not v('gFacesData[gTalkPanel.iFaceIndex].fTalking'):
            return asked
        elif v('gfInTalkPanel'):
            call('ShutupaYoFace(gTalkPanel.iFaceIndex)')
        else:
            call('StopAnyCurrentlyTalkingSpeech()')
        frames(10)
    fail('somebody does not stop talking, panel', v('gfInTalkPanel'))
    raise Stop


def start_talking(who, other):
    """Returns True if the panel opens"""
    beside(who, other)
    call('PlayerSoldierStartTalking(&%s,%d,0)' % (merc(who), other))
    frames(20)
    silence()
    return v('gfInTalkPanel') != 0


def choose(approach):
    """Clicks on one of the choices in the panel"""
    region('gTalkPanel.Regions[%d]' % APPROACHES.index(approach))
    frames(10)
    silence()


def stop_talking():
    """With the button of the panel"""
    for _ in range(6):
        if not v('gfInTalkPanel') or not on('GAME_SCREEN'):
            return
        press(v('gTalkPanel.uiCancelButton'))
        frames(10)
        silence()
    fail('the panel does not close')


def hand_over(who, other, item, money=0):
    """Gives an item to somebody, like dropping it on them. Ends when the answer is over"""
    give(who, HAND, item)
    if money:
        put(merc(who) + '.inv[5].uiMoneyAmount', money)
    beside(who, other)
    call('SelectSoldier(%d,0,1)' % who)
    call('SoldierGiveItem(&%s,&%s,&%s.inv[5],5)' % (merc(who), merc(other), merc(who)))
    wait(lambda: m(who, 'ubPendingAction') == const('NO_PENDING_ACTION') or not on('GAME_SCREEN'), 15)
    seconds(1)
    silence()


# --- Records of the dialogue files ---

def records(profile):
    """{number: address} of all records that do something"""
    if not flag('EnsureQuoteFileLoaded(%d)' % profile):
        return {}
    result = {}
    for i in range(const('NUM_NPC_QUOTE_RECORDS')):
        r = 'gpNPCQuoteInfoArray[%d][%d].' % (profile, i)
        if v(r + 'ubQuoteNum') != 255 and v(r + 'ubNumQuotes') or v(r + 'sActionData') or v(r + 'usGiftItem') \
                or v(r + 'usGoToGridno') not in (0, 65535) or v(r + 'usSetFactTrue') not in (0, 65535) \
                or v(r + 'ubStartQuest') not in (0, 255):
            result[i] = r
    return result


def free(name):
    """After a conversation the player has to get the control back"""
    if not on('GAME_SCREEN'):
        return True
    return check(wait(lambda: not v('gTacticalStatus.uiFlags') & const('ENGAGED_IN_CONV') and
                      not v('gfDisableRegionActive') and not v('gfUserTurnRegionActive') or not on('GAME_SCREEN'), 30),
                 'the interface stays locked after', name, 'references', v('giNPCReferenceCount'),
                 'regions', v('gfDisableRegionActive'), v('gfUserTurnRegionActive'), 'event', v('guiCurrentEvent'),
                 'team', v('gTacticalStatus.ubCurrentTeam'), 'flags', hex(v('gTacticalStatus.uiFlags')))


def force(who, profile, number, yes=True):
    """Lets a person use a record, even if the conditions for it are not met. Returns the number of questions"""
    r = records(profile)[number]
    other = person(profile)
    for field, x in (('fFlags', 0), ('sRequiredItem', 0), ('usFactMustBeTrue', 65535), ('usFactMustBeFalse', 65535),
                     ('ubQuest', 255), ('ubFirstDay', 0), ('ubLastDay', 255), ('ubApproachRequired', 0)):
        put(r + field, x)
    if v(r + 'sActionData') == const('NPC_ACTION_INITIATE_SHOPKEEPER_INTERFACE'):
        beside(who, other)
    gift = v(r + 'usGiftItem')
    if 0 < gift < const('TURN_UI_OFF') and v('FindObj(&%s,%d)' % (merc(other), gift)) == -1:
        say('   item', gift, 'of record', number, 'is missing')
        call('PlaceObjectInSoldierProfile(%d,%s)' % (profile, new_object(gift)))
        call('AutoPlaceObject(&%s,%s,0)' % (merc(other), new_object(gift)))
        if v('FindObj(&%s,%d)' % (merc(other), gift)) == -1:
            give(other, SMALL_POCKET + 7, gift)
    call('InitiateConversation(&%s,&%s,TRIGGER_NPC,%d)' % (merc(other), merc(who), number))
    frames(10)
    return silence(yes=yes)
