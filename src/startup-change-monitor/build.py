#!/usr/bin/env python3
"""Assemble startup-change-monitor.wh.cpp from the files in this folder.

Without options, the output is the self-contained mod. The options add the
extensions described in extensions/README.md; the paths of their external
programs are written into the generated file.
"""

import argparse
import hashlib
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_OUTPUT = HERE.parents[1] / 'mods' / 'startup-change-monitor.wh.cpp'
SVG = '{http://www.w3.org/2000/svg}'

# The order defines the values of enum class Symbol.
SYMBOLS = (
    'Task', 'Update', 'Registry', 'Folder', 'Login', 'Service', 'Driver',
    'Extension', 'Wmi', 'Warning', 'Refresh', 'Bell', 'Open', 'Copy', 'Add',
    'Change', 'Remove', 'History', 'Close', 'Filter',
)
FLAGS = (
    'EXT_LIMITED', 'EXT_TASK_SELECT', 'EXT_RAINMETER', 'EXT_WBEMTEST',
    'MONITOR_TEST', 'TASK_VIEW_ONLY',
)
CONDITION = re.compile(r'\s*#(ifdef|ifndef|else|endif|if)\b\s*(\w*)')
INCLUDE = re.compile(r'\s*#include "([^"]+)"\s*$')


def read_icon(name):
    """Return the GDI+ points and point types of a one-path SVG icon."""
    root = ET.parse(HERE / 'icons' / f'{name}.svg').getroot()
    paths = root.findall(f'{SVG}path')
    if root.get('viewBox') != '0 0 24 24' or len(paths) != 1:
        raise ValueError(f'{name}.svg: expected one path in a 24x24 view box')

    points, types = [], []
    tokens = paths[0].get('d').split()
    i = 0
    while i < len(tokens):
        command = tokens[i]
        i += 1
        if command == 'Z':
            types[-1] |= 0x80
            continue
        point_type, count = {'M': (0, 1), 'L': (1, 1), 'C': (3, 3)}[command]
        for _ in range(count):
            x, y = float(tokens[i]), float(tokens[i + 1])
            i += 2
            if not (0 <= x <= 24 and 0 <= y <= 24):
                raise ValueError(f'{name}.svg: point outside of the view box')
            points.append((x, y))
            types.append(point_type)
    return points, types


def icon_tables():
    def rows(items, size):
        return [
            '    ' + ' '.join(f'{item},' for item in items[i:i + size])
            for i in range(0, len(items), size)
        ]

    spans, all_points, all_types = [], [], []
    for name in SYMBOLS:
        points, types = read_icon(name)
        spans.append(f'    {{{len(all_points)}, {len(points)}}},  // {name}')
        all_points += points
        all_types += types

    return '\n'.join([
        '// clang-format off',
        '// Generated from the SVG files in icons/.',
        'enum class Symbol {',
        *rows(SYMBOLS, 6),
        '};',
        '',
        'struct SymbolSpan {',
        '    int offset;',
        '    int count;',
        '};',
        '',
        'constexpr SymbolSpan kSymbolSpans[] = {',
        *spans,
        '};',
        '',
        'constexpr BYTE kSymbolTypes[] = {',
        *rows(all_types, 16),
        '};',
        '',
        'const Gdiplus::PointF kSymbolPoints[] = {',
        *rows([f'{{{x}f, {y}f}}' for x, y in all_points], 4),
        '};',
        '// clang-format on',
    ])


def resolve(text, defined):
    """Resolve the conditional blocks of FLAGS, and only those."""
    output, stack = [], []
    for line in text.splitlines():
        match = CONDITION.match(line)
        if match:
            word, name = match.groups()
            if word in ('ifdef', 'ifndef', 'if'):
                known = word != 'if' and name in FLAGS
                stack.append(
                    [known, not known or (name in defined) == (word == 'ifdef')])
                if known:
                    continue
            elif word == 'else' and stack[-1][0]:
                stack[-1][1] = not stack[-1][1]
                continue
            elif word == 'endif' and stack.pop()[0]:
                continue
        if all(active for _, active in stack):
            output.append(line)
    if stack:
        raise ValueError('unterminated conditional block')
    return '\n'.join(output)


def load(path, defined):
    result = []
    for line in resolve(path.read_text(encoding='utf-8'), defined).splitlines():
        match = INCLUDE.match(line)
        if not match:
            result.append(line)
        elif match[1] == 'icon_tables.h':
            result.append(icon_tables())
        else:
            result.append(load(HERE / match[1], defined).strip('\n'))
    return '\n'.join(result)


def c_string(value):
    return str(value).replace('\\', '\\\\').replace('"', '\\"')


def assemble(limited=None, task_select=None, task_select_sha256=None,
             rainmeter=None, rainmeter_ini=None, rainmeter_config=None,
             wbemtest=False, test=False):
    defined = set()
    values = {}
    if limited:
        defined.add('EXT_LIMITED')
        values['LIMITED_EXE'] = c_string(limited)
    if task_select:
        defined.add('EXT_TASK_SELECT')
        if not re.fullmatch('[0-9A-Fa-f]{64}', task_select_sha256 or ''):
            raise ValueError('a SHA-256 of 64 hexadecimal digits is required')
        values['TASK_SELECT_EXE'] = c_string(task_select)
        values['TASK_SELECT_SHA256'] = task_select_sha256.upper()
    if rainmeter:
        defined.add('EXT_RAINMETER')
        if not rainmeter_ini or not rainmeter_config:
            raise ValueError('the skin file and its config are required')
        values['RAINMETER_EXE'] = c_string(rainmeter)
        values['RAINMETER_INI'] = c_string(rainmeter_ini)
        values['RAINMETER_CONFIG'] = c_string(rainmeter_config)
    if wbemtest:
        defined.add('EXT_WBEMTEST')
    if test:
        defined.add('MONITOR_TEST')
    values['EXTRA_LIBS'] = ' -lbcrypt' if task_select else ''

    text = load(HERE / 'main.cpp', defined)
    for name, value in values.items():
        text = text.replace(f'@{name}@', value)
    left = re.search(r'@[A-Z][A-Z0-9_]+@', text)
    if left:
        raise ValueError(f'no value for {left[0]}')
    return re.sub(r'\n{3,}', '\n\n', text).strip('\n') + '\n'


def add_options(parser):
    parser.add_argument('--limited', metavar='EXE',
                        help='installed path of startup-change-helper.exe')
    parser.add_argument('--task-select', metavar='EXE',
                        help='installed path of startup-change-select.exe')
    parser.add_argument('--task-select-sha256', metavar='HEX',
                        help='SHA-256 of that file (default: computed)')
    parser.add_argument('--rainmeter', metavar='EXE',
                        help='path of Rainmeter.exe')
    parser.add_argument('--rainmeter-ini', metavar='INI',
                        help='full path of the skin that receives the data')
    parser.add_argument('--rainmeter-config', metavar='NAME',
                        help=r'config name of that skin, such as Startup\Audit')
    parser.add_argument('--wbemtest', action='store_true',
                        help='open WMI entries by operating WMI Tester')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    add_options(parser)
    parser.add_argument('-o', '--output', type=Path)
    parser.add_argument('--check', action='store_true',
                        help='only verify that the output is up to date')
    args = parser.parse_args()

    extended = args.limited or args.task_select or args.rainmeter or args.wbemtest
    if extended and not args.output:
        parser.error('--output is required when an extension is added')
    if args.task_select and not args.task_select_sha256:
        args.task_select_sha256 = hashlib.sha256(
            Path(args.task_select).read_bytes()).hexdigest()

    text = assemble(args.limited, args.task_select, args.task_select_sha256,
                    args.rainmeter, args.rainmeter_ini, args.rainmeter_config,
                    args.wbemtest)
    output = args.output or DEFAULT_OUTPUT
    if args.check:
        if output.read_text(encoding='utf-8') != text:
            sys.exit(f'{output} is out of date')
        return
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(text, encoding='utf-8', newline='\n')


if __name__ == '__main__':
    main()
