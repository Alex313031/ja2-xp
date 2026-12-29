#!/usr/bin/env python3
"""Compares the text tables of all languages with the English ones.

Reports tables that are missing, tables with another number of entries (an
array of pointers would end too early) and texts with other placeholders than
the English text (printf would read parameters that do not exist).

Usage: check_languages.py [LANGUAGE...]
"""
import re
import sys
from pathlib import Path

UTILS = Path(__file__).resolve().parent.parent / 'ja2/Build/Utils'
LANGUAGES = ['Dutch', 'French', 'German', 'Italian', 'Polish', 'Russian']

TOKEN = re.compile(r'''
      (?P<comment>/\*.*?\*/|//[^\n]*)
    | (?P<directive>^[ \t]*\#[^\n]*)
    | (?P<string>L?"(?:\\.|[^"\\])*")
    | (?P<char>L?'(?:\\.|[^'\\])*')
    | (?P<word>\w+)
    | (?P<punct>[^\s])
    ''', re.X | re.S | re.M)
PLACEHOLDER = re.compile(r'%(?:%|[-+ #0]*[0-9*]*(?:\.[0-9*]+)?(?:h|l|I64)?[a-zA-Z])')


def tables(path):
    """Returns {name: (line, [(line, text), ...])} of all tables in a file"""
    source = path.read_text(encoding='utf-8')
    tokens, line, pos = [], 1, 0
    for m in TOKEN.finditer(source):
        line += source.count('\n', pos, m.start())
        pos = m.start()
        if m.lastgroup not in ('comment', 'directive'):
            tokens.append((m.lastgroup, m.group(), line))

    result, i = {}, 0
    while i < len(tokens):
        if tokens[i][1] != '=' or i + 1 >= len(tokens) or tokens[i + 1][1] != '{':
            i += 1
            continue
        # the name stands before the brackets of the array
        n = i - 1
        while tokens[n][1] != '[':
            n -= 1
        while tokens[n - 1][1] == ']':
            while tokens[n][1] != '[' or tokens[n - 1][1] == ']':
                n -= 1
        name, entries, depth, last = tokens[n - 1][1], [], 0, None
        i += 1
        while True:
            kind, text, line = tokens[i]
            if kind == 'string':
                text = text[text.index('"') + 1:-1]
                if last == 'string':
                    entries[-1] = (entries[-1][0], entries[-1][1] + text)
                else:
                    entries.append((line, text))
            depth += {'{': 1, '}': -1}.get(text, 0) if kind == 'punct' else 0
            last = kind
            i += 1
            if depth == 0:
                break
        result[name] = (tokens[n - 1][2], entries)
    return result


def placeholders(text):
    return [p for p in PLACEHOLDER.findall(text) if p != '%%']


def main():
    english = tables(UTILS / '_EnglishText.c')
    problems = 0
    for language in sys.argv[1:] or LANGUAGES:
        path = UTILS / f'_{language}Text.c'
        other = tables(path)
        for name, (_, texts) in english.items():
            if name not in other:
                print(f'{path.name}: {name} is missing')
                problems += 1
                continue
            line, translated = other[name]
            if len(translated) != len(texts):
                print(f'{path.name}:{line}: {name} has {len(translated)} texts instead of {len(texts)}')
                problems += 1
                continue
            for (_, a), (line, b) in zip(texts, translated):
                if placeholders(a) != placeholders(b):
                    print(f'{path.name}:{line}: {name}: "{a}" -> "{b}"')
                    problems += 1
    print(f'{len(english)} tables, {problems} differences')
    return problems != 0


if __name__ == '__main__':
    sys.exit(main())
