#!/usr/bin/env python3
"""Build and run the tests with the compiler that comes with Windhawk.

The mod runs in the 32-bit windhawk.exe, so every test runs as x86 and x64. The
tests don't change real registrations, and don't contact running programs. One
test reads the registrations of this PC, and compares what both builds see.
With --images, draw the images of the README instead.
"""

import argparse
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from itertools import zip_longest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SOURCE = ROOT / 'src' / 'startup-change-monitor'

spec = importlib.util.spec_from_file_location('build', SOURCE / 'build.py')
build = importlib.util.module_from_spec(spec)
sys.dont_write_bytecode = True
spec.loader.exec_module(build)

EXTENSIONS = {
    'limited': r'C:\Example\startup-change-helper.exe',
    'task_select': r'C:\Example\startup-change-select.exe',
    'task_select_sha256': '0' * 64,
    'rainmeter': r'C:\Example\Rainmeter.exe',
    'rainmeter_ini': r'C:\Example\Skins\Startup\Audit\Audit.ini',
    'rainmeter_config': r'Startup\Audit',
    'wbemtest': True,
}
# Whether a test needs the extensions, the published mod, or both.
TESTS = {
    'system': ('core',),
    'tasks': ('core',),
    'notice': ('core',),
    'strings': ('core', 'full'),
    'icons': ('core',),
    'monitor': ('full',),
    'catalog': ('core',),
    'interaction': ('core',),
    'jump': ('core',),
    'limited': ('full',),
    'startup': ('core',),
    'task_open': ('core',),
    'wmi': ('core', 'full'),
}
TARGETS = {'x64': 'x86_64-w64-mingw32', 'x86': 'i686-w64-mingw32'}
LIBS = ('advapi32 shell32 user32 gdi32 dwmapi ole32 oleaut32 wbemuuid gdiplus '
        'comctl32 bcrypt uuid').split()


def check_text():
    """Checks of the sources that don't need a compiler."""
    build_input = (SOURCE / 'main.cpp').read_text(encoding='utf-8')
    for path in SOURCE.rglob('*.h'):
        build_input += path.read_text(encoding='utf-8')
    table = (SOURCE / 'strings.h').read_text(encoding='utf-8')
    names = set(re.findall(r'\{Str::(\w+),', table))
    used = set(re.findall(r'Str::(\w+)', build_input.replace(table, '')))
    assert names - used == set(), f'unused strings: {names - used}'
    assert used - names <= {'Count'}, f'unknown strings: {used - names}'

    japanese = re.compile('[\u3040-\u30ff\u4e00-\u9fff]')
    for path in [*SOURCE.glob('*.h'), *SOURCE.glob('extensions/*/*.h')]:
        if path.name != 'strings.h':
            text = path.read_text(encoding='utf-8')
            assert not japanese.search(re.sub(
                r'L"(タスク スケジューラ \(ローカル\)|タスク スケジューラ ライブラリ'
                r'|名前|状態)"', '', text)), f'untranslated text in {path.name}'

    core = build.assemble()
    assert build.DEFAULT_OUTPUT.read_text(encoding='utf-8') == core, \
        'run build.py'
    found = re.search(r'\bEXT_|MONITOR_TEST|Rainmeter|BCrypt|pipe\\', core)
    assert not found, f'{found[0]} in the published mod'
    print('PASS sources')


def run_program(program, folder, *arguments):
    environment = dict(os.environ, TEMP=str(folder), TMP=str(folder))
    return subprocess.run([program, *arguments], capture_output=True,
                          text=True, encoding='utf-8', errors='replace',
                          env=environment, timeout=120)


def compile_program(clang, folder, name, variant, arch):
    """Return the program, or raise an error with the compiler output."""
    program = folder / f'{name}-{variant}-{arch}.exe'
    source = HERE / f'{name}.cpp'
    command = [
        clang, '-std=c++23', '-O1', '-static', '-target', TARGETS[arch],
        '-DUNICODE', '-D_UNICODE', '-DWINVER=0x0A00', '-D_WIN32_WINNT=0x0A00',
        '-D_WIN32_IE=0x0A00', '-DNTDDI_VERSION=0x0A000008',
        '-D__USE_MINGW_ANSI_STDIO=0', '-Wno-unused-value',
        f'-I{folder / variant}', f'-I{SOURCE}', source, '-o', program,
        *(f'-l{lib}' for lib in LIBS),
    ]
    if 'int wmain(' in source.read_text(encoding='utf-8'):
        command.append('-municode')
    result = subprocess.run(command, capture_output=True, text=True,
                            encoding='utf-8', errors='replace')
    if result.returncode:
        raise RuntimeError(f'{program.stem}: {result.stderr[:4000]}')
    # The common controls of the current Windows version are needed for UIA.
    shutil.copy(ROOT / 'tests' / 'common-controls.manifest',
                f'{program}.manifest')
    return program


def compile_and_run(clang, folder, name, variant, arch, *arguments):
    try:
        program = compile_program(clang, folder, name, variant, arch)
        result = run_program(program, folder, *arguments)
    except (RuntimeError, subprocess.TimeoutExpired) as error:
        return False, str(error)
    return result.returncode == 0, (
        f'--- {program.stem}: exit code {result.returncode}\n'
        + result.stdout + result.stderr)


def compare_system(folder, archs):
    """Compare what the builds see. Repeat if something changed meanwhile."""
    for _ in range(3):
        outputs = [run_program(folder / f'system-core-{arch}.exe', folder)
                   for arch in archs]
        if any(output.returncode for output in outputs):
            return False, 'system: ' + ''.join(o.stdout[-500:] for o in outputs)
        if len({output.stdout for output in outputs}) == 1:
            lines = outputs[0].stdout.splitlines()
            return True, (f'PASS {" and ".join(archs)} see the same '
                          f'{len(lines)} locations')
    differences = '\n'.join(
        f'{a}\n    {b}' for a, b in zip_longest(
            *(o.stdout.splitlines() for o in outputs), fillvalue='(none)')
        if a != b)
    return False, 'The builds see different registrations:\n' + differences


def connect_across(clang, folder):
    """Let the 32-bit build select items in a window of a 64-bit process."""
    server, client = (
        compile_program(clang, folder, 'task_open', 'core', arch)
        for arch in ('x64', 'x86'))
    with subprocess.Popen([server, '--serve'], stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE, text=True) as process:
        try:
            pid = process.stdout.readline().strip()
            result = run_program(client, folder, '--connect', pid)
        finally:
            process.kill()
    return result.returncode == 0, (
        f'--- x86 client, x64 window: exit code {result.returncode}\n'
        + result.stdout + result.stderr)


def draw_images(clang, folder):
    images = ROOT / 'images' / 'startup-change-monitor'
    images.mkdir(parents=True, exist_ok=True)
    for language in ('en', 'ja'):
        output = folder / f'images-{language}'
        output.mkdir()
        passed, text = compile_and_run(clang, folder, 'demo', 'core',
                                       'x64', language, output)
        if not passed:
            sys.exit(text)
        subprocess.run(['magick', output / 'window.png', '-strip',
                        images / f'window-{language}.png'], check=True)
        frames = sorted(output.glob('frame-*.png'))
        command = ['magick', '-loop', '0', '-delay', '90', *frames[:-1],
                   '-delay', '300', frames[-1], '-layers', 'Optimize', '-strip',
                   images / f'history-{language}.gif']
        subprocess.run(command, check=True)
        print(f'PASS images: {language}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('tests', nargs='*', choices=[[], *TESTS])
    parser.add_argument('--images', action='store_true')
    parser.add_argument('--desktop', action='store_true',
                        help='also test UI Automation; leave the PC idle')
    parser.add_argument('--arch', nargs='+', choices=[*TARGETS],
                        default=[*TARGETS])
    parser.add_argument('--windhawk', type=Path,
                        default=Path(os.environ['ProgramFiles']) / 'Windhawk')
    args = parser.parse_args()
    clang = args.windhawk / 'Compiler' / 'bin' / 'clang++.exe'

    with tempfile.TemporaryDirectory() as temporary:
        folder = Path(temporary).resolve()
        for variant, options in (('core', {}), ('full', EXTENSIONS)):
            (folder / variant).mkdir()
            text = build.assemble(**options, test=True)
            (folder / variant / 'assembled.wh.cpp').write_text(
                text, encoding='utf-8')
            # The registry locations of List::system(), without the folders.
            start = text.index('void system() {') + len('void system() {')
            end = text.index('for (auto csidl :', start)
            (folder / variant / 'baseline.inc').write_text(
                text[start:end], encoding='utf-8')

        if args.images:
            draw_images(clang, folder)
            return
        check_text()
        jobs = [(name, variant, arch) for name in args.tests or TESTS
                for variant in TESTS[name] for arch in args.arch]

        def run_job(job):
            desktop = args.desktop and job[0] == 'task_open'
            passed, text = compile_and_run(clang, folder, *job,
                                           *(['--desktop'] if desktop else []))
            if passed and job[0] == 'system':
                text = text.splitlines()[0]
            return passed, text

        with ThreadPoolExecutor(6) as pool:
            results = list(pool.map(run_job, jobs))
        if ('system' in (args.tests or TESTS) and len(args.arch) > 1
                and all(passed for passed, _ in results)):
            results.append(compare_system(folder, args.arch))
        if args.desktop:
            results.append(connect_across(clang, folder))
        for _, text in results:
            print(text)
        if not all(passed for passed, _ in results):
            sys.exit(1)


if __name__ == '__main__':
    main()
