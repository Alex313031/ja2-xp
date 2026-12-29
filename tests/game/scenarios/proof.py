"""Mistakes on purpose, each test must fail. They show that the tests find something. Run with --proof"""
from game import *


def frozen_merc():
    """An animation that never ends"""
    who = mercs()[0]
    put(merc(who) + '.fInNonintAnim', 1)
    settle('frozen on purpose', who, 5)


def memory_error():
    """Reads behind the last tile of the map"""
    call('LightTrueLevel(25602,0)')


def crash():
    """Uses a bad pointer"""
    put('gpWorldLevelData', 1)
    seconds(1)


def endless_loop():
    """A list that points to itself, the game never comes back from drawing it"""
    grid = m(mercs()[0], 'sGridNo')
    put('gpWorldLevelData[%d].pLandHead->pNext' % grid, 'gpWorldLevelData[%d].pLandHead' % grid)
    seconds(1)
    call('AddLandToTail(%d,0)' % grid)


def failed_assertion():
    """An assertion of the game"""
    call('_FailMessage((unsigned char*)0,1,(unsigned char*)"on purpose")')
