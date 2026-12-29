#!/usr/bin/env python3
"""Plays the game automatically and reports crashes, hangs and wrong results.

See README.md in this folder.
"""
import argparse
import ast
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
# Messages of the sanitizers and of the game itself that are always bugs
ERRORS = re.compile(r'runtime error:|ERROR: AddressSanitizer|MESSAGEBOX:|Assertion Failure')
# Bugs described in docs/KNOWN_ISSUES.md
KNOWN = re.compile(r'src/(Tactical/Morale|TacticalAI/NPC)\.c:\d+:\d+: runtime error: index \d+ out of bounds for type .INT8 ?\[75\]')

MEMORY_FOR_ONE_TEST = 1024 * 1024       # kB, game and gdb together needed up to 770 MB


def tests(version):
    """All test functions in the scenario files: {name: (first line of its description, own setup)}"""
    found = {}
    for path in sorted((HERE / 'scenarios').glob('*.py')):
        for node in ast.parse(path.read_text()).body:
            if not isinstance(node, ast.FunctionDef) or node.name.startswith('_'):
                continue
            marks = {d.id for d in node.decorator_list if isinstance(d, ast.Name)}
            if version == 'demo' and 'full_only' in marks or version == 'full' and 'demo_only' in marks:
                continue
            found[path.stem + '.' + node.name] = (ast.get_docstring(node) or '').split('\n')[0]
    return found


def find_errors(log):
    """Reports of the sanitizers with the first lines of the call stack, each one once"""
    lines, result, seen = log.read_text(errors='replace').splitlines(), [], set()
    for i, line in enumerate(lines):
        if ERRORS.search(line) and not KNOWN.search(line):
            line = line.replace(str(ROOT) + '/', '')
            if line not in seen:
                seen.add(line)
                stack = [re.sub(r'\s+(#\d+) 0x\w+ in', r'    \1', s).replace(str(ROOT) + '/', '')
                         for s in lines[i + 1:i + 25] if re.match(r'\s+#\d', s)]
                result.append('\n'.join([line] + stack[:7]))
    return result


def tests_at_once():
    """One for each processor core, but only as many as fit into the free memory"""
    free = re.search(r'MemAvailable:\s+(\d+) kB', Path('/proc/meminfo').read_text())
    return max(1, min(os.cpu_count() or 1, int(free[1]) // MEMORY_FOR_ONE_TEST))


class Runner:
    def __init__(self, options):
        self.options = options
        preset = options.build or ('linux-asan-demo' if options.version == 'demo' else 'linux-asan')
        self.program = ROOT / 'build' / preset / 'bin/ja2'
        self.driver = ROOT / 'build' / preset / 'bin/libja2driver.so'
        self.work = Path(options.work).resolve() / options.version
        for path in (self.program, self.driver, Path(options.datadir, 'Data')):
            if not path.exists():
                sys.exit(f'{path} is missing, see README.md')
        libraries = subprocess.run(['ldd', self.program], capture_output=True, text=True).stdout
        asan = re.search(r'libasan\S* => (\S+)', libraries)
        self.preload = ':'.join(([asan[1]] if asan else []) + [str(self.driver)])
        self.base = self.work / 'base'

    def run(self, name, base=True):
        """Runs one test, returns True if it passed"""
        folder = self.work / name
        shutil.rmtree(folder, ignore_errors=True)
        folder.mkdir(parents=True)
        user = folder / 'user'
        if base:
            shutil.copytree(self.base, user)
        else:
            user.mkdir()
        start = time.time()
        environment = dict(
            os.environ, JA2_TEST_NAME=name, JA2_TEST_WORK=str(folder), JA2_TEST_VERSION=self.options.version,
            JA2_TEST_SEED=str(self.options.seed), JA2_TEST_PRELOAD=self.preload,
            JA2_TEST_INSIDE=str(HERE / 'inside.py'), SDL_VIDEODRIVER='dummy', SDL_RENDER_DRIVER='software',
            ASAN_OPTIONS='detect_leaks=0:detect_stack_use_after_return=0:abort_on_error=1',
            UBSAN_OPTIONS='print_stacktrace=1')
        command = ['gdb', '-nx', '-q', '-batch', '-x', str(HERE / 'inside.py'), '--args', str(self.program),
                   '--datadir', str(Path(self.options.datadir).resolve()), '--userdir', str(user), '--window']
        process = subprocess.Popen(command, env=environment, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT, text=True, errors='replace', start_new_session=True)
        try:
            output = process.communicate(timeout=self.options.timeout)[0]
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)      # gdb and the game, both started here
            output = process.communicate()[0] + '\nFAIL timeout\n'
        (folder / 'output.txt').write_text(output)
        lines = [l for l in output.splitlines()]
        log = folder / 'game.log'
        errors = find_errors(log) if log.exists() else []
        passed = 'DONE' in lines and 'FAIL' not in output and not errors
        report = [f'{"ok    " if passed else "FAILED"} {name} ({time.time() - start:.0f} s)']
        if not passed:
            first = next((i for i, l in enumerate(lines) if l.startswith('FAIL')), len(lines))
            report += ['  ' + l for l in lines[first:first + 40]] if first < len(lines) else \
                      ['  ' + l for l in lines[-8:]] if 'DONE' not in lines else []
        report += ['  ' + e.replace('\n', '\n  ') for e in errors[:6]]
        if self.options.verbose:
            report += ['  | ' + l for l in lines]
        print('\n'.join(report), flush=True)
        return passed

    def prepare(self):
        """The first test makes the saved game with which the others start"""
        saved = self.base / 'SavedGames'
        if not self.options.fresh and saved.exists() and saved.stat().st_mtime > self.program.stat().st_mtime:
            return
        if not self.run('start.new_game', base=False):
            sys.exit('No saved game for the other tests')
        shutil.rmtree(self.base, ignore_errors=True)
        shutil.copytree(self.work / 'start.new_game/user', self.base)
        saved.touch()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('version', choices=['full', 'demo'])
    parser.add_argument('names', nargs='*', help='tests or files to run, for example "campaign" or "campaign.travel"')
    parser.add_argument('--datadir', help='folder that contains the "Data" folder of the game')
    parser.add_argument('--work', default=str(ROOT / 'build/gametest'), help='folder for the results')
    parser.add_argument('--build', help='preset of the program, default linux-asan or linux-asan-demo')
    parser.add_argument('--list', action='store_true', help='only show the tests')
    parser.add_argument('--proof', action='store_true', help='check that the tests find mistakes made on purpose')
    parser.add_argument('--fresh', action='store_true', help='make the starting saved game again')
    parser.add_argument('--seed', type=int, default=1, help='other random numbers')
    parser.add_argument('--timeout', type=int, default=1800, help='seconds for one test')
    parser.add_argument('-j', type=int, default=tests_at_once(),
                        help='tests at the same time, here %(default)s because of the processor and the free memory')
    parser.add_argument('-v', '--verbose', action='store_true', help='show the output of all tests')
    options = parser.parse_args()

    available = tests(options.version)
    names = [n for n in available if n != 'start.new_game' and n.startswith('proof.') == options.proof and
             (not options.names or n in options.names or n.split('.')[0] in options.names)]
    if options.list:
        for name in names:
            print(f'{name:36} {available[name]}')
        return 0
    if not options.datadir:
        parser.error('--datadir is needed')
    unknown = [n for n in options.names if n != 'start' and n not in names and n not in {x.split('.')[0] for x in names}]
    if unknown:
        parser.error('unknown: ' + ' '.join(unknown))

    runner = Runner(options)
    runner.prepare()
    with ThreadPoolExecutor(options.j) as pool:
        results = list(pool.map(runner.run, names))
    if options.proof:
        print(f'{len(results) - sum(results)} of {len(results)} mistakes found')
        return 1 if any(results) else 0
    print(f'{sum(results)} of {len(results)} tests passed')
    return 0 if all(results) else 1


if __name__ == '__main__':
    sys.exit(main())
