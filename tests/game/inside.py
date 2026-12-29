"""Started by run.py inside of gdb: runs one test of a scenario file"""
import os
import sys
import time
import traceback

here = os.path.dirname(os.path.abspath(os.environ['JA2_TEST_INSIDE']))
sys.path[:0] = [here, os.path.join(here, 'scenarios')]
sys.dont_write_bytecode = True
import gdb
import game

module, name = os.environ['JA2_TEST_NAME'].split('.')
start = time.time()
try:
    game.start_program()
    test = getattr(__import__(module), name)
    slot = getattr(test, 'starts_with', 1)
    if slot:
        game.load(slot)
    test()
    game.screenshot('end')
    game.say('DONE')
except game.Stop as error:
    if str(error):
        game.fail(error)
except Exception:
    game.fail(traceback.format_exc())
    if gdb.selected_inferior().pid:
        game.screenshot('end')
if gdb.selected_inferior().pid:
    gdb.execute('kill', to_string=True)
