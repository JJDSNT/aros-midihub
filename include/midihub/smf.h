#ifndef MIDIHUB_SMF_H
#define MIDIHUB_SMF_H

#include <stddef.h>
#include <stdint.h>

/* Reads a Standard MIDI File (format 0 or 1) from memory as one stream in order of time. Messages
 * are not changed. It makes no sound, sends nothing and does not wait. */

enum { MH_SMF_TRACKS_MAX = 256 };

struct mh_smf_track {
    size_t at, end;
    uint64_t tick;           /* of the event at `at` */
    uint8_t status;          /* running status, or 0 */
    uint8_t in_sysex;        /* a SysEx message goes on in a later event */
    uint8_t ended;
};

struct mh_smf {
    const uint8_t *file;
    unsigned tracks;
    uint32_t division;       /* time is counted in 1/division microseconds */
    uint32_t tempo;          /* microseconds a quarter note */
    int fixed;               /* ticks are parts of a second: tempo events do not count */
    uint64_t tick, time;
    struct mh_smf_track track[MH_SMF_TRACKS_MAX];
    uint8_t *sysex;          /* as large as the file, from the caller */
    size_t sysex_length;
};

struct mh_smf_event {
    uint64_t microseconds;   /* from the start of the file */
    const uint8_t *message;  /* complete, with status byte; SysEx from F0 to F7. Valid until the next call */
    size_t length;
    uint8_t shorter[3];
};

enum mh_smf_result { MH_SMF_DAMAGED = -1, MH_SMF_END = 0, MH_SMF_EVENT = 1 };

/* Both stay the caller's and must outlive smf; sysex has room for `size` bytes. 0, or -1 when this
 * is not a file that can be played. */
int mh_smf_open(struct mh_smf *smf, const uint8_t *file, size_t size, uint8_t *sysex);
enum mh_smf_result mh_smf_next(struct mh_smf *smf, struct mh_smf_event *event);

#endif
