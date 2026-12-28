#!/usr/bin/env python3
"""Cut recordings of Spelling B's words into a file for each word, as the K2 plays them (programs/kit/voice_k2.c).

usage: make_voice.py LANGUAGE recording.mp3 topic [topic ...] [--first N] [--pace P]

In the recording the words of the topics' files are spoken in their order, with at least a third of a second of silence between
them.  --first N: so many things are said before the first word.  --pace 0.9: a little slower.  It stops when it does not find
exactly as many words as there are in the files.  Needs ffmpeg and numpy.
"""
import argparse
import pathlib
import subprocess

import numpy as np

HERE = pathlib.Path(__file__).resolve().parent.parent / "programs/spelling-b/languages"
RATE = 24000
GAP, QUIET, SHORTEST = 38, .005, 8              # in hundredths of a second; how loud silence may be


def words_of(language, topic):
    lines = (HERE / language / f"{topic}.txt").read_text().splitlines()
    return [x.split(";")[0] for x in lines if x and x[0] != "#" and not x.startswith("level=")]


def load(path):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-f", "s16le", "-ac", "1", "-ar", str(RATE), "-"], capture_output=True, check=True)
    return np.frombuffer(raw.stdout, "<i2").astype(np.float32) / 32768


def parts(sound):
    step = RATE // 100
    n = len(sound) // step
    loud = np.sqrt((sound[:n * step].reshape(n, step) ** 2).mean(1))
    at = np.flatnonzero(loud > QUIET)
    found, start, last = [], at[0], at[0]
    for k in at[1:]:
        if k - last > GAP:
            found.append((start, last + 1))
            start = k
        last = k
    found.append((start, last + 1))
    return [(a * step, b * step) for a, b in found if b - a >= SHORTEST]


def main():
    ask = argparse.ArgumentParser(usage=__doc__)
    ask.add_argument("language")
    ask.add_argument("recording")
    ask.add_argument("topics", nargs="+")
    ask.add_argument("--first", type=int, default=0)
    ask.add_argument("--pace", type=float, default=1)
    a = ask.parse_args()
    sound = load(a.recording)
    where = [(t, i, w) for t in a.topics for i, w in enumerate(words_of(a.language, t), 1)]
    found = parts(sound)[a.first:]
    if len(found) != len(where):
        raise SystemExit(f"{a.recording}: {len(found)} words, and the files have {len(where)}")
    edge = int(RATE * .06)
    for (start, end), (topic, number, word) in zip(found, where):
        one = sound[max(0, start - edge):end + edge].copy()
        ramp = np.linspace(0, 1, edge // 2, dtype=np.float32)
        one[:len(ramp)] *= ramp
        one[-len(ramp):] *= ramp[::-1]
        body = one[np.abs(one) > .02]
        one *= min(.9 / np.abs(one).max(), .16 / np.sqrt((body ** 2).mean()))
        folder = HERE / a.language / "voice" / topic
        folder.mkdir(parents=True, exist_ok=True)
        # No header and no frame that needs the one before: the chip gets one file after the other as if they were one.
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ac", "1", "-ar", str(RATE), "-i", "-", "-af", f"atempo={a.pace},adelay=60,apad=pad_dur=0.35",
                        "-c:a", "libmp3lame", "-b:a", "48k", "-reservoir", "0", "-write_xing", "0", "-id3v2_version", "0", "-map_metadata", "-1",
                        str(folder / f"{number:02}.mp3")], input=one.tobytes(), check=True)
        print(f"{topic}/{number:02} {word} {(end - start) / RATE / a.pace:.2f}")


if __name__ == "__main__":
    main()
