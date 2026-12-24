# MT-32 to General MIDI: functional specification

**Status: awaiting the owner's review.** Written on 2026-12-24 by the separate implementing agent, from the
permitted sources only. Where they came from and who had access to them:
[provenance record](mt32-gm-provenance.md). Plan and policy: [mt32-gm-converter.md](mt32-gm-converter.md).

Each statement about a device names its source. A **decision** is ours, not a fact about the device.
**Unconfirmed** means that no permitted source settles it: it needs a device, or the owner. The list is in
[section 9](#9-open-points).

| Tag | Source |
| --- | --- |
| M | Roland, *MT-32 Owner's Manual*, © 1987; page numbers of the manual's body |
| MI | *MT-32 MIDI Implementation*, version 2.00, bound in the same file, with its own page numbers |
| MS | *MT-32 Sound List*, bound in the same file, not numbered |
| CM | Roland, *CM-32L Owner's Manual*, © 1989; its MIDI implementation is version 1.00, 18 April 1989 |
| D | Roland, *D-110 Owner's Manual* |
| SC | Roland, *SC-55 Owner's Manual*; its MIDI implementation is version 1.00, 24 January 1991 |
| GM | MIDI Manufacturers Association, *General MIDI System Level 1*, MMA0007 / RP003, 1991, 1994 |
| M1 | MIDI Manufacturers Association, *MIDI 1.0 Detailed Specification*, document version 4.2.1, edition 96.1; page numbers as printed |

The CM-32L is a compatible module with the same model number for SysEx (CM p.25). It is used where it is more
explicit than the MT-32's manual; where the two disagree, the MT-32's manual applies and the difference is noted.
Numbers followed by H, and all addresses, are hexadecimal. Addresses have three bytes of seven bits (MI p.9).

## 1. Parts and channels

- Eight parts and a rhythm part (M p.6). At power-on, parts 1-8 receive on channels 2-9 and the rhythm part on
  channel 10 (M p.12, p.28). A second arrangement puts parts 1-8 on channels 1-8 (M p.12).
- Each part's channel can be set by SysEx: 0-15 for channels 1-16, 16 for off (MI p.12).
- Messages on channels that are not assigned are ignored. The manual states it for the rhythm part (MI p.7);
  for parts 1-8 it follows from the chart, which lists only the assigned channels (MI, chart).
- When a part's channel changes, *Reset All Controllers* and *All Notes Off* are carried out for it (CM p.29).
- GM has percussion on channel 10, always (GM p.2).

**Decision.** The output channel belongs to the part and never changes: parts 1-8 play on channels 2-9 and
the rhythm part on 10, whatever the input channels are. Two parts on one input channel therefore stay two GM
channels. With power-on settings, channel numbers are unchanged.

### Power-on state

| Part | Sound | Pan | Source |
| --- | --- | --- | --- |
| 1 | Slap Bass 1 | centre | M p.28 |
| 2 | Str Sect 1 | centre | M p.28 |
| 3 | Brs Sect 1 | centre | M p.28 |
| 4 | Sax 1 | centre | M p.28 |
| 5 | Ice Rain | 4 steps right | M p.28 |
| 6 | Elec Piano 1 | 4 steps left | M p.28; CM p.17 has 7 steps left |
| 7 | Bottle Blow | 7 steps right | M p.28 |
| 8 | Orche Hit | 7 steps left | M p.28 |

- Volume 100 (of 127) and expression 127 for every part (CM p.17). SC p.31, which gives "the power on settings of
  the MT-32", also has volume 100, and key shift 0.
- Fine tuning, bender range, master volume, reverb and the levels of the rhythm keys at power-on: **unconfirmed**.

## 2. Messages for parts 1-8

| Message | Behaviour of the MT-32 | Source |
| --- | --- | --- |
| Note off, or note on with velocity 0 | Velocity ignored. A sound with envelope mode "No sustain" ignores it | MI p.6 |
| Note on | Keys outside 12-108 are moved by octaves to the nearest one inside | MI p.6 |
| Control 1 modulation, 11 expression, 64 hold | Received; hold is on from 64 | MI p.6 |
| Control 7 volume | Volume of the part, under master volume and expression | MI p.6 |
| Control 10 pan | **127 left, 63 centre, 0 right** | MI p.6 |
| Controls 100, 101, 6 | Only parameter 0, bender range, 0-24 semitones | MI p.6 |
| Control 121 | Modulation 0, expression 127, hold off, bender centred | MI p.6 |
| Controls 123-127 | All of them mean only All Notes Off | MI p.7 |
| Program change | Selects one of 128 *patches*, with all its settings | MI p.7, M p.23 |
| Pitch bend | Received | MI p.7 |
| Other controls, key and channel pressure | Not recognised | MI, chart |
| Song position, song select, tune request, clock, start, stop, reset | Not recognised | MI, chart |
| Active sensing | Received: silence for more than 300 ms turns notes off | MI p.7 |

- Pan has 15 positions. From left to right they are the control values 119-127, 111-118, 102-110, 94-101, 85-93,
  77-84, 68-76, **60-67 (centre)**, 51-59, 43-50, 34-42, 26-33, 17-25, 9-16, 0-8 (CM p.15).
- GM-side pan runs the other way: 0 left, 64 centre, 127 right (M1 p.13; SC p.74). Roland itself notes that the two are opposite (SC p.32).
- Bender range in GM is ±2 semitones until it is changed (GM p.3). It is changed with controls 101 = 0, 100 = 0,
  then 6 = semitones; fine tuning is parameter 1, 14 bits, 8192 in the centre and ±100 cents (M1 p.18). Both numbers should be sent each time (M1 p.17).
- A receiver need not know All Notes Off, and individual note offs should come first (M1 p.24).

**Decisions.**

1. Pan is reduced to the device's 15 positions, 0 (right) to 14 (left), and sent as `64 - 9 * (position - 7)`: 127, ... 64, ... 1.
2. Volume is kept in the device's unit, 0-100 (section 4), and sent as 0-127 multiplied by master volume / 100.
   That the scale is linear is **unconfirmed**; volume 100 of 127 gives 79 of 100, and the manual's pictures show 80 (M p.19).
3. The three controls of the bender range are not forwarded one by one; each new value is sent as a complete sequence.
4. Control 121 is sent as the four messages that it stands for, so that it cannot reset more in the
   synthesizer than it does in the MT-32. Controls 123-127 are sent as a note off for each note that the part holds, and then 123.
5. Key shift is added after the key has been moved into 12-108, and a result outside 0-127 is moved by octaves. The order is **unconfirmed**.
6. A note off uses the key that its note on had in the output, also when the settings have changed in between.
7. What the MT-32 does not recognise is dropped, as are messages on channels without a part. Active
   Sensing needs a clock, which the core does not have. The service drops it too, for [reasons of its own](mt32-gm-converter.md#what-the-service-does-beside-the-core).

## 3. Messages for the rhythm part

- Keys 24-87 are recognised, others ignored (MI p.7). (On the CM-32L 24-108, CM p.24.)
- Each key has a setup: sound, level, pan and reverb (MI p.12, M p.26). The sounds and keys at power-on are in
  M p.13; our table repeats them: 30 sounds on 34 keys. The other keys have no sound.
- These sounds ignore note off (CM p.13).
- The same controls are recognised as for the other parts, except pan (MI p.7-8). Pan and program change are ignored (CM p.15, p.14).
- Key 44 is an **open** hi-hat, "Open Hi Hat 2" (M p.13). In GM, 44 is the pedal hi-hat (GM p.6).
- GM level 1 has no message for the pan of one drum key. That setting is lost.

**Decision.** The level of a key scales the velocity (level / 100), but only after a program has written it, because the power-on levels
are unconfirmed. Level 0 is silence.

## 4. SysEx and the memory

### Message

`F0 41 dev 16 12 aa bb cc data... sum F7` (data set, DT1; MI p.8)

- 41 is Roland, 16 the MT-32 (MI p.8).
- `dev` is the unit number less 1, for most addresses. For the area at 02 00 00 it is a channel less 1 (MI p.8-9). Unit
  numbers are 1-32 (M p.15). Roland's examples use 17, sent as 10H (MI p.11-13), and it is the only one the CM-32L has (CM p.25).
- `sum` makes the low seven bits of the sum of address, data and `sum` zero (MI p.3; that "size" there means the data in a DT1 follows
  from the examples in MI p.13 and CM p.29).
- Roland limits a DT1 to 256 bytes, and longer data are sent in parts (MI p.3). **Decision:** at most 256 *data* bytes. Whether the limit counts
  the frame is **unconfirmed**.
- The address and size must cover memory where data exist (MI p.9). Every byte has an address of its own, and data follow in address order (MI p.3).
- The device also knows a handshake, 40H-4FH (MI p.10). It needs answers, which a one-way converter cannot give. **Decision:** not supported.
- Misprint: the example in MI p.12 ends in 66, but its sum is 52. CM p.29 has the same example with 52.

**Decision.** A message with any fault (frame, unit, command, length, sum, a data byte above 7FH, address, or an end
beyond the area) changes nothing at all. The reason is returned.

### Areas (MI p.9)

| Address | Contents | Bytes |
| --- | --- | --- |
| 02 00 00 | Timbre in use, for the part or parts on channel `dev` | 246 |
| 03 00 00 | Patch in use, parts 1-8, then the rhythm part (03 01 00) | 9 × 16 |
| 03 01 10 | Rhythm setup, keys 24-87. Follows the patches in use without a gap | 64 × 4 |
| 04 00 00 | Timbres in use, parts 1-8, without gaps | 8 × 246 |
| 05 00 00 | Patch memory | 128 × 8 |
| 08 00 00 | Timbre memory, one timbre every 02 00 (256) addresses | 64 × 246 |
| 10 00 00 | System area | 23 |
| 20 00 00 | Display: 20 letters, and a reset at offset 01 00 | no effect on music |
| 40 00 00 | Write request | see below |
| 7F xx xx | Data sent here initialise all parameters (MI p.13) | |

**Patch** (MI p.11, p.12): timbre group 0-3 (A, B, internal, rhythm); timbre number 0-63; key shift 0-48 for -24..+24;
fine tune 0-100 for -50..+50 cents (M p.23); bender range 0-24; assign mode; reverb switch; one unused byte. A patch in use has also,
at offset 8, output level 0-100 and, at 9, pan 0-14 from right to left.

**Rhythm setup of a key** (MI p.12): timbre 0-93, that is internal 1-64 and then rhythm sounds r01-r30; level 0-100; pan 0-14 from right to left; reverb switch.

**Timbre** (MI p.9, p.11): 14 common bytes (ten letters of name in ASCII, two structures, partial mute, envelope mode), then four partials of 58 bytes.

**System area** (MI p.12): master tune; reverb mode, time and level; nine partial reserves; nine channels, from offset 0D; master volume 0-100 at 16.

### Effects

- A program change takes timbre, key shift, fine tune, bender range, assign mode and reverb switch from patch memory (M p.23). Level and pan are not in a patch (MI p.12) and stay.
- Factory patches 1-128 use factory timbres 1-128 (M p.23). Groups A and B are timbres 1-64 and 65-128 (MS: numbers 65-128 are labelled B11-B88;
  MI p.13 calls patch 76 "B24").
- Volume control 7 and output level are one setting, and so are pan and pan-pot, and the bender range from MIDI and from SysEx: the last one received counts (M p.21).
- Write request: at offset 2 × part, a timbre number and 0 copies the timbre in use to timbre memory; at 01 00 + 2 × part, a patch number and 0
  copies the patch in use to patch memory (MI p.13).

**Decisions.** Selecting a timbre copies it to the part. Later changes in timbre or patch memory are heard when it is selected again: **unconfirmed**.
The 10 addresses after each stored timbre hold nothing; a message may pass over them, but must touch a timbre: **unconfirmed**. Values outside their range are
stored as received and limited when used: **unconfirmed**. Which bytes have been received is remembered, since the factory contents of timbres are not published.

## 5. Factory instruments

The 128 names are taken from CM p.11, compared with MS for 65-128. (The Sound List in the scan shows only those 64.) The table is ours:
[`src/mt32gm_instruments.def`](../src/mt32gm_instruments.def). Each entry has a grade:

- `SAME`: GM has an instrument of that name or kind;
- `NEAR`: a related instrument;
- `POOR`: no good equivalent. Reported when it is played.

The choice rests on names and sound groups. **Nobody has listened to it.**

## 6. Factory rhythm sounds

Table: [`src/mt32gm_rhythm.def`](../src/mt32gm_rhythm.def), chosen in the same way from M p.13 and GM p.6.

## 7. Sounds loaded by a program

A custom timbre has no certain equivalent, so each one is reported when first played, with what was chosen and why. This includes a sound with the name of a factory one, which can sound different. In order:

1. its name is that of a factory timbre, without regard to case, spaces and signs: that one's entry. If none fits, digits are left out too, and the first that
   fits is taken;
2. words of its name are in our list, [`src/mt32gm_names.def`](../src/mt32gm_names.def). Only whole words count. Lines with two words come first.
   If lines with the same number of words disagree, none is used;
3. it began as a factory timbre, of which some parameters were changed: the entry of the original;
4. otherwise the **default**: Acoustic Grand Piano (GM 1), which dies away by itself, so that a wrong choice does not drone.
   The user of the core can choose another.

For a rhythm key: rule 1 with the names of the rhythm sounds; rule 2 with the key of the list; else the factory sound of that key, if it has one; else silence.

A rhythm key that a program sets to a factory sound r01-r30 cannot be converted with certainty: no source gives the *order* of the 30 sounds.
The D-110's list (D p.78) has 63 other sounds. Such a key keeps its factory sound, or silence, and is reported.

## 8. Not converted

Reverb, assign mode, partial reserve, master tune, timbre parameters other than the name, pan of single drum keys, and the display.

## 9. Open points

For the owner or a device. The first three matter most for the result.

1. **Bender range at power-on and in the factory patches.** Not in any manual read. Until a program sets it, the converter uses
   a value that its user can set; its default is GM's own, 2.
2. **Order of the rhythm sounds r01-r30** (section 7). Needs a source or a device.
3. **Listening** to both tables and to the list of names.
4. Whether volume and master volume are linear, and master volume at power-on (100 is assumed).
5. Whether changing a stored timbre or patch is heard at once by parts that use it.
6. Whether key shift is added before or after keys are moved into 12-108.
7. Behaviour with values out of range, data over an area's end, unused addresses, and more than 256 data bytes.
8. Levels of the rhythm keys at power-on.
9. Standard pitch: M p.16 gives 442 Hz and a range of 427.5-452.6 Hz, MI p.12 a range of 432.1-457.6 Hz. Master tune is not converted.
10. Whether CM-32L music, with sounds on keys 76-108 (CM p.13), should be supported as an option.
11. The D-50 address map in MI p.14-15 does not say with which model number it is used. It is not supported.
