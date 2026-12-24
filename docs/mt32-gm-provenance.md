# MT-32 to General MIDI converter: provenance record

Required by the [clean implementation policy](mt32-gm-converter.md#clean-implementation).

## Who had access to what

| Who | Work | Had access to |
| --- | --- | --- |
| Separate implementing agent, 2026-12-24 | Specification, tables, code and tests of MT0-MT3 and the core of MT4 | What is listed below. Not the survey, nor source, tables or documentation of another converter or of an MT-32 emulator |
| Author of the plan and survey | The plan, and the message that started the work | Other converters. Excluded from specification, tables and code |

The implementing agent is an AI model with general knowledge from training, which cannot be listed. It did not
use a remembered table or code, and where only memory would have answered a question the specification says "unconfirmed":
notably the bender range at power-on and the order of the rhythm sounds r01-r30.

### Starting material

- A message that gave the place of work, this policy, the steps, the owner's requirements and working rules. It said that it was not technical guidance; none was in it.
- `AGENTS.md` and `mt32-gm-converter.md` in this repository, which names four areas of the MT-32's memory and the points to convert.
  All were taken again from Roland's manual.
- The style of `src/`, `include/`, `tests/` and the `Makefile`.
- The survey, `mt32-gm-prior-art.md`, was left out of the working copy and was not opened.

## Sources

Downloaded on 2026-12-24, except M1. The manuals are image scans and were read by eye. None is in the repository.

| Tag | File | SHA-256 | Pages read |
| --- | --- | --- | --- |
| M, MI, MS | `cdn.roland.com/assets/media/pdf/MT-32_OM.pdf` | `496c0a82957ce23c83994a3a9240b05319ebcee3327e6c214ec657b16a816b4e` | M p.6-7, 9, 12-28; MI p.2-4, 6-15 and chart; Sound List |
| CM | `.../CM-32L_OM.pdf` | `6dfda09bbf397416ddda7fb0ab29df2fbcc6055b341c49907f8d484fc65f1ed6` | p.11-17, 24-30 |
| D | `.../D-110_OM.pdf` | `ce2783d923e5037c6c1d2ed2b264dfd9549b55f3abdbb3d795f39513f2cefe71` | p.78, 102 |
| SC | `.../SC-55_OM.pdf` | `85173d3f26762a7301f89adba26c6252578c6dc7edd52af81658fadd718836e9` | p.31-34, 74 |
| GM | RP-003, linked from `midi.org/general-midi-level-1` | `ba09e13069ce3ad79989c3abc1d70c8f1e8ce3e3dd1097d9c241d6665e152bac` | all |
| M1 | `M1_v4-2-1_MIDI_1-0_Detailed_Specification_96-1-4.pdf`, the project owner's own copy | `93cbd078d9f57cd5b20349bbd08fd877f057a74e61cf923a7cec5f1b65bc80c4` | p.10, 13, 17-20, 24-26, 33-35 |

- `CM-64_OM.pdf` (p.10-11) and `D-20_OM.pdf` were also downloaded, to look for the order of the rhythm sounds. The CM-64's list is like the CM-32L's; the D-20's was not read.
- Small overview images of the MT-32, CM-32L, CM-64, D-110 and SC-55 manuals were made to find pages.
- The SC-55's own table of MT-32 sounds (p.69) was left unread on purpose: it is Roland's arrangement of a GM-era module for the same task.
- GM: the page gives a direct link to the file, and also invites readers to join for downloads. The file opened without an account.
- M1 asks for an account at `midi.org`, so it was not downloaded; the owner named their own copy on the same day. Before that, two public pages of `midi.org` were read
  (*Summary of MIDI 1.0 Messages*, *MIDI 1.0 Control Change Messages*); no statement rests on them.

## The CAMD service

`ports/aros/mt32_service.c` follows `ports/aros/router.c` and `synth_service.c` of this repository. How CAMD handles queues and errors was read in
the AROS source of `camd.library` 41.2 (revision `d02e9b6ff6`, `workbench/libs/camd`). `tools/mt32-service-hosted.sh` was written after reading how two test scripts of
another project of the owner start hosted AROS in an overlay. A message with the task told that three names of custom sounds from a game got the default
instrument; the list of words was not changed for them.

## Contact with excluded material

None was opened. One web search for Roland's manual returned a list with a forum thread (vogons.org, described as
reproducing Roland's own MIDI implementation, version 1.00) and a magazine article (muzines.co.uk) on programming the MT-32. Neither was opened or used.

## Tables

| Table | Origin |
| --- | --- |
| `src/mt32gm_instruments.def` | Names from CM p.11 and MS. GM choice and reason: separate implementing agent, 2026-12-24 |
| `src/mt32gm_rhythm.def` | Keys and names from M p.13. GM choice and reason: the same |
| `src/mt32gm_names.def` | Words of the GM and MT-32 lists and common abbreviations of them: the same |

Chosen from names only, **without listening**. They were not compared with any other table. Whoever changes an entry adds their name and the date to it.

## Test material

All messages in `tests/mt32_memory.c`, `tests/mt32gm.c` and `tests/aros/mt32_service.c` were written for the tests, from the specification, and are under the project's
MIT licence. Three SysEx examples are short byte strings printed in Roland's manuals (MI p.11, p.13, CM p.29). No music or data from a game was used.
