# Optional MT-32 to General MIDI converter

**Status:** MT0 is written and [awaits the owner's review](mt32-gm-specification.md). The core of
MT1, MT2 and MT4 is written and passes its tests on a little-endian host: `make test-mt32`. Still missing: a run on a
big-endian host (MT1), a program that loads its own sounds (MT4), and all of MT3 and MT5, so it cannot be used
in AROS yet. **Nobody has listened to the result.** Optional: no existing milestone depends on it.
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

These addresses were first noted from other software. They have been taken again from Roland's manual, with the
contents of each area: see the [specification](mt32-gm-specification.md#4-sysex-and-the-memory), which counts, not this table. A custom timbre is mapped by its name, from a table of
our own.

Also to convert, each to be confirmed in the manual or on a device: direction of panning, bender
range, channel assignment, drum keys, key shift, fine tuning, and master volume.

**When it applies.** The user routes a source through the converter, which then treats
everything as MT-32 music. Recognising it from the stream may be added as an option. It cannot be complete:
music may start before anything identifies it.

## Limits of a converter that sees only MIDI

- It must have received all SysEx since the program started; otherwise only method 1 is left.
- It does not know which program is playing. Titles may need a profile that the user selects.
- Data for GM in a game's own files is not in the stream.
- An unknown timbre has no certain equivalent. It must be reported, with a stated default.
  Many sound effects have none at all.
- Other programs may change timbres while music plays.

## Steps

The [specification](mt32-gm-specification.md) and its [provenance record](mt32-gm-provenance.md) are the result of MT0.

| | Step | Done when |
| --- | --- | --- |
| MT0 | Specification and its provenance record, by somebody who has not seen other converters | Every statement has a permitted source; reviewed by the owner |
| MT1 | Copy of the MT-32's memory from SysEx, in portable C without AROS calls | Byte-vector tests pass on little- and big-endian hosts; a wrong checksum, length or address changes nothing |
| MT2 | Method 1, with panning, bender range and drum keys | Recorded input gives the expected output messages, in order and without added delay |
| MT3 | CAMD program: explicit route, complete SysEx reception, all notes off at the end | Runs inside AROS between two CAMD clients, and closes cleanly while notes are held |
| MT4 | Method 2 with a names table; unmapped timbres reported | One program that loads its own sounds plays, with a list of what was not mapped |
| MT5 | Optional profiles in a text file | A mapping can be corrected without compiling |

MT1 and MT2 need only MT0. MT3 needs the native test of `MIDIHubSynth` in
[the README's milestones](../README.md#next-milestones). Large SysEx messages must fit CAMD's
receive buffers: the MT-32 uses up to 256 data bytes in one.

## Clean implementation

MIDIHub is under the MIT licence. Software that already does this conversion is under the GPL, or has
tables that draw on GPL software. It shows that the task is feasible, and **is not a basis for
our work**. This policy was set by the project owner on 2026-12-24:

1. **Specification first**, in a file of its own, from these sources only: Roland's manuals for the MT-32
   and compatible modules, the MIDI and General MIDI specifications, and the behaviour of
   devices that we observe ourselves. Each statement names its source.
2. **Nothing is taken from other converters**: no code, translation into another language, pseudocode
   made from their code, or table. That includes Copperline, Coppersynth, ScummVM and WildMIDI, whatever licence
   a file states.
3. **Tables of our own.** Each entry is chosen from the manual's list of sounds, the GM list, and
   listening. It is recorded with the reason, who chose it and when. Agreement with another table is not
   sought or checked by whoever makes ours.
4. **A separate implementer**, person or agent, who has not seen the sources of those converters
   and works from the specification only. Their starting material is recorded.
   Whoever made the [survey](mt32-gm-prior-art.md) is excluded from the specification, the tables and the
   code. **The implementer must not open the survey.**
5. **Tests of our own**, with MIDI and SysEx messages written for them from the specification.
6. **Provenance record** kept beside the code: sources with edition and page, table origins, test
   material with its licence, and who had access to what.

If the implementer meets another converter's code by accident, that is recorded and somebody else
continues with the part concerned.

## Test material

Written tests come first. Music from games shows whether the result is any good, and is
never copied into the converter. Terms were read in the packages themselves on 2026-12-24:

| Material | For the MT-32 | Terms | Reservations |
| --- | --- | --- | --- |
| Our own messages and tunes | Whatever a test needs | MIT | To be written |
| **[Betrayed Alliance, Book 1](https://github.com/Slattstudio/BetrayedAllianceBook1)** 1.3.3.1, a new game for Sierra's SCI0 | 48 of 49 sounds have parts for it; loads 64 timbres of its own | MIT with a clause on the author's name (`Docs/LICENSE.TXT`); source included | The package also holds Sierra's interpreter and drivers (`SCIV.EXE`, `*.DRV`), which its author cannot license: leave them out. Ask whether the timbres are all original |
| Lure of the Temptress | Loads timbres, patches and drums | Free to distribute with its licence; no fee for the game; changes must be marked | Not open source. Engine: ScummVM, GPL |
| Beneath a Steel Sky | Loads patches | As above | As above |
| Flight of the Amazon Queen | Has music for it | As above | As above |

A recording of the MIDI that Betrayed Alliance sends is the best candidate for a distributable test with
custom timbres. Recording it with a GPL program is not a problem: the output is the game's music, not
the program's code.

Playing with the MT-32's real sounds is a different task. It needs an emulator such as Munt
(LGPL) and ROM images from the user's own module, and is not planned here. The direct route keeps that
possible: sources send unchanged messages, for a GM synthesizer or for a real or emulated MT-32. See
[soundfonts.md](soundfonts.md).
