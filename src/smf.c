/* Standard MIDI Files 1.0, as the MIDI Association's specification describes them. */
#include <midihub/smf.h>

#include <string.h>

static uint32_t read_be(const uint8_t *from, unsigned bytes)
{
    uint32_t value = 0;

    while (bytes--)
        value = value << 8 | *from++;
    return value;
}

/* At most four bytes. */
static int read_length(const uint8_t *file, struct mh_smf_track *track, uint32_t *value)
{
    unsigned i;

    *value = 0;
    for (i = 0; i < 4 && track->at < track->end; ++i) {
        uint8_t byte = file[track->at++];

        *value = *value << 7 | (byte & 0x7f);
        if (!(byte & 0x80))
            return 0;
    }
    return -1;
}

static int read_delta(const uint8_t *file, struct mh_smf_track *track)
{
    uint32_t delta;

    if (track->at == track->end) {      /* no end event: taken as the end */
        track->ended = 1;
        return 0;
    }
    if (read_length(file, track, &delta))
        return -1;
    track->tick += delta;
    return 0;
}

int mh_smf_open(struct mh_smf *smf, const uint8_t *file, size_t size, uint8_t *sysex)
{
    uint32_t header, division, expected;
    size_t at;

    memset(smf, 0, sizeof(*smf));
    if (size < 14 || memcmp(file, "MThd", 4) != 0)
        return -1;
    header = read_be(file + 4, 4);
    expected = read_be(file + 10, 2);
    division = read_be(file + 12, 2);
    if (header < 6 || header > size - 8 || read_be(file + 8, 2) > 1 || expected > MH_SMF_TRACKS_MAX)
        return -1;
    smf->file = file;
    smf->sysex = sysex;
    if (division & 0x8000) {
        unsigned frames = 256 - (division >> 8), parts = division & 0xff;

        if (frames != 24 && frames != 25 && frames != 29 && frames != 30)
            return -1;
        smf->fixed = 1;
        smf->tempo = frames == 29 ? 1001000 : 1000000;     /* 30 frames in 1.001 seconds */
        smf->division = (frames == 29 ? 30 : frames) * parts;
    } else {
        smf->tempo = 500000;
        smf->division = division;
    }
    if (!smf->division)
        return -1;
    for (at = 8 + header; smf->tracks < expected && size - at >= 8;) {
        uint32_t length = read_be(file + at + 4, 4);
        int is_track = memcmp(file + at, "MTrk", 4) == 0;

        at += 8;
        if (length > size - at)
            return -1;
        if (is_track) {
            struct mh_smf_track *track = &smf->track[smf->tracks++];

            track->at = at;
            track->end = at + length;
            if (read_delta(file, track))
                return -1;
        }
        at += length;
    }
    return smf->tracks && smf->tracks == expected ? 0 : -1;
}

static struct mh_smf_track *earliest(struct mh_smf *smf)
{
    struct mh_smf_track *first = NULL;
    unsigned i;

    for (i = 0; i < smf->tracks; ++i)
        if (!smf->track[i].ended && (!first || smf->track[i].tick < first->tick))
            first = &smf->track[i];
    return first;
}

/* 1 when event holds a message, 0 when there is nothing to send, -1 when damaged. */
static int read_event(struct mh_smf *smf, struct mh_smf_track *track, struct mh_smf_event *event)
{
    const uint8_t *file = smf->file;
    uint32_t length;
    uint8_t status;
    size_t i;

    if (track->at == track->end)
        return -1;
    status = file[track->at];
    if (status & 0x80)
        ++track->at;
    else
        status = track->status;
    if (status >= 0x80 && status < 0xf0) {
        track->status = status;
        event->length = (status & 0xe0) == 0xc0 ? 2 : 3;
        if (track->end - track->at < event->length - 1)
            return -1;
        event->shorter[0] = status;
        for (i = 1; i < event->length; ++i)
            if ((event->shorter[i] = file[track->at++]) & 0x80)
                return -1;
        event->message = event->shorter;
        return 1;
    }
    /* Running status should end here; files that go on with it are common, and harmless. */
    if (status == 0xff) {
        uint8_t type;

        if (track->at == track->end)
            return -1;
        type = file[track->at++];
        if (read_length(file, track, &length) || length > track->end - track->at)
            return -1;
        if (type == 0x2f)
            track->ended = 1;
        else if (type == 0x51 && length == 3 && !smf->fixed)
            smf->tempo = read_be(file + track->at, 3);
        track->at += length;
        return 0;
    }
    if (status != 0xf0 && status != 0xf7)
        return -1;
    if (read_length(file, track, &length) || length > track->end - track->at)
        return -1;
    if (status == 0xf0) {
        smf->sysex[0] = 0xf0;
        smf->sysex_length = 1;
        track->in_sysex = 1;
    } else if (!track->in_sysex) {
        track->at += length;            /* an escape: not a message of its own */
        return 0;
    }
    memcpy(smf->sysex + smf->sysex_length, file + track->at, length);
    smf->sysex_length += length;
    track->at += length;
    if (!length || file[track->at - 1] != 0xf7)
        return 0;
    track->in_sysex = 0;
    for (i = 1; i + 1 < smf->sysex_length; ++i)
        if (smf->sysex[i] & 0x80)
            return 0;
    event->message = smf->sysex;
    event->length = smf->sysex_length;
    return 1;
}

enum mh_smf_result mh_smf_next(struct mh_smf *smf, struct mh_smf_event *event)
{
    struct mh_smf_track *track;

    while ((track = earliest(smf)) != NULL) {
        uint64_t ticks = track->tick - smf->tick;
        int found;

        if (ticks > UINT32_MAX || smf->time > UINT64_MAX / 2 - ticks * smf->tempo)
            return MH_SMF_DAMAGED;
        smf->tick = track->tick;
        smf->time += ticks * smf->tempo;
        event->microseconds = smf->time / smf->division;
        found = read_event(smf, track, event);
        if (found < 0 || (!track->ended && read_delta(smf->file, track)))
            return MH_SMF_DAMAGED;
        if (found)
            return MH_SMF_EVENT;
    }
    event->microseconds = smf->time / smf->division;
    return MH_SMF_END;
}
