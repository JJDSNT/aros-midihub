# Optional MT-32 to General MIDI converter

**Status:** works inside AROS as the service `MIDIHubMT32`, in tests of our own on hosted x86_64 (MT0-MT3 and the
core of MT4). MT0 still [awaits the owner's review](mt32-gm-specification.md). Not done: a run on a big-endian machine, a
program that loads its own sounds as a listening test, a place in Preferences, MT5 and MT6. **Nobody has listened to the
result.** Optional: no existing milestone depends on it.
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

The converter is a CAMD service with a receiver and a sender. It is used only where the user routes a source through it.
The direct route stays available, so a real MT-32 receives the original messages.

It has no dependency on Rigel, m68kemu or JST. An emulated Amiga is one possible source.

## Use

```text
source ----> MIDIHub MT-32 In   [MIDIHubMT32]   MIDIHub MT-32 Out ----> MIDIHub Synth
source ----> MIDIHub Synth                                              (direct, as before)
```

Start it, and stop it with `STOP` or Ctrl-C:

```text
Run >T:MIDIHubMT32.log <NIL: MIDIHUB:C/MIDIHubMT32
MIDIHUB:C/MIDIHubMT32 STATUS
MIDIHUB:C/MIDIHubMT32 RESEND
MIDIHUB:C/MIDIHubMT32 STOP
```

- **Routes** are made on the Routing page of Preferences, or in `ENV:MidiHub/Routes` (fields separated by tabs) followed by
  `MIDIHubRouter RELOAD`. For a keyboard or a network source two are needed; a program that can choose its CAMD output sends to
  `MIDIHub MT-32 In` itself, and needs only the second:

  ```text
  route	1	1	applemidi.in.0	MIDIHub MT-32 In
  route	1	1	MIDIHub MT-32 Out	MIDIHub Synth
  ```

  Remove a direct route from the same source to the synthesizer, or both will play.
- **To leave it out**, route the source to `MIDIHub Synth` again. Nothing else changes.
- `STATUS` says whether both sides are connected, what was received, sent, ignored and lost, and lists every sound that was
  substituted and by what. The same list is printed when the service ends.
- `RESEND` sends instruments, volumes and the rest of the state again. It is needed only when a synthesizer was started
  *behind* the router after the music had begun: a receiver that joins `MIDIHub MT-32 Out` itself gets it without asking.
- Options at the start: `--bender-range 0-24` (semitones until a program sets it) and `--instrument 1-128` (for unknown sounds).
- A MIDI file made for the MT-32 is played with [`MIDIHubPlay`](midi-play.md) to `MIDIHub MT-32 In`.
- Start it before the program that plays: SysEx sent earlier is not seen.

## How it fits into MIDIHub

**A separate CAMD service, connected by ordinary routes.** This is what the project's own decisions ask for:
[midihub-architecture.md](midihub-architecture.md#routing-model) leaves transformations to specialized CAMD applications, and
[camd-integration.md](camd-integration.md) keeps client nodes for programs like the synthesizer. It needed no change to
router, synthesizer or route file.

| Rejected | Why |
| --- | --- |
| A processor inside `MIDIHubRouter` | The [pipeline](midi-filters.md) is a future design with open gates; route file, router and Preferences would change for one processor. The core can move there later: it has no input, output or timer of its own |
| A mode of `MIDIHubSynth` | Only that synthesizer would profit, not a GM module on USB or a network. It would mix responsibilities 3 and 4 |
| A driver in `DEVS:Midi` | Drivers are for transports. CAMD loads each one, so it would not be optional |
| Its own setting for the destination | The router already keeps routes and waits for endpoints; there would be two places to look |

| Convention | Taken from | Here |
| --- | --- | --- |
| Clusters, node | `MIDIHub Synth` | `MIDIHub MT-32 In`, `MIDIHub MT-32 Out`, node `MIDIHub MT-32` |
| Public port, one instance | `MIDIHub.Router`, `MIDIHub.Synth` | `MIDIHub.MT32`; a second start is refused, with result 20 |
| Control | The router's message and `STATUS`, `STOP`; the synthesizer's Ctrl-C to the port's task | Both |
| Options | The synthesizer's `--name value` | The same. No file in `ENV:` yet |
| Queues | The router: 1024 messages, 65536 bytes of SysEx | The same. The MT-32's whole memory is about 20000 bytes |
| Priority and stack | Neither service sets one | The same; its 33 KB of state are allocated, not on the stack |
| Installation | `MIDIHUB:C`, MetaMake target of its own | `contrib-aros-midihub-mt32`. Nothing starts it |

### What the service does beside the core

- **Order and delay.** Each message is converted and sent before the next is read. There is no timer. Nothing is printed while music
  plays, since a console can stop whoever writes to it: substitutions are kept for `STATUS`.
- **SysEx** of up to 256 data bytes is read whole. Longer ones, which an MT-32 cannot take, foreign and damaged ones are counted as
  ignored. If CAMD had no room for one, it is counted as lost.
- **Overflow.** CAMD gives a node nothing more after its message queue was full, until the node reads its error. SysEx that arrives
  meanwhile stays behind and would be mistaken for the next one. The service reads the error, renews its queues, ends all notes, because
  note offs may be missing, and reports it. A lost setup cannot be recovered: start the program again.
- **Clock, start, stop, song position:** not received, as an MT-32 does not know them.
- **Active Sensing is dropped too**, although an MT-32 knows it. Forwarding it would be wrong: the synthesizer would expect it in
  time, also while a long SysEx is converted to nothing. Watching it needs a timer. The result: if a cable is pulled while
  a note sounds, it goes on, as on the direct route to `MIDIHub Synth`; `STOP` ends it.
- **End.** Input is closed first; then held notes get note offs, and controllers go back.

### Limits, and the next steps for Preferences

- **Loop:** the router refuses circular routes, but does not know that `In` leads to `Out`. A route from `MIDIHub MT-32 Out` back to
  `MIDIHub MT-32 In` is accepted and repeats notes without end. `MIDIHubMT32 STOP` ends it. The check in `src/routes.c` could learn this.
- **`MIDIHubSynth` and `MIDIHubRouter` do not read CAMD's error.** After an overflow of their own (254 and 1022 waiting messages) they receive
  nothing until they are started again. Seen with the synthesizer in AROS on 2026-12-24: of 1000 notes at once it took 254, and none of
  7 later ones. For the router this follows from its source, and was not tried. It also happens without the converter, which sends up to 143 messages at once, at a
  reset. The correction belongs in those services: a call of `GetMidiErr()` when the queue is empty, and new queues, as here.
- **Preferences** can already route to and from it, and shows both ends as `Software`. To start, stop and see it there, the box for the synthesizer is the
  model: installed, running, **Start**, **Stop**, **Start at boot** (`ENVARC:MidiHub/MT32AtBoot`, off unless `1`, with its lines in `Package-Startup` before the
  router's), and the list of substitutions from `ports/aros/mt32_control.h`. This was left out here because Preferences needs CAMD 42, which the
  current central SDK does not have, so that it could not have been compiled, let alone tried.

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
| MT3 | CAMD service: explicit route, complete SysEx reception, all notes off at the end | Runs inside AROS between two CAMD clients, and closes cleanly while notes are held |
| MT4 | Method 2 with a names table; unmapped timbres reported | One program that loads its own sounds plays, with a list of what was not mapped |
| MT5 | Optional profiles in a text file | A mapping can be corrected without compiling |
| MT6 | Later, optional: [General MIDI 2 output](#general-midi-2-output-mt6), chosen by the user | See there |

### General MIDI 2 output (MT6)

Asked for by the project owner on 2026-12-24; not started. General MIDI Level 1 stays the default.

- **Benefit:** GM2 offers more sounds: variation banks and more drum sets. They may give better choices where GM1 has no good one,
  the entries graded `POOR` and some graded `NEAR`. It does not solve sounds that a program loads itself.
- **It depends on the receiver.** To be verified first: what `MIDIHub Synth` does with bank select, and which variations GeneralUser GS holds.
  A receiver that knows only GM1 may ignore the bank, so each GM2 choice needs a GM1 instrument that is acceptable without it.
- **Structure:** service, routes and the copy of the MT-32's memory stay as they are. The tables gain a second choice, and the output a bank select.
- **Source:** the MIDI Association's General MIDI 2 specification, under the same [policy](#clean-implementation) and recorded in the provenance record. It has not been
  read yet; what is said here about GM2 is to be confirmed in it.
- **Not the same as MIDI 2.0.** That protocol brings almost nothing here, since the MT-32 only sends MIDI 1.0.

Done when: the two checks of the receiver are recorded; the user can choose GM2, and without that choice the output is the same, byte by byte, as before; every
GM2 entry has its reason, author and date; tests cover both outputs; and somebody has compared both by listening, with a receiver that has the variations.

### Open problems

Found in the tests in AROS on 2026-12-24, described under [Limits](#limits-and-the-next-steps-for-preferences). Neither is corrected.

1. `MIDIHubSynth` receives nothing more after an overflow of its queue, until it is started again; by its source, `MIDIHubRouter` too. To be corrected in those services.
2. A route from `MIDIHub MT-32 Out` back to `MIDIHub MT-32 In` is accepted and repeats notes without end.

Questions about the MT-32 itself are in the [specification](mt32-gm-specification.md#9-open-points).

### Tests

- `make test-mt32`: the core, on the build machine, also with sanitizers.
- `make test-mt32-aros`: the service inside hosted AROS, in an overlay on the central SDK's system. The first boot has two CAMD clients of the test
  around the converter: every output is compared byte by byte, with the MT-32's whole memory sent at once, bursts, an overflow, late receivers, repeated starts, and what is
  left behind. The second plays from a source through the router, the converter and the router into the real `MIDIHub Synth`, which must count exactly the
  expected messages. There is no sound. It needs the submodules `third_party/TinySoundFont` and `soundfonts/GeneralUser-GS`.
- `make play-mt32-aros`: a listening test. AROS plays eight well-known openings, written for the MT-32's instruments, through the
  converter to `MIDIHub Synth` ([how](midi-play.md#listening-test)). It judges nothing: somebody has to listen.
- `make mt32-m68k`: compiles the service for m68k; it was not run there.
- Not tried: too little memory, and the MetaMake target in a full AROS build (its expansion was checked).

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
| Our own messages and tunes | Whatever a test needs | MIT | [`tools/mt32-classics.py`](../tools/mt32-classics.py): works in the public domain, arranged here; factory timbres only |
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
