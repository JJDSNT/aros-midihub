# Optional MT-32 to General MIDI converter

**Status:** planned, not started. Optional: no existing milestone depends on it.
Requested by the project owner on 2026-12-24.

Music written for the Roland MT-32 plays with wrong instruments on a General MIDI (GM)
SoundFont. A converter between the source and `MIDIHub Synth` can make it recognisable. It is
an approximation: it chooses similar GM instruments and does not imitate the MT-32.

## Four separate responsibilities

| | Responsibility | Component | Must not |
| --- | --- | --- | --- |
| 1 | Transport | Any MIDI source: USB, network, a player, an emulated serial port | Change messages |
| 2 | Routing | `MIDIHubRouter` and CAMD links | Know about instruments |
| 3 | **Conversion** | This converter | Produce sound, or know which source or program it serves |
| 4 | Synthesis | `MIDIHub Synth`, or a MIDI device | Know about the MT-32 |

The converter is an ordinary CAMD program with a receiver, such as `MIDIHub MT-32 In`,
and a sender. It is used only where the user routes a source through it. The direct
route stays available, so a real MT-32 receives the original messages. This keeps the
[current router](router-processing-future.md) free of transformations; if a processing
pipeline is built later, the converter's core can move there.

It has no dependency on Rigel, m68kemu or JST. An emulated Amiga is one possible source.

## Two methods

1. **Factory instruments.** A fixed table from the MT-32's 128 instruments and its drum keys to GM.
   Enough for programs that do not load sounds of their own.
2. **Instruments loaded by the program.** Sierra's games, among others, load patches, timbres and
   a rhythm set by SysEx. The converter keeps a copy of that memory:

| Address | Contents | Used for |
| --- | --- | --- |
| `03 01 10` | Rhythm setup | Sound, level and pan of each drum key |
| `05 00 00` | Patch memory | Timbre, key shift and bender range of each program number |
| `08 00 00` | Timbre memory | Names (ten letters) and parameters of custom timbres |
| `10 00 00` | System area | Reverb, channel assignment, master volume |

The addresses were seen in ScummVM's behaviour and must be confirmed in Roland's manual.
A custom timbre is mapped by its name, from a table of our own.

Also to convert: reversed panning, a bender range of 12 semitones instead of 2, channel
assignment, drum keys, key shift, and master volume.

## Limits of a converter that sees only MIDI

- It must have received all SysEx since the program started; otherwise only method 1 is left.
- It does not know which program is playing. Titles may need a profile that the user selects.
- ScummVM also reads the game's files, including GM data where a game has any. That is
  not in the stream.
- An unknown timbre has no certain equivalent. It must be reported, with a stated default.
  Many sound effects have none at all.
- Other programs may change timbres while music plays.

## Steps

| | Step | Done when |
| --- | --- | --- |
| MT1 | Copy of the MT-32's memory from SysEx, in portable C without AROS calls | Byte-vector tests pass on little- and big-endian hosts; a wrong checksum, length or address changes nothing |
| MT2 | Method 1, with panning, bender range and drum keys | Recorded input gives the expected output messages, in order and without added delay |
| MT3 | CAMD program: explicit route, complete SysEx reception, all notes off at the end | Runs inside AROS between two CAMD clients, and closes cleanly while notes are held |
| MT4 | Method 2 with a names table; unmapped timbres reported | One program that loads its own sounds plays, with a list of what was not mapped |
| MT5 | Optional profiles in a text file | A mapping can be corrected without compiling |

MT1 and MT2 need nothing else. MT3 needs the native test of `MIDIHubSynth` in
[the README's milestones](../README.md#next-milestones). Large SysEx messages must fit CAMD's
receive buffers: the MT-32 uses up to 256 data bytes in one.

## Own implementation

ScummVM ([generic driver](https://doxygen.scummvm.org/d6/d1d/class_midi_driver___m_t32_g_m.html),
[Sierra driver](https://github.com/scummvm/scummvm/blob/master/engines/sci/sound/drivers/midi.cpp))
showed what is possible. It is licensed under GPL 3 or later, and MIDIHub under MIT:

- No code or table is copied, translated or loaded from it. Its choice of an instrument for
  each name is part of its authors' work.
- Formats and addresses come from Roland's documentation.
- The mapping tables are made by listening and from the documentation, by someone who does not
  work from ScummVM's tables. Their origin is recorded with them.

Playing with the MT-32's real sounds is a different task. It needs an emulator such as Munt
(LGPL) and ROM images from the user's own module, and is not planned here. See
[soundfonts.md](soundfonts.md).
