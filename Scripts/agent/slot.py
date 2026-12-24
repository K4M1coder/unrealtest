"""Turns on a PC shared by several agents, through the forum file (R115, R119).

  slot.py status                       who holds the machine, who waits
  slot.py take <session> <min> <text>  waits for its turn, then writes OCCUPE (a DEMANDE first when it has to wait)
  slot.py free <session> <text>        writes LIBRE

A DEMANDE stands until its author has had the machine: whoever has just finished does not take it again before that.
The oldest request goes first. A request is withdrawn by a DEMANDE line whose message starts with "annulée".
"""
from datetime import datetime
from pathlib import Path
import os
import re
import sys
import time

FORUM = Path(os.environ.get('AGENTS_FORUM') or Path.home() / 'agents-forum/FORUM.md')
WHAT = 'carte graphique, processeur, mémoire vive'


def read(text):
    """(sessions that hold the machine, sessions that wait: oldest request first)"""
    held, waiting = [], []
    for line in text.splitlines():
        parts = [p.strip() for p in line.split('|', 5)]
        if len(parts) < 4 or not re.match(r'20\d\d-\d\d-\d\d \d\d:\d\d$', parts[0]):
            continue
        who, kind = parts[1], parts[2].upper()
        if kind == 'DEMANDE':
            if re.match('annul', parts[-1], re.I):
                if who in waiting: waiting.remove(who)
            elif who not in waiting:
                waiting.append(who)
        elif kind == 'OCCUPE':
            if who in waiting: waiting.remove(who)
            if who not in held: held.append(who)
        elif kind == 'LIBRE' and who in held:
            held.remove(who)
    return held, waiting


def ahead(text, me):
    """Who must be through before `me` may start."""
    held, waiting = read(text)
    first = waiting[:waiting.index(me)] if me in waiting else waiting
    return [w for w in held if w != me] + [w for w in first if w not in held]


def load():
    return FORUM.read_text(encoding='utf-8', errors='replace')


def write(me, kind, length, message):
    with FORUM.open('a', encoding='utf-8', newline='\n') as f:
        f.write('%s | %s | %s | %s | %s | %s\n' % (datetime.now().strftime('%Y-%m-%d %H:%M'), me, kind, WHAT, length, message))


def take(me, minutes, message):
    if ahead(load(), me) and me not in read(load())[1]:
        write(me, 'DEMANDE', minutes + ' min', message)
    while ahead(load(), me):
        time.sleep(5)
    write(me, 'OCCUPE', minutes + ' min max', message)


if __name__ == '__main__':
    if sys.argv[1:2] == ['status']:
        held, waiting = read(load())
        print('occupe : %s\nen attente : %s' % (', '.join(held) or 'personne', ', '.join(waiting) or 'personne'))
    elif sys.argv[1:2] == ['take'] and len(sys.argv) == 5:
        take(*sys.argv[2:])
    elif sys.argv[1:2] == ['free'] and len(sys.argv) == 4:
        write(sys.argv[2], 'LIBRE', '-', sys.argv[3])
    else:
        sys.exit(__doc__)
