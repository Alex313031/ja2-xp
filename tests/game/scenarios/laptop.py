"""The pages of the laptop, with real clicks"""
import random
import game
from campaign_tools import *


def _laptop():
    """From anywhere into the laptop"""
    if on('LAPTOP_SCREEN'):
        return True
    leave_sector()
    call('RequestTriggerExitFromMapscreen(MAP_EXIT_TO_LAPTOP)')
    if not wait(lambda: on('LAPTOP_SCREEN'), 20):
        return check(False, 'no laptop but', screen_name())
    seconds(2)
    return True


def _page(mode):
    """Opens a page like a link would"""
    _laptop()
    # Nobody can go to another page while one is loading
    wait(lambda: not v('fLoadPendingFlag') and v('guiPreviousLaptopMode') == v('guiCurrentLaptopMode'), 40)
    number = const('LAPTOP_MODE_' + mode)
    if number > const('LAPTOP_MODE_WWW'):
        put('guiCurrentWWWMode', number)
    put('guiCurrentLaptopMode', number)
    for _ in range(40):
        frames(10)
        if on('MSG_BOX_SCREEN'):
            answer()
        elif not v('fLoadPendingFlag') and v('guiPreviousLaptopMode') == number:
            break
    seconds(1)
    # The box "You have new mail" lies above the page
    if v('fNewMailFlag'):
        press(v('giNewMailButton[0]'))
        seconds(1)
    return v('guiCurrentLaptopMode') == number


def _regions():
    """Everything on the page that can be clicked now, without the frame of the laptop"""
    found, node = [], gdb.parse_and_eval('MSYS_RegList')
    wanted = const('MSYS_REGION_ENABLED') | const('MSYS_REGION_EXISTS')
    while int(node):
        if int(node['uiFlags']) & wanted == wanted and int(node['ButtonCallback']):
            left, top, right, bottom = (int(node['Region' + side]) for side in
                                        ('TopLeftX', 'TopLeftY', 'BottomRightX', 'BottomRightY'))
            if right - left < 600 and left >= 100 and bottom <= 420:
                found.append((left, top, right, bottom))
        node = node['next']
    return found


def _click_everything(mode, count, seed=1):
    chance = random.Random(mode + str(seed))
    if not _page(mode):
        say(mode, 'leads to', v('guiCurrentLaptopMode'))
    screenshot(mode)
    for _ in range(count):
        if on('MSG_BOX_SCREEN'):
            answer(chance.random() < 0.7)
            seconds(0.5)
        if not on('LAPTOP_SCREEN'):
            _laptop()
        if v('guiCurrentLaptopMode') != const('LAPTOP_MODE_' + mode) and chance.random() < 0.3:
            _page(mode)
        places = _regions()
        if not places:
            _page(mode)
            continue
        left, top, right, bottom = chance.choice(places)
        click(chance.randint(left + 1, max(left + 1, right - 2)), chance.randint(top + 1, max(top + 1, bottom - 2)),
              1 if chance.random() < 0.85 else 3)
        if chance.random() < 0.2:
            type_text(chance.choice(('Alma', '12', 'x')))
        frames(chance.choice((5, 10, 40)))
    for _ in range(5):
        answer()
        seconds(1)
    check(on('LAPTOP_SCREEN'), 'at the end of', mode, 'on', screen_name())


def _pages(modes, count=60):
    put('LaptopSaveInfo.fBobbyRSiteCanBeAccessed', 1)
    for mode in modes.split():
        _click_everything(mode, count)
    map_screen()
    pass_days(24)
    check(save(4, 'laptop'), 'saving')


@full_only
def pages_own():
    """Accounts, personnel, history, files and e-mail"""
    _pages('FINANCES PERSONNEL HISTORY FILES EMAIL')


@full_only
def pages_aim():
    """The pages of A.I.M."""
    _pages('''AIM AIM_MEMBERS AIM_MEMBERS_FACIAL_INDEX AIM_MEMBERS_SORTED_FILES AIM_MEMBERS_ARCHIVES AIM_POLICIES
              AIM_HISTORY AIM_LINKS''')


@full_only
def pages_bobby_ray():
    """The pages of Bobby Ray"""
    _pages('''BOBBY_R BOBBY_R_GUNS BOBBY_R_AMMO BOBBY_R_ARMOR BOBBY_R_MISC BOBBY_R_USED BOBBY_R_MAILORDER
              BOBBYR_SHIPMENTS''')


@full_only
def pages_merc():
    """The pages of M.E.R.C. and of the own character"""
    _pages('MERC MERC_ACCOUNT MERC_NO_ACCOUNT MERC_FILES CHAR_PROFILE', 80)


@full_only
def pages_others():
    """Flowers, funerals, insurance and the rest"""
    _pages('''FLORIST FLORIST_FLOWER_GALLERY FLORIST_ORDERFORM FLORIST_CARD_GALLERY INSURANCE INSURANCE_INFO
              INSURANCE_CONTRACT INSURANCE_COMMENTS FUNERAL SIRTECH BROKEN_LINK''', 40)


@full_only
def link_while_minimizing():
    """A click on a link while the browser is being minimized, then the browser is opened again"""
    # A link to a page of the same site, and one to another site
    for mode, x, y in (('FLORIST_FLOWER_GALLERY', 135, 80), ('AIM_LINKS', 200, 170)):
        check(_page(mode), 'page', mode)
        number = v('guiCurrentLaptopMode')
        click(599, 40)
        frames(2)
        check(v('fMinizingProgram') == 1, 'the browser is being minimized')
        # A quick click, the title bar only moves for 18 frames
        move(x, y)
        for down in (1, 0):
            call('DriverButton(1,%d)' % down)
            frames(2)
        check(v('fMinizingProgram') == 1, 'the link was clicked in time')
        seconds(3)
        check(v('guiCurrentLaptopMode') == 0, 'the desktop is there:', v('guiCurrentLaptopMode'))
        check(not v('fLoadPendingFlag'), 'nothing is loading')
        screenshot(mode + '_minimized')
        # The button of the browser on the left
        click(60, 110)
        wait(lambda: not v('fLoadPendingFlag') and v('guiPreviousLaptopMode') == v('guiCurrentLaptopMode'), 20)
        seconds(1)
        screenshot(mode + '_again')
        check(v('guiCurrentLaptopMode') >= const('LAPTOP_MODE_WWW'), 'the browser is open again:',
              v('guiCurrentLaptopMode'), 'was', number)


@full_only
def last_pages():
    """The last page of the history of A.I.M. and of the information about insurance"""
    for mode, button, count in (('AIM_HISTORY', 'guiHistoryMenuButton[3]', 5), ('INSURANCE_INFO', 'guiInsNextBackButton', 4)):
        check(_page(mode), 'page', mode)
        for _ in range(count):
            press(v(button))
            wait(lambda: not v('fLoadPendingFlag'), 20)
            seconds(1)
        screenshot(mode)
    check(v('gubCurrentInsInfoSubPage') == 4, 'page of the insurance', v('gubCurrentInsInfoSubPage'))


def _mails():
    """First lines of all e-mails"""
    found, mail = [], v('(long)pEmailList')
    while mail:
        found.append(v('((struct email*)%d)->usOffset' % mail))
        mail = v('(long)((struct email*)%d)->Next' % mail)
    return found


def _read_mails(shots=()):
    """Opens all e-mails on the first page"""
    check(_page('EMAIL'), 'e-mail')
    screenshot('mails')
    for line in range(min(len(_mails()), 18)):
        click(300, 101 + 19 * line)
        seconds(1)
        check(v('fDisplayMessageFlag') == 1, 'e-mail', line, 'does not open')
        if line in shots:
            screenshot('mail%d' % line)
            # Only long e-mails have the buttons
            pages = v('giNumberOfPagesToCurrentEmail')
            for _ in range(pages - 1 if pages > 2 else 0):
                press(v('giMailMessageButtons[1]'))
                frames(5)
            screenshot('mail%d_end' % line)
        press(v('giMessageButton[0]'))
        seconds(0.5)
        check(v('fDisplayMessageFlag') == 0, 'e-mail', line, 'does not close')


def _order(speed, city):
    """Puts something from several pages into the order form and sends it with real clicks"""
    for mode in 'BOBBY_R_GUNS BOBBY_R_AMMO BOBBY_R_MISC BOBBY_R_USED'.split():
        check(_page(mode), 'page', mode)
        region('gSelectedBigImageRegion[0]')
        region('gSelectedBigImageRegion[0]')
        region('gSelectedBigImageRegion[1]')
        answer()
        screenshot(mode)
    ordered = [v('BobbyRayPurchases[%d].ubNumberPurchased' % i) for i in range(10)]
    say('ordered', ordered, 'used', [v('BobbyRayPurchases[%d].fUsed' % i) for i in range(10)])
    check(any(v('BobbyRayPurchases[%d].fUsed' % i) for i in range(10)), 'nothing used was ordered')
    check(_page('BOBBY_R_MAILORDER'), 'order form')
    region('gSelectedActivateCityDroDownRegion')
    frames(5)
    screenshot('cities')
    number = const(city)
    for _ in range(20):
        if number < v('gubCityAtTopOfList') + 10:
            break
        region('gSelectedUpDownArrowOnScrollAreaRegion[1]')
    region('gSelectedDropDownRegion[%d]' % (number - v('gubCityAtTopOfList')))
    frames(5)
    check(v('gbSelectedCity') == number, 'city', v('gbSelectedCity'))
    region('gSelectedShippingSpeedRegion[%d]' % speed)
    frames(5)
    screenshot('order_' + city)
    before, total = v('LaptopSaveInfo.iCurrentBalance'), v('giGrandTotal')
    press(v('guiBobbyRAcceptOrder'))
    for _ in range(5):
        frames(5)
        answer()
    screenshot('confirmed_' + city)
    check(total > 0 and v('LaptopSaveInfo.iCurrentBalance') == before - total, 'paid',
          before - v('LaptopSaveInfo.iCurrentBalance'), 'of', total)
    region('gSelectedConfirmOrderRegion')
    seconds(3)
    return sum(ordered)


def _in_crate():
    """Number of items in the crate of the airport, the sector is loaded"""
    return sum(v('gWorldItems[%d].o.ubNumberOfObjects' % i) for i in range(v('guiNumWorldItems'))
               if v('gWorldItems[%d].fExists' % i) and v('gWorldItems[%d].sGridNo' % i) == const('BOBBYR_SHIPPING_DEST_GRIDNO'))


@full_only
def bobby_ray_order():
    """Orders for Drassen while nobody is there and while the team waits there, one for Meduna"""
    put('LaptopSaveInfo.fBobbyRSiteCanBeAccessed', 1)
    leave_sector()
    clear_sector('B13')
    put('gTownLoyalty[%d].ubRating' % const('DRASSEN'), 60)
    count = _order(0, 'BR_DRASSEN')
    check(_page('BOBBYR_SHIPMENTS'), 'page of the shipments')
    screenshot('shipments')
    map_screen()
    check(save(4, 'order'), 'saving')
    restart()
    load(4)
    check(v('gpNewBobbyrShipments[0].fActive') == 1, 'the shipment is on the way after loading')
    pass_days(36)
    check(v('gpNewBobbyrShipments[0].fActive') == 0, 'the shipment arrived')
    check(const('BOBBYR_SHIPMENT_ARRIVED') in _mails(), 'e-mail about the shipment')
    visit('B13')
    delivered = _in_crate()
    check(count / 2 <= delivered <= count, 'delivered', delivered, 'of', count)
    second = _order(1, 'BR_DRASSEN')
    _order(0, 'BR_MEDUNA')
    map_screen()
    pass_days(72)
    enter_sector('B13')
    check(delivered + second / 2 <= _in_crate() <= delivered + second, 'delivered', _in_crate() - delivered, 'of', second)
    check(not any(v('gpNewBobbyrShipments[%d].fActive' % i) for i in range(v('giNumberOfNewBobbyRShipment'))),
          'a shipment is still on the way')


def _die(number, attacker=None, battle=0):
    """A deadly hit, or bleeding to death"""
    put('gTacticalStatus.fEnemyInSector', battle)
    attacker = const('NOBODY') if attacker is None else attacker
    put(merc(number) + '.ubAttackerID', attacker)
    call('SoldierTakeDamage(&%s,2,200,0,%s,%d,0,0,1)' % (merc(number), const('TAKE_DAMAGE_BLOODLOSS'), attacker))
    wait(lambda: not m(number, 'bActive') or v('gMercProfiles[%d].bMercStatus' % PROFILE[number]) == const('MERC_IS_DEAD'), 30)
    answer()
    check(v('gMercProfiles[%d].bMercStatus' % PROFILE[number]) == const('MERC_IS_DEAD'), number, 'is dead')


PROFILE = {}


@full_only
def insurance():
    """Insurance for four mercs, who die in different ways"""
    kill_enemies()
    wait(lambda: not v('gfDisableRegionActive') and not v('gTacticalStatus.fEnemyInSector'), 60)
    answer(False)
    map_screen()
    for number in range(6):
        PROFILE[number] = m(number, 'ubProfile')
    check(_page('INSURANCE_CONTRACT'), 'page of the contracts')
    before = v('LaptopSaveInfo.iCurrentBalance')
    for form in range(1, 4):
        press(v('guiInsuranceAcceptClearForm%dButton' % form))
        answer()
        seconds(0.5)
    screenshot('contracts')
    press(v('guiInsContractNextBackButton'))
    seconds(2)
    press(v('guiInsuranceAcceptClearForm1Button'))
    seconds(1)
    screenshot('contracts2')
    insured = [i for i in range(6) if m(i, 'usLifeInsurance')]
    say('insured', insured, 'days', [m(i, 'iTotalLengthOfInsuranceContract') for i in insured], 'cost',
        before - v('LaptopSaveInfo.iCurrentBalance'))
    check(len(insured) == 4, 'insured are', insured)
    check(v('LaptopSaveInfo.iCurrentBalance') < before, 'it costs money')
    first, bled, killed, betrayed = insured
    map_screen()
    enter_sector('A9')
    # Within an hour after the contract
    _die(first)
    map_screen()
    pass_time(180)
    enter_sector('A9')
    # During a battle
    _die(bled, None, 1)
    put(merc(20) + '.bTeam', const('ENEMY_TEAM'))
    _die(killed, 20, 1)
    put(merc(20) + '.bTeam', 0)
    _die(betrayed, [i for i in range(6) if i not in insured][0])
    deaths = [v('gMercProfiles[%d].ubSuspiciousDeath' % PROFILE[i]) for i in insured]
    check(deaths == [const('VERY_SUSPICIOUS_DEATH'), 0, 0, const('SUSPICIOUS_DEATH')], 'suspicious', deaths)
    prices = {v('LaptopSaveInfo.pLifeInsurancePayouts[%d].ubMercID' % i):
              v('LaptopSaveInfo.pLifeInsurancePayouts[%d].iPayOutPrice' % i) for i in range(4)}
    say('payouts', prices)
    map_screen()
    check(save(4, 'insurance'), 'saving')
    restart()
    load(4)
    pass_days(9 * 24)
    mails = _mails()
    for name in 'INSUR_PAYMENT INSUR_SUSPIC INSUR_SUSPIC_2 INSUR_INVEST_OVER INSUR_1HOUR_FRAUD'.split():
        check(const(name) in mails, 'e-mail', name, 'is missing')
    say('open payouts', [v('LaptopSaveInfo.pLifeInsurancePayouts[%d].fActive' % i) for i in range(4)], 'mails', mails)
    _read_mails(shots=(7, 10, 12, 14))


def _call():
    """Calls the merc of the page, returns what happens"""
    press(v('giContactButton'))
    wait(lambda: v('gubVideoConferencingMode') not in (const('AIM_VIDEO_NOT_DISPLAYED_MODE'), const('AIM_VIDEO_POPUP_MODE'),
                                                       const('AIM_VIDEO_INIT_MODE')), 20)
    seconds(2)
    return v('gubVideoConferencingMode')


@full_only
def annoyed():
    """A merc of A.I.M. who is called and gets no answer, twice. Then hiring somebody with real clicks"""
    leave_sector()
    # The first pages of A.I.M. fill the list of the mercs
    for mode in 'AIM AIM_MEMBERS_SORTED_FILES AIM_MEMBERS'.split():
        check(_page(mode), 'page', mode)
    status = lambda: v('gMercProfiles[gbCurrentSoldier].bMercStatus')
    check(status() != 0, 'the first one is not at home', status())
    say('not at home:', _call())
    check(v('gubVideoConferencingMode') == const('AIM_VIDEO_MERC_ANSWERING_MACHINE_MODE'), 'answering machine')
    screenshot('machine')
    # The first click ends the speech
    for _ in range(3):
        if v('gubVideoConferencingMode') == const('AIM_VIDEO_MERC_ANSWERING_MACHINE_MODE'):
            press(v('giAnsweringMachineButton[1]'))
            seconds(2)
    wait(lambda: not v('gubVideoConferencingMode'), 20)
    for _ in range(40):
        if status() == 0:
            break
        press(v('giNextButton'))
        frames(5)
    who = v('gbCurrentSoldier')
    for expected in ('MERC_ANNOYED_BUT_CAN_STILL_CONTACT', 'MERC_ANNOYED_WONT_CONTACT'):
        check(_call() == const('AIM_VIDEO_FIRST_CONTACT_MERC_MODE'), 'no conversation', v('gubVideoConferencingMode'))
        screenshot(expected)
        check(wait(lambda: status() == const(expected), 400), expected, status())
        check(wait(lambda: not v('gubVideoConferencingMode'), 60), 'hangs up')
    say('will not talk:', _call())
    screenshot('unavailable')
    check(v('gubVideoConferencingMode') != const('AIM_VIDEO_FIRST_CONTACT_MERC_MODE'), 'talks although annoyed')
    if v('giXToCloseVideoConfButton') >= 0 and v('gubVideoConferencingMode'):
        press(v('giXToCloseVideoConfButton'))
    wait(lambda: not v('gubVideoConferencingMode'), 20)
    map_screen()
    pass_days(20)
    check(v('gMercProfiles[%d].bMercStatus' % who) == 0, 'forgiven after', v('gMercProfiles[%d].bMercStatus' % who))
    check(_page('AIM_MEMBERS'), 'page')
    before = v('LaptopSaveInfo.iCurrentBalance')
    contact, hire = const('AIM_VIDEO_FIRST_CONTACT_MERC_MODE'), const('AIM_VIDEO_HIRE_MERC_MODE')
    for _ in range(40):
        if status() == 0 and _call() == contact:
            for _ in range(3):
                if v('gubVideoConferencingMode') == contact:
                    press(v('giAuthorizeButton[0]'))
                    seconds(2)
            if v('gubVideoConferencingMode') == hire:
                break
            # Some do not like the team
            say(text('gMercProfiles[gbCurrentSoldier].zNickname'), 'refuses')
            for _ in range(5):
                if v('gubVideoConferencingMode') == contact:
                    press(v('giAuthorizeButton[1]'))
                    seconds(2)
            wait(lambda: not v('gubVideoConferencingMode'), 60)
        press(v('giNextButton'))
        frames(5)
    check(v('gubVideoConferencingMode') == hire, 'nobody can be hired')
    who = v('gbCurrentSoldier')
    press(v('giContractLengthButton[1]'))
    press(v('giBuyEquipmentButton[1]'))
    screenshot('hire')
    for _ in range(3):
        if status() == 0 and v('gubVideoConferencingMode') == hire:
            press(v('giAuthorizeButton[0]'))
            seconds(2)
    check(wait(lambda: v('gMercProfiles[%d].bMercStatus' % who) != 0, 60), 'hired')
    seconds(3)
    screenshot('hired')
    check(v('LaptopSaveInfo.iCurrentBalance') < before, 'it costs money')


def _own_character(seed, girl):
    """The way through the pages of the own character, with random answers"""
    chance = random.Random(seed)
    seen = []
    check(_page('CHAR_PROFILE'), 'page of the own character')
    for _ in range(80):
        page = v('iCurrentImpPage')
        seen.append(page)
        if page == const('IMP_HOME_PAGE'):
            if v('LaptopSaveInfo.fIMPCompletedFlag'):
                break
            for letter in 'XEP':
                key(letter, 'Left Shift')
            type_text('624')
            key('Return')
        elif page == const('IMP_BEGIN'):
            region('gIMPBeginScreenMouseRegions[0]')
            type_text('Alexander Konstantin Maximilian')
            region('gIMPBeginScreenMouseRegions[1]')
            type_text('Alexmaxi')
            region('gIMPBeginScreenMouseRegions[%d]' % (3 if girl else 2))
            screenshot('begin')
            press(v('giIMPBeginScreenButton[0]'))
        elif page == const('IMP_MAIN_PAGE'):
            press(v('giIMPMainPageButton[%d]' % (v('iCurrentProfileMode') + 1)))
        elif page == const('IMP_PERSONALITY'):
            press(v('giIMPPersonalityEntranceButton[0]'))
        elif page == const('IMP_PERSONALITY_QUIZ'):
            press(v('giIMPPersonalityQuizAnswerButton[%d]' % chance.randrange(4)))
            press(v('giIMPPersonalityQuizButton[0]'))
        elif page == const('IMP_PERSONALITY_FINISH'):
            seconds(3)
            press(v('giIMPPersonalityFinishButton[0]'))
        elif page == const('IMP_ATTRIBUTE_ENTRANCE'):
            press(v('giIMPAttributeEntranceButton[0]'))
        elif page == const('IMP_ATTRIBUTE_PAGE'):
            for _ in range(12):
                press(v('giIMPAttributeSelectionSliderButton[%d]' % chance.randrange(20)))
            screenshot('attributes')
            press(v('giIMPAttributeSelectionButton[0]'))
        elif page == const('IMP_ATTRIBUTE_FINISH'):
            press(v('giIMPAttributeFinishButton[0]'))
        elif page in (const('IMP_PORTRAIT'), const('IMP_VOICE')):
            buttons = 'giIMPPortraitButton' if page == const('IMP_PORTRAIT') else 'giIMPVoicesButton'
            for _ in range(chance.randrange(9)):
                press(v(buttons + '[%d]' % chance.randrange(2)))
            press(v(buttons + '[2]'))
        elif page == const('IMP_FINISH'):
            screenshot('finish')
            press(v('giIMPFinishButton[1]'))
        elif page == const('IMP_CONFIRM'):
            press(v('giIMPConfirmButton[0]'))
        for _ in range(3):
            frames(5)
            answer()
        wait(lambda: not v('fLoadPendingFlag'), 20)
        seconds(0.5)
    say('pages', seen)
    return v('LaptopSaveInfo.fIMPCompletedFlag') == 1


def _own(seed, girl):
    restart()
    game.new_game()
    check(_own_character(seed, girl), 'the character is not finished, page', v('iCurrentImpPage'))
    screenshot('done')
    number = const('PLAYER_GENERATED_CHARACTER_ID') + v('LaptopSaveInfo.iVoiceId')
    say(text('gMercProfiles[%d].zName' % number), text('gMercProfiles[%d].zNickname' % number), 'voice', v('LaptopSaveInfo.iVoiceId'),
        *(field + str(v('gMercProfiles[%d].%s' % (number, field))) for field in
          ('bLifeMax', 'bAgility', 'bDexterity', 'bStrength', 'bWisdom', 'bMarksmanship', 'bSkillTrait', 'bSkillTrait2',
           'bAttitude', 'bPersonalityTrait')))
    check(m(0, 'bActive') and m(0, 'ubProfile') == number, 'the character is not in the team')
    clear_sector('A9')
    map_screen()
    pass_days(60)
    check(const('IMP_EMAIL_PROFILE_RESULTS') in _mails(), 'e-mail about the character is missing')
    where_ = _mails().index(const('IMP_EMAIL_PROFILE_RESULTS'))
    _read_mails(shots=(where_,))
    map_screen()
    save(4, 'own')
    restart()
    load(4)
    check(m(0, 'ubProfile') == number and m(0, 'bLife') > 0, 'after loading')


@full_only
def own_man():
    """The own character, a man"""
    _own(1, False)


@full_only
def own_woman():
    """The own character, a woman"""
    _own(2, True)


@full_only
def text_field():
    """Typing in the middle of a text field with one free place, the letters behind move on"""
    check(_page('FLORIST_ORDERFORM'), 'order form')
    for _ in range(5):
        if v('(long)gpActive->szString'):
            break
        key('Tab')
    limit = v('gpActive->ubMaxChars')
    while v('gpActive->ubStrLen') < limit - 1:
        before = v('gpActive->ubStrLen')
        type_text('abcdefghij'[before % 10])
        if v('gpActive->ubStrLen') == before:
            break
    length = v('gpActive->ubStrLen')
    say('limit', limit, 'length', length)
    check(length == limit - 1, 'only', length, 'letters')
    old = text('gpActive->szString')
    for _ in range(3):
        key('Left')
    type_text('x')
    check(text('gpActive->szString') == old[:-3] + 'x' + old[-3:], text('gpActive->szString'), 'after', old)
    # Now it is full
    type_text('y')
    check(v('gpActive->ubStrLen') == limit, 'length', v('gpActive->ubStrLen'))
