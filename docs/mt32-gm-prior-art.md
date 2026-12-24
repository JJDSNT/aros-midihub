# MT-32 to General MIDI: survey of existing software

> **Whoever implements the [converter](mt32-gm-converter.md) must not read this file, nor the
> sources it names.** It exists to show that the idea works and to record what was examined. See
> [Clean implementation](mt32-gm-converter.md#clean-implementation).

Surveyed on 2026-12-24 by reading source code. No code, pseudocode or table entry is reproduced here.

| | Revision | Licence | Seen |
| --- | --- | --- | --- |
| [Copperline](https://github.com/LinuxJedi/Copperline), the emulator | `7f0c73d826` | GPL 3 | `src/csynth/mod.rs`, `docs/guide/coppersynth.md` |
| [Coppersynth](https://github.com/CopperlineHQ/Coppersynth), its synthesizer, a separate repository | `55140eda41` | States MIT, see below | `src/mt32/translator.rs`, `src/mt32/tables.rs`, `tests/translator.rs`, part of `src/engine.rs` |
| [ScummVM](https://github.com/scummvm/scummvm) | `38b68a118d` | GPL 3 or later | File and function names, and parts of `engines/sky`, `engines/lure` and `engines/queen` |

**Coppersynth's MIT label does not make its tables safe for us.** The header of `tables.rs`
says that they were assembled by comparing ScummVM's table, WildMIDI's, and data recovered from
Sierra's games, and that ScummVM's choice stands where nothing else decides. The README calls the
result independent. Whether it is, is not ours to decide, so it is treated like the GPL sources.

## What Coppersynth shows

It proves the main point: **the serial MIDI stream alone is enough** for a useful result. It never
sees the game's files. The emulator's side only passes bytes on (`src/csynth/mod.rs`).

| Question | Observed | Where |
| --- | --- | --- |
| Telling MT-32 from GM | Modes off, on and automatic. Automatic starts as GM, changes at the first valid-looking Roland message addressed to the MT-32's model number, and returns at a GM or GS reset. Music that sends no such message before it plays is taken for GM | `Mt32Translator::on_sysex`, `on_activated`, `leave_mt32` |
| SysEx | Model of the parts of the memory that matter: patches, names of timbres, rhythm assignment, channel of each part, live settings of a part, master volume, display text. Messages with a wrong checksum are dropped whole | `on_sysex`, `apply_write` |
| Custom timbres | **Only the ten-letter name is used**, never the sound's parameters. It is looked up among known names, then compared with factory names, then with words for kinds of sound effect. If all fail, a plainly synthetic instrument is used | `resolve_patch`; `match_custom_name` in `tables.rs` |
| Drums | Follows the channel assigned to the rhythm part and ignores program changes there. Keys pass within the range that both standards share, and others are silent. A bank with a CM-64 drum kit widens it | `rhythm_key`, `kit_key`; `Engine` |
| Banks and programs | A program number goes through the patch memory, so a program that the game has pointed elsewhere is followed. MT-32 has no banks | `on_program`, `resolve_patch` |
| Tuning and controllers | Key shift is applied to notes, and each note-off goes to the key that was started. Bender range is set as on the MT-32. Panning is reversed. Fine tuning of a patch is not applied | `on_note`, `ensure_bend_range`, `on_message` |

**What it does not reproduce**, from the code: the sound of any custom timbre, custom drum sounds,
fine tuning, the reverb settings, partial reserve, output level and pan of single drum keys,
and timbres written straight into a part's working memory. A timbre with an unhelpful name gets
the wrong instrument. The documentation states no limits.

**What it was tried with.** The code names one capture from a real game, the introduction of
**King's Quest V**, which exposed a fault with drum kits (`tests/translator.rs`,
`rhythm_channel_program_changes_are_consumed`). Its tables use data from three other Sierra games,
which is not the same as having been tried with them. No list of tested games was found in the
code, the documentation or the [release notes](https://copperline.dev/news/copperline-0-17-0.html).

**Test material.** `tests/translator.rs` builds small messages in code. There are no captures, games or
MT-32 fixtures. The two songs in `demo/` are demonstrations, one in the public domain and one of unknown
authorship. Copperline can write the bytes received to a file, and Coppersynth can replay them
(`src/bin/replay-mt32.rs`): a sound way of testing, with recordings one may distribute.

## ScummVM beside it

| | Coppersynth | ScummVM |
| --- | --- | --- |
| Input | The MIDI stream | The game's own files and engine; MIDI is produced inside |
| MT-32 or GM | Detected in the stream | Known from the game and the user's settings |
| Factory instruments | Fixed table | Fixed table: `mapMT32InstrumentToGM` in `audio/mt32gm.cpp` |
| Custom timbres | By name, from SysEx | Only for Sierra's SCI games, by name, from the game's patch file: `lookupGmInstrument`, `lookupGmRhythmKey`, `mapMt32ToGm` in `engines/sci/sound/drivers/midi.cpp` |
| GM data supplied by the game | Cannot be seen | Used where it exists: `readMt32GmPatch`, same file |
| Real MT-32 | Another output device | Sends the game's own SysEx: for example `sendMt32SysEx`, same file; `processPatchSysEx` in `engines/sky/music/mt32music.cpp` |

ScummVM knows more, so it can do better with SCI games. For any other source, only the
first approach is possible.

## Conclusions

1. A converter that sees only MIDI is feasible.
2. The quality depends on the names table and on good reports about names that are not in it.
3. Automatic detection is a convenience with a gap at the start. A route chosen by the user has none.
4. Nothing found can be reused as test data. [Our own](mt32-gm-converter.md#test-material) is needed.
