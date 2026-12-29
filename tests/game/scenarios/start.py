"""Start of a new game"""
import game
from game import *

# AIM mercs of the starting team, among them a doctor and a mechanic
MERCS = (12, 5, 22, 9, 36, 0)


def _hire(profile):
    """The last step of hiring in the laptop"""
    put('AimMercArray[gbCurrentIndex]', profile)
    put('gbCurrentSoldier', profile)
    put('gubContractLength', const('AIM_CONTRACT_LENGTH_TWO_WEEKS'))
    put('gfBuyEquipment', 1)
    put('giContractAmount', v('gMercProfiles[%d].uiBiWeeklySalary' % profile))
    check(flag('AimMemberHireMerc()'), 'hiring', profile)


def new_game():
    """Main menu, new game, hiring, arrival in the first sector, saving"""
    game.new_game()
    if not DEMO:
        call('AddTransactionToPlayersBook(ANONYMOUS_DEPOSIT,0,GetWorldTotalMin(),1000000)')
        for profile in MERCS:
            _hire(profile)
        frames(10)
        map_screen()
        screenshot('map')
        pass_time(8 * 60)
        check(wait(lambda: on('GAME_SCREEN') and len(mercs()) == len(MERCS) and v('gfIngagedInDrop') == 0, 180),
              'not all mercs landed', mercs())
        seconds(5)
    check(on('GAME_SCREEN'), 'not in a sector but on', screen_name())
    say('mercs', mercs(), 'enemies', team(1), 'time', day_hour())
    screenshot('arrived')
    check(save(1, 'start'), 'saving')


new_game.starts_with = 0
