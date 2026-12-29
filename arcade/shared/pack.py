#!/usr/bin/env python3
"""A rebuilt game onto the card: pack.py CARD_FOLDER PROGRAM.pgz KIND TITLE SHORT 'how to play'

KIND: Space, say, for Games/Space; or with a / the whole folder, Applications/Creativity."""
import sys
from pathlib import Path
card, program, kind, title, short, words = sys.argv[1:7]
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
import big_program
data = Path(program).read_bytes()
pgz, big, at, stage = big_program.make(data, title.upper() + '\n\n' + words.replace('\\n', '\n') + '\n\nRUN STOP  hold it, to leave')
folder = Path(card) / (kind if '/' in kind else f'Games/{kind}') / title
folder.mkdir(parents=True, exist_ok=True)
(folder / f'{short}.pgz').write_bytes(pgz)
(folder / f'{short}.big').write_bytes(big)
print(title, len(data), len(big), hex(at))
