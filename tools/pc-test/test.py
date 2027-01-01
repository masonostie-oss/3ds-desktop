#!/usr/bin/env python3
"""Runs the whole PC test. About a minute on four processors.

    python3 tools/pc-test/test.py [folder]      pictures of every step end up in folder/pictures
"""
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..')
OUT = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'build', 'pc-test'))
DESK = os.path.join(OUT, 'desk')
KEEP = '3ds/3ds-desktop'
bad = []


def fresh(name):
    p = os.path.join(OUT, 'cards', name)
    shutil.rmtree(p, ignore_errors=True)
    os.makedirs(p)
    return p


def desk(card, script, cut=-1, pictures=None):
    r = subprocess.run([DESK, card, pictures or card, str(cut)], input=script, capture_output=True, text=True, timeout=600)
    return r.returncode, r.stdout + r.stderr


def expect(ok, what, log=''):
    print(('good    ' if ok else 'BAD     ') + what)
    if not ok:
        bad.append(what)
        print('\n'.join('        ' + x for x in log.strip().splitlines()[-25:]))


def scripts():
    """Each .txt file here is one visit, played back button by button."""
    pics = os.path.join(OUT, 'pictures')
    shutil.rmtree(pics, ignore_errors=True)
    os.makedirs(pics)
    for f in sorted(os.listdir(os.path.join(HERE, 'visits'))):
        code, log = desk(fresh(f[:-4]), open(os.path.join(HERE, 'visits', f)).read(), pictures=pics)
        expect(code == 0, f'visit: {f[:-4]}', log)


def power_cut():
    """The power goes at every single step of saving over a note. One whole copy must be there each time."""
    first = 'open Notebook\ntype The first words\npress SELECT\nkey 267\nwait 200\npress START\npress A\nwait 20\n'
    old, new = 'The first words', 'The first words and then some more'
    card = fresh('cut')
    code, log = desk(card, first)
    note = os.path.join(card, 'Documents', 'The first words.txt')
    expect(code == 0 and os.path.exists(note) and open(note).read() == old, 'a first note is saved', log)
    again = 'wait 5\nops\npress START\npress B\ntap 80 10\nopen Notebook\nwait 4\nload /Documents/The first words.txt\nkey 259\ntype  and then some more\nkey 267\nops\ncrash\n'
    whole = fresh('cut-whole')
    shutil.copytree(card, whole, dirs_exist_ok=True)
    code, log = desk(whole, again)
    n = [int(x) for x in re.findall(r'ops (\d+)', log)]
    saved = open(os.path.join(whole, 'Documents', 'The first words.txt')).read()
    expect(len(n) == 2 and saved == new, f'the same note is saved again, in {n[-1] - n[0] if n else 0} steps', log)
    if len(n) != 2:
        return
    found = {old: 0, new: 0}

    def one(k):
        c = fresh(f'cut-{k}')
        shutil.copytree(card, c, dirs_exist_ok=True)
        code, log = desk(c, again, cut=k)
        if code != 42:
            return f'step {k}: the power never went ({code})\n{log}'
        code, log = desk(c, 'wait 5\nopen Notebook\nlist /Documents\nwait 5\n')     # looking in the folder tidies it
        left = os.listdir(os.path.join(c, 'Documents'))
        p = os.path.join(c, 'Documents', 'The first words.txt')
        t = open(p).read() if os.path.exists(p) else None
        if code or t not in found or left != ['The first words.txt']:
            return f'step {k}: {code}, {left}, {t!r}\n{log}'
        found[t] += 1
        shutil.rmtree(c)
        return None
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        r = [x for x in pool.map(one, range(n[0], n[1])) if x]
    expect(not r, f'the power cut at each of them: {found[old]} times the old note, {found[new]} times the new one', '\n'.join(r[:2]))
    expect(found[old] > 0 and found[new] > 0, 'and both kinds happened')


def crashes():
    """A note that was never saved comes back, and two bad starts give the plain page."""
    card = fresh('crash')
    desk(card, 'open Notebook\ntype Do not lose this\nwait 260\ncrash\n')
    code, log = desk(card, 'wait 10\nwindows 1\nfront New note\nwait 400\ncrash\n')
    expect(code == 3, 'what was never saved is back after a crash', log)
    card = fresh('starts')
    for _ in range(2):
        desk(card, 'wait 10\ncrash\n')
    code, log = desk(card, 'wait 10\nasking 1\nshot plain-page\npress A\nwait 400\nasking 0\n', pictures=os.path.join(OUT, 'pictures'))
    expect(code == 0, 'two bad starts, and the third asks what to do', log)
    code, log = desk(card, 'wait 10\nasking 0\n')
    expect(code == 0, 'after a good one it starts as always', log)


def monkeys():
    """Ten minutes of someone pressing anything, with pauses, a full card, and no memory now and then."""
    def one(seed):
        extra = 'scarce 1\n' if seed % 4 == 3 else ''
        return seed, *desk(fresh(f'monkey-{seed}'), f'{extra}monkey {seed} 9000\n')
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        r = list(pool.map(one, range(1, 5)))
    for seed, code, log in r:
        m = re.search(r'(\d+) KB at most', log)
        expect(code == 0, f'random presses for two and a half minutes, number {seed}' + (f', {int(m[1]) / 1024:.1f} MB at most' if m else ''), log)


def keys():
    """Nobody's key may ever be in the code."""
    files = subprocess.run(['git', 'ls-files'], cwd=ROOT, capture_output=True, text=True).stdout.split('\n')
    hit = []
    for f in files:
        p = os.path.join(ROOT, f)
        if f and os.path.isfile(p) and not f.endswith(('.png', '.avi', '.bin', '.pem')):
            if re.search(r'tvly-[A-Za-z0-9]{8}|sk-[A-Za-z0-9]{20}|ghp_[A-Za-z0-9]{20}|AIza[A-Za-z0-9_-]{30}', open(p, errors='ignore').read()):
                hit.append(f)
    expect(not hit, 'no keys in the code', ' '.join(hit))
    fonts = [f for f in files if re.search(r'\.(ttf|otf|elf|3dsx)$|^build/|(^|/)art\.h$', f)]
    expect(not fonts, 'and no Ostie Works fonts, or anything built with them', ' '.join(fonts))
    wild = []
    for d in ('core', 'apps'):
        for f in os.listdir(os.path.join(ROOT, d)):
            if re.search(r'\bfopen\b|\bfwrite\b|<3ds\.h>|<citro', open(os.path.join(ROOT, d, f)).read()):
                wild.append(f)
    expect(not wild, 'nothing above plat.h opens a file or knows the 3DS', ' '.join(wild))


def main():
    os.makedirs(OUT, exist_ok=True)
    subprocess.run([os.path.join(HERE, 'build.sh'), OUT], check=True)
    for t in (keys, scripts, power_cut, crashes, monkeys):
        t()
    shutil.rmtree(os.path.join(OUT, 'cards'))
    print(f'\n{len(bad)} went wrong' if bad else '\nall good')
    sys.exit(1 if bad else 0)


main()
