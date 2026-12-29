"""Compares the state of the game before saving with the state after loading"""
import re

import gdb

from game import *

# Values and lists that are part of a saved game
VALUES = '''
Menptr gMercProfiles gTacticalStatus SectorInfo StrategicMap LaptopSaveInfo gubQuest gubFact gStrategicStatus
gMineStatus gTownLoyalty gArmsDealerStatus SquadMovementGroups KeyTable gbPublicOpplist gbPublicNoiseLevel
gMeanwhileDef gCurrentMeanwhileDef gGameOptions
guiGameClock guiCurrentUniqueSoldierId gfAtLeastOneMercWasHired gfHavePurchasedItemsFromTony fHelicopterAvailable
iHelicopterVehicleId iTotalAccumulatedCostByPlayer fSkyRiderAvailable fHelicopterIsAirBorne fHeliReturnStraightToBase
fHoveringHelicopter uiStartHoverTime guiHelicopterSkyriderTalkState guiEnvWeather gubHelicopterHitsTaken
fHelicopterDestroyed fFoundTixa fSkyRiderSetUp fRefuelingSiteAvailable gfMeanwhileTryingToStart gfInMeanwhile
sDeadMercs uiMeanWhileFlags iPortraitNumber sWorldSectorLocationOfFirstBattle fUnReadMailFlag fNewMailFlag
fNewFilesInFileViewer gfLastBoxingMatchWonByPlayer fSamSiteFound gubNumTerrorists gubCambriaMedicalObjects
gubBoxingMatchesWon gubBoxersRests gfBoxersResting gubDesertTemperature gubGlobalTemperature
gfCreatureMeanwhileScenePlayed gfPlayerTeamSawJoey gsBoxerGridNo gubBoxerID gfBoxerFought
gWorldSectorX gWorldSectorY gbWorldSectorZ gubEnvLightValue
'''.split()
LISTS = {'gpEventList': 'next', 'gpGroupList': 'next', 'gpUndergroundSectorInfoHead': 'next', 'pEmailList': 'Next'}
ARRAYS = {'gWorldItems': 'guiNumWorldItems', 'pVehicleList': 'ubNumberOfVehicles', 'gGarrisonGroup': 'giGarrisonArraySize',
          'gPatrolGroup': 'giPatrolArraySize'}

_leaf_cache = {}


def _leaves(kind, name=''):
    """[(offset, size, name, is pointer)] of all values in a type"""
    kind = kind.strip_typedefs()
    if kind.code == gdb.TYPE_CODE_ARRAY:
        part = _leaves(kind.target())
        size = kind.target().sizeof
        return [(i * size + o, s, '[%d]%s' % (i, n), p) for i in range(kind.range()[1] + 1) for o, s, n, p in part]
    if kind.code in (gdb.TYPE_CODE_STRUCT, gdb.TYPE_CODE_UNION):
        return [(f.bitpos // 8 + o, s, '.%s%s' % (f.name, n), p)
                for f in kind.fields() for o, s, n, p in _leaves(f.type)]
    return [(0, kind.sizeof, '', kind.code == gdb.TYPE_CODE_PTR)]


def _names(kind):
    """For each byte of a type the value it belongs to, None for pointers and gaps"""
    key = str(kind)
    if key not in _leaf_cache:
        result = [None] * kind.sizeof
        for offset, size, name, pointer in _leaves(kind):
            if not pointer:
                result[offset:offset + size] = [(offset, size, name)] * size
        _leaf_cache[key] = result
    return _leaf_cache[key]


def _read(object_):
    return bytes(gdb.selected_inferior().read_memory(int(object_.address), object_.type.sizeof))


def snapshot():
    """All values as {name: (names of the parts, bytes)}"""
    result = {}
    for name in VALUES:
        object_ = value(name)
        kind = object_.type.strip_typedefs()
        if kind.code == gdb.TYPE_CODE_ARRAY:
            data, size = _read(object_), kind.target().sizeof
            for i in range(kind.range()[1] + 1):
                # Of an unused soldier only this fact counts
                if name == 'Menptr' and not m(i, 'bActive'):
                    result['Menptr[%d]' % i] = 'unused'
                else:
                    result['%s[%d]' % (name, i)] = _names(kind.target()), data[i * size:(i + 1) * size]
        else:
            result[name] = _names(kind), _read(object_)
    for name, following in LISTS.items():
        item, i = value(name), 0
        while int(item):
            result['%s[%d]' % (name, i)] = _names(item.type.target()), _read(item.dereference())
            item, i = item[following], i + 1
    for name, count in ARRAYS.items():
        first = value(name)
        for i in range(v(count)):
            result['%s[%d]' % (name, i)] = _names(first.type.target()), _read(first[i])
    return result


def differences(before, after):
    """[(value, before, after)] of everything that is not equal"""
    result = []
    for name in sorted(before.keys() | after.keys()):
        a, b = before.get(name, 'missing'), after.get(name, 'missing')
        if a == b:
            continue
        if isinstance(a, str) or isinstance(b, str):
            result.append((name, a if isinstance(a, str) else 'used', b if isinstance(b, str) else 'used'))
            continue
        for part in dict.fromkeys(part for part, x, y in zip(a[0], a[1], b[1]) if x != y and part):
            offset, size, field = part
            result.append((name + field, *(int.from_bytes(s[1][offset:offset + size], 'little') for s in (a, b))))
    return result


# Values that the game itself changes while loading: animation, waiting times, drawing, sound, and
# positions of soldiers between two tiles. SF_MAP_MODIFICATIONS is explained in compare().
IGNORED = re.compile(r'''Menptr\[\d+\]\.(
    fUInewMerc|ubLastFootPrintSound|\w*Counter|\w*Clock|us\w*Ani\w*|s\w*Ani\w*|AnimCache.*|iLight|ubPendingActionAnimCount|fSoldierWasMoving
    |sBoundingBox\w+|d\w+Pos|dNextBleed|s[XY]|sDest[XY]|sOldGridNo|sInsertionGridNo|sReservedMovementGridNo|\w*SoundID|iFaceIndex
    |uiTimeOfLastRandomAction|uiAnimSubFlags|uiStatusFlags|fTurningFromPronePosition|sLocationOfFadeStart|bTilesMoved|usUIMovementMode
    |sHeightAdjustment|sDesiredHeight|sLastTarget|fIsSoldierMoving|sLocatorFrame|fBeginFade|sZLevelOverride
    |sWalkToAttack.*|b\w*Dir\w*|ubStrategicInsertionCode|usStrategicInsertionData|sX|sY|bMovementDirection
    )$|gTacticalStatus\.(bNumFoughtInBattle.*|ui\w*(Time|Clock|Counter)\w*|uiFlags|ubGuidedMissile\w*)
    |\w+\[\d+\]\.bPadding.*''', re.X)


def compare(before, after, name=''):
    """Reports the values that saving and loading changed"""
    count = 0
    for part, a, b in differences(before, after):
        if IGNORED.match(part):
            continue
        # The game writes these changes again when it leaves the sector
        if part.startswith('SectorInfo') and part.endswith('uiFlags') and isinstance(a, int) \
                and a ^ b == const('SF_MAP_MODIFICATIONS_TEMP_FILE_EXISTS'):
            continue
        count += 1
        if count <= 40:
            fail('LOST' if name == '' else 'LOST ' + name, part, a, '->', b)
    say('compared', name, len(before), 'objects,', count, 'differences')
    return count


def roundtrip(name, slot=2):
    """Saves, starts the program again, loads, and compares everything"""
    screen_before = screen()
    if not check(save(slot, name), 'saving', name):
        return
    before = snapshot()
    restart()
    begin_load(slot)
    compare(before, snapshot(), name)
    end_load()
    check(screen() == screen_before, 'after loading', name, 'on', screen_name(), 'instead of', screen_name(screen_before))
    screenshot(name)
