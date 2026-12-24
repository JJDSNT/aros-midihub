# Playing MIDI files: MIDIHubPlay

`MIDIHubPlay` reads a Standard MIDI File and sends it to a CAMD input of your choice. It makes no sound itself and changes
nothing in the music.

```text
MIDIHUB:C/MIDIHubPlay LIST
MIDIHUB:C/MIDIHubPlay Music:song.mid "MIDIHub Synth"
MIDIHUB:C/MIDIHubPlay Music:mt32song.mid "MIDIHub MT-32 In"
```

- `LIST` shows every input that something receives on: the synthesizer, the MT-32 converter, the outputs of MIDI drivers, and other programs.
- Use `MIDIHub Synth` for General MIDI files. Use `MIDIHub MT-32 In` for files made for the Roland MT-32, with
  [`MIDIHubMT32`](mt32-gm-converter.md#use) running and `MIDIHub MT-32 Out` routed to the synthesizer. Nothing recognizes
  the kind of file: the choice is yours. For a real MT-32, choose the output of the driver it is connected to.
- Ctrl-C stops. At the end, or when stopped, notes are released on all channels. A destination that nothing receives on is an error.
- Files of format 0 and 1 are played, with tempo changes, SMPTE time and SysEx. Format 2 (separate songs in one file) is refused.
- Each message is sent at its own time from the start of the file, so delays do not add up. The time a SysEx takes on a real MIDI
  cable is not counted; files for old modules usually leave room for it themselves.

`src/smf.c` reads the file and knows nothing of AROS; `ports/aros/midi_play.c` keeps the time and sends.

## Listening test

`make play-mt32-aros` opens Linux-hosted AROS and plays [`tools/mt32-classics.py`](../tools/mt32-classics.py)'s medley through
the converter: *Also sprach Zarathustra*, Bach's Toccata in D minor, Beethoven's Fifth, *Für Elise*, *Eine kleine Nachtmusik*,
*Ride of the Valkyries*, *Ode to Joy* and *William Tell*. The works are in the public domain and the arrangements are this
project's. They use the MT-32's instrument numbers, channels and panning, so that without the converter they sound wrong.
Run `make test-mt32-aros` once before: it builds the services.

Any other file: `tools/midi-play-hosted.sh FILE.mid`, or with `--direct` for General MIDI files. Keep music that you may not
distribute outside this repository.

## Tests

- `make test-smf`: the reader, on the build machine, also with sanitizers and 200,000 damaged files.
- `make play-mt32-aros PLAY_FLAGS=--silent`: the whole way inside AROS without sound; fails unless the file is sent to its end.
- `make play-m68k`: compiles the program for m68k; it was not run there.
