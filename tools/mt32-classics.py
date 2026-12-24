#!/usr/bin/env python3
"""Writes a listening test for the Roland MT-32 as a MIDI file: mt32-classics.py OUTPUT.mid

The openings of eight well-known works, all in the public domain, each with other instruments:
Strauss, Also sprach Zarathustra (brass, timpani, organ); Bach, Toccata in D minor (organ); Beethoven, Symphony No. 5 (strings, horns, timpani); Beethoven,
Fuer Elise (piano); Mozart, Eine kleine Nachtmusik (strings); Wagner,
Ride of the Valkyries (brass); Beethoven, Ode to Joy (orchestra and
choir); Rossini, William Tell (trumpets, drums). These short arrangements were written for this
project from the melodies and are under its licence.

They use the MT-32's own instrument numbers, channels 2 to 10, and its panning, where 0 is right:
a General MIDI synthesizer needs the converter to play them as meant.
"""
import re
import struct
import sys

Q = 480
STEPS = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
LENGTHS = {"w": 4 * Q, "h": 2 * Q, "q": Q, "e": Q // 2, "s": Q // 4, "t": Q // 8}


class Tune:
    def __init__(self):
        self.events, self.conductor, self.now = [], [], 0

    def send(self, when, *message):
        self.events.append((when, len(self.events), bytes(message)))

    def tempo(self, speed, at=0):
        self.conductor.append((self.now + at, len(self.conductor), b"\xff\x51\x03" + round(60e6 / speed).to_bytes(3, "big")))

    def display(self, text):
        """Twenty letters for the MT-32's display."""
        data = b"\x20\0\0" + text.center(20).encode()
        self.conductor.append((self.now, len(self.conductor), b"\xf0" + bytes([len(data) + 6]) + b"\x41\x10\x16\x12" +
                               data + bytes([-sum(data) & 127, 0xf7])))

    def part(self, channel, instrument, volume, pan=64):
        """The instrument counts from 1, as in Roland's list."""
        self.send(self.now, 0xc0 | channel - 1, instrument - 1)
        self.send(self.now, 0xb0 | channel - 1, 7, volume * 3 // 4)     # many voices at once must fit
        self.send(self.now, 0xb0 | channel - 1, 10, pan)

    def play(self, channel, music, velocity=90, at=0, up=0, hold=0.9):
        """Notes such as "A4s", "C#5q.", chords "C4+E4+G4h", rests "Rq", and ">" for louder.
        Returns the length."""
        tick = self.now + at
        for word in music.split():
            loud = velocity + 18 * word.startswith(">")
            names, letter, dots = re.fullmatch(r">?([A-G#b0-9+R]+)([whqest])(\.*)", word).groups()
            length = LENGTHS[letter] * 3 // 2 if dots else LENGTHS[letter]
            for name in names.split("+"):
                if name != "R":
                    key = 12 * (int(name[-1]) + 1) + STEPS[name[0]] + name.count("#") - name.count("b") + up
                    self.send(tick, 0x90 | channel - 1, key, min(loud, 127))
                    self.send(tick + int(length * hold), 0x80 | channel - 1, key, 64)
            tick += length
        return tick - self.now - at

    def drums(self, keys, rhythm, velocity=90, at=0):
        tick = self.now + at
        for letter, stroke in re.findall(r"([qest])([xo.])", rhythm):
            if stroke != ".":
                for key in keys:
                    self.send(tick, 0x99, key, velocity if stroke == "x" else velocity * 2 // 3)
                    self.send(tick + 40, 0x89, key, 64)
            tick += LENGTHS[letter]

    def write(self, path):
        def track(items):
            data, last = b"", 0
            for when, _, message in sorted(items):
                delta, last = when - last, when
                data += bytes([0x80 | delta >> s & 127 for s in (21, 14, 7) if delta >> s] + [delta & 127]) + message
            return b"MTrk" + struct.pack(">I", len(data)) + data

        end = (self.now, 1 << 30, b"\xff\x2f\0")
        with open(path, "wb") as file:
            file.write(b"MThd" + struct.pack(">IHHH", 6, 1, 2, Q) + track([*self.conductor, end]) + track([*self.events, end]))


def zarathustra(tune):
    tune.display("ZARATHUSTRA")
    tune.tempo(84)
    tune.part(2, 89, 118, 50)                # Trumpet 1
    tune.part(3, 91, 108, 90)                # Trombone 1
    tune.part(4, 93, 105, 30)                # Fr Horn 1
    tune.part(5, 57, 110, 64)                # Contrabass
    tune.part(6, 13, 95, 64)                 # Pipe Org 1
    tune.part(7, 49, 105, 100)               # Str Sect 1
    tune.part(8, 113, 120)                   # Timpani
    for turn, (first, then) in enumerate((("E", "Eb"), ("Eb", "E"), ("E", "F"))):
        length = (4 if turn == 0 else 0) * Q
        tune.play(5, "C1+C2w C1+C2w C1+C2w" if turn == 0 else "C1+C2w C1+C2w", 80, hold=1)
        tune.play(6, "C2w C2w C2w" if turn == 0 else "C2w C2w", 70, hold=1)
        tune.now += length
        tune.play(2, "C4h G4h C5h.", 92 + 8 * turn, hold=1)
        tune.now += 7 * Q
        for channel, notes, tail in ((2, "C5+{0}5", 112), (3, "G3+C4+{0}4", 110), (4, "C4+G4", 104), (7, "G4+C5+{0}5", 104)):
            if turn < 2:
                tune.play(channel, notes.format(first) + "e", tail + 6, hold=1)
                tune.play(channel, notes.format(then) + "h.", tail, at=Q // 2, hold=1)
        if turn < 2:
            tune.drums((49,), "qx", 84)
            tune.now += 5 * Q // 2
            tune.now += tune.play(8, "C3e G2e C3e G2e C3e G2e C3e G2e C3e G2e C3e G2e C3q", 118)
            tune.now += Q
    for chord, bass, size in (("A4+C5+F5", "F", "q."), ("B4+D5+G5", "G", "e"), ("C5+E5+A5", "A", "h"), ("B4+D5+G5", "G", "q"),
                              ("D5+F5+B5", "G", "q"), ("E5+G5+C6", "C", "w"), ("E5+G5+C6", "C", "w")):
        tune.play(2, chord + size, 112, hold=1)
        tune.play(7, chord + size, 104, hold=1)
        tune.play(3, chord + size, 108, up=-12, hold=1)
        tune.play(6, f"{bass}2+{bass}3" + size, 108, hold=1)
        tune.play(8, f"{bass}2" + size, 112)
        tune.drums((49,), "qx" if size == "w" else "q.", 86)
        tune.now += tune.play(5, f"{bass}1+{bass}2" + size, 108, hold=1)
    tune.now += Q


def toccata(tune):
    tune.display("BACH TOCCATA")
    tune.tempo(66)
    tune.part(2, 13, 110)                    # Pipe Org 1
    tune.part(3, 14, 100, 90)                # Pipe Org 2
    first = "A{0}t G{0}t A{0}q. Re G{0}t F{0}t E{0}t D{0}t C#{0}e D{0}q. Re"
    second = "A{0}t G{0}t A{0}q. Re E{0}e F{0}e C#{0}e D{0}q. Re"
    for text, octave in ((first, 5), (second, 4), (first, 3)):
        tune.play(2, text.format(octave), 100)
        tune.now += tune.play(3, text.format(octave - 1), 95)
    tune.play(3, "D2w D2w", 100, hold=1)     # the chord that is built up over the pedal
    for i, key in enumerate(("C#3", "E3", "G3", "Bb3", "C#4", "E4")):
        tune.play(2, key + "h", 95, at=Q // 2 + i * Q // 4, hold=1.45 - i * 0.12)
    tune.play(2, "D3+A3+D4+E4q D3+A3+D4+F#4h.", 95, at=4 * Q, hold=1)
    tune.now += 8 * Q


def fifth(tune):
    tune.display("BEETHOVEN No.5")
    tune.tempo(200)
    tune.part(2, 49, 115, 90)                # Str Sect 1
    tune.part(3, 50, 110, 40)                # Str Sect 2
    tune.part(4, 57, 105, 30)                # Contrabass
    tune.part(5, 93, 95, 100)                # Fr Horn 1
    tune.part(6, 83, 95, 70)                 # Clarinet 1
    tune.part(7, 113, 110)                   # Timpani
    for phrase in ("Re G4e G4e G4e Eb4w", "Re F4e F4e F4e D4w D4h"):
        tune.play(2, phrase, 118, hold=0.95)
        tune.play(6, phrase, 100, hold=0.95)
        tune.play(3, phrase, 112, up=-12, hold=0.95)
        tune.now += tune.play(4, phrase, 112, up=-24, hold=0.95)
    for low, answer, high, bass in (("Re G4e G4e G4e Eb4h Eb4h Eb4h", "Re Ab4e Ab4e Ab4e G4h G4h", "Re Eb5e Eb5e Eb5e C5h", "C3w C3w"),
                                    ("Re G4e G4e G4e D4h D4h D4h", "Re Ab4e Ab4e Ab4e G4h G4h", "Re F5e F5e F5e D5h", "B2w B2w")):
        tune.play(3, low, 76, hold=1)
        tune.play(3, answer, 76, at=2 * Q, hold=1)
        tune.play(2, high, 80, at=4 * Q, hold=1)
        tune.play(4, bass, 60, at=2 * Q, hold=1)
        tune.now += 8 * Q
    for turn in range(2):
        tune.play(2, "Re G5e G5e F5e Eb5h", 88 + 8 * turn, hold=0.95)
        tune.play(3, "Rh C4+Eb4+G4h", 84 + 8 * turn)
        tune.now += tune.play(4, "Rh C3h", 84 + 8 * turn)
    for channel, music in ((2, "Re G5e G5e F5e Eb5q C5q G5h."), (3, "Rh C4+Eb4q C4+Eb4q B3+D4+G4h."),
                           (5, "Rh G4q G4q G4h."), (4, "Rh C3q C3q G2h."), (7, "Rh C3q C3q G2h.")):
        length = tune.play(channel, music, 116)
    tune.now += length + Q


def elise(tune):
    tune.display("FUER ELISE")
    tune.tempo(72)
    tune.part(2, 1, 115, 50)                 # AcouPiano 1
    turn = "E5s D#5s E5s D#5s E5s B4s D5s C5s"
    right = (turn + " A4e Rs C4s E4s A4s B4e Rs E4s G#4s B4s C5e Rs E4s " + turn +
             " A4e Rs C4s E4s A4s B4e Rs E4s C5s B4s A4q")
    left = "Re Rq. A2s E3s A3s Re. E2s E3s G#3s Re. A2s E3s A3s Re. Rq. A2s E3s A3s Re. E2s E3s G#3s Re. A2s E3s A3s"
    tune.play(2, left, 58, hold=1.6)
    tune.now += tune.play(2, right, 78, hold=1.05) + Q


def serenade(tune):
    tune.display("MOZART K.525")
    tune.tempo(134)
    tune.part(2, 49, 115, 95)                # Str Sect 1
    tune.part(3, 50, 105, 35)                # Str Sect 2
    tune.part(4, 55, 105, 30)                # Cello 1
    call = "G4q Re D4e G4q Re D4e G4e D4e G4e B4e D5q Rq C5q Re A4e C5q Re A4e C5e A4e F#4e A4e D4q Rq"
    tune.play(2, call, 108, hold=0.8)
    tune.play(3, call, 100, up=-12, hold=0.8)
    tune.now += tune.play(4, call, 100, up=-24, hold=0.8)
    tune.play(2, "G4+B4+G5q", 112)
    tune.play(3, "D4+B4q", 108)
    tune.play(4, "G2+G3q", 108)
    tune.now += 2 * Q


def valkyries(tune):
    tune.display("WAGNER VALKYRIES")
    tune.tempo(140)
    tune.part(2, 91, 118, 40)                # Trombone 1
    tune.part(3, 93, 108, 90)                # Fr Horn 1
    tune.part(4, 89, 100, 50)                # Trumpet 1
    tune.part(5, 57, 110, 50)                # Contrabass
    tune.part(6, 49, 95, 100)                # Str Sect 1
    tune.part(8, 113, 110)                   # Timpani
    call = "B3e. F#3s B3e D4q. B3q. D4e. B3s D4e F#4q. D4q. F#4e. D4s F#4e A4q. A3q. D4e. A3s D4e F#4h."
    chords = [("B2", "B3 D4 F#4"), ("B2", "B3 D4 F#4"), ("D3", "A3 D4 F#4"), ("D3", "A3 D4 F#4")]
    for turn in range(2):
        tune.play(2, call, 104 + 8 * turn, hold=0.95)
        tune.play(3, call, 100 + 8 * turn, up=12 * turn, hold=0.95)
        if turn:
            tune.play(4, call, 108, up=12, hold=0.95)
            tune.drums((49,), "qx", 88)
        for bass, chord in chords:
            low, middle, high = chord.split()
            run = f"{low}s {middle}s {high}s {middle}s {high}s {middle}s "
            tune.play(6, run * 3, 78 + 12 * turn, up=12)
            tune.play(5, f"{bass}e. {bass}s {bass}e " * 3, 96 + 8 * turn, up=-12)
            tune.play(8, f"{bass}q. Rq. {bass}q.", 90 + 10 * turn)
            tune.now += 9 * Q // 2
    tune.now += Q


def joy(tune):
    tune.display("ODE TO JOY")
    tune.tempo(126)
    tune.part(2, 56, 115, 30)                # Cello 2
    tune.part(3, 49, 105, 95)                # Str Sect 1
    tune.part(4, 35, 110, 64)                # Chorale
    tune.part(5, 96, 100, 30)                # Brs Sect 1
    tune.part(6, 73, 95, 80)                 # Flute 1
    tune.part(7, 57, 105, 40)                # Contrabass
    tune.part(8, 113, 110)                   # Timpani
    first = "F#4q F#4q G4q A4q A4q G4q F#4q E4q D4q D4q E4q F#4q F#4q. E4e E4h"
    last = "F#4q F#4q G4q A4q A4q G4q F#4q E4q D4q D4q E4q F#4q E4q. D4e D4h"
    middle = "E4q E4q F#4q D4q E4q F#4e G4e F#4q D4q E4q F#4e G4e F#4q E4q D4q E4q A3h"
    basses = {first: "D3h D3h A2h A2h B2h D3h A2h A2h", last: "D3h D3h A2h A2h B2h D3h A2h D3h", middle: "A2h D3h A2h D3h A2h D3h E3h A2h"}
    chords = {first: "D4+F#4+A4h D4+F#4+A4h C#4+E4+A4h C#4+E4+A4h D4+F#4+B4h D4+F#4+A4h D4+F#4+A4h C#4+E4+A4h",
              last: "D4+F#4+A4h D4+F#4+A4h C#4+E4+A4h C#4+E4+A4h D4+F#4+B4h D4+F#4+A4h C#4+E4+A4h D4+F#4+A4h",
              middle: "C#4+E4+A4h D4+F#4+A4h C#4+E4+A4h D4+F#4+A4h C#4+E4+A4h D4+F#4+A4h E4+G#4+B4h C#4+E4+A4h"}
    tune.play(2, first, 84, up=-12, hold=0.97)              # cellos alone, as in the symphony
    tune.now += tune.play(7, basses[first], 66)
    for phrase in (last, middle, last):
        tune.play(3, phrase, 100, up=12, hold=0.97)
        tune.play(4, chords[phrase], 92, hold=0.98)
        tune.play(5, phrase, 100, hold=0.95)
        tune.play(6, phrase, 90, up=24)
        tune.play(8, basses[phrase].replace("B2", "D3").replace("E3", "A2"), 92)
        tune.drums((36,), "qxq.qxq." * 4, 92)
        tune.drums((38,), "q.qxq.qx" * 4, 80)
        tune.drums((49,), "qx", 84)
        tune.now += tune.play(7, basses[phrase], 98)
    tune.now += Q


def tell(tune):
    tune.display("WILLIAM TELL")
    tune.tempo(150)
    tune.part(2, 89, 115, 40)                # Trumpet 1
    tune.part(3, 90, 105, 90)                # Trumpet 2
    tune.part(4, 49, 105, 100)               # Str Sect 1
    tune.part(5, 57, 110, 50)                # Contrabass
    tune.part(6, 93, 95, 100)                # Fr Horn 1
    tune.part(7, 75, 90, 64)                 # Piccolo 1
    tune.part(8, 113, 110)                   # Timpani
    call = "E4s E4s E4e E4s E4s E4e E4s E4s E4e E4e E4e E4s E4s E4e E4s E4s G#4e E4s E4s G#4e B4q"
    tune.play(3, call, 100, hold=0.7)
    tune.now += tune.play(2, call, 112, hold=0.7)
    hop = "B4s B4s B4e B4s B4s B4e B4s B4s E5e F#5e G#5e "
    ride = hop + "B4s B4s B4e B4s B4s E5e G#5s G#5s F#5e D#5e B4e " + hop + "E5s G#5s B5q A5s G#5s F#5s D#5s E5e G#5e E5e"
    beats = sum(LENGTHS[word[-1]] for word in ride.split()) / Q
    bars = round(beats / 2)
    for turn in range(2):
        tune.play(4, ride, 100 + 8 * turn, hold=0.7)
        if turn:
            tune.play(2, ride, 104, hold=0.7)
            tune.play(7, ride, 94, up=12, hold=0.7)
            tune.play(8, " ".join(["E3q B2q"] * bars), 96)
            tune.drums((49,), "qx" + "q." * (bars - 1) + "qx", 84)
        harmony = ["E"] * bars
        harmony[3] = "B"
        tune.play(5, " ".join("E3e Re B2e Re" if chord == "E" else "B2e Re F#3e Re" for chord in harmony), 100)
        tune.play(6, " ".join("Re G#4+B4e Re G#4+B4e" if chord == "E" else "Re F#4+A4e Re F#4+A4e" for chord in harmony), 88)
        tune.drums((36,), "exe.exe." * bars, 90)
        tune.drums((38,), "s.s.sxsos.s.sxso" * bars, 84)
        tune.now += bars * 2 * Q
    for chord in ("e", "e", "h"):
        for channel, keys in ((2, "E5+B5"), (3, "G#4+B4"), (4, "E4+G#4+B4+E5"), (5, "E2+E3"), (6, "E4+B4"), (8, "E3")):
            tune.play(channel, keys + chord, 116)
        tune.drums((36, 49), "ex", 88)
        tune.now += Q if chord == "e" else 3 * Q


def main(path):
    tune = Tune()
    for channel in range(2, 10):             # as loud as at power-on, whatever came before
        tune.send(0, 0xb0 | channel - 1, 7, 100)
    tune.send(0, 0xb9, 7, 75)
    tune.now = Q
    for piece in (zarathustra, toccata, fifth, elise, serenade, valkyries, joy, tell):
        start = tune.now
        piece(tune)
        tune.now += Q
        print(f"{piece.__name__}: beats {start / Q:.0f} to {tune.now / Q:.0f}")
    tune.write(path)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
