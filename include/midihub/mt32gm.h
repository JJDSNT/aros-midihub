#ifndef MIDIHUB_MT32GM_H
#define MIDIHUB_MT32GM_H

#include <midihub/mt32.h>

/* Converts a stream for a Roland MT-32 to General MIDI, as docs/mt32-gm-specification.md
 * describes. One message in, any number out, at once and in order. It has no timer, no buffer
 * and no input or output of its own, and does not know who sends or who plays. */

enum mh_mt32gm_kind {
    MH_MT32GM_POOR,          /* a factory sound without a good equivalent */
    MH_MT32GM_CUSTOM_NAME,   /* a sound loaded by the program, with the name of a factory sound */
    MH_MT32GM_CUSTOM_WORDS,  /* the same, chosen by words in its name */
    MH_MT32GM_CUSTOM_DEFAULT,/* the same, but its name tells nothing; the default was taken */
    MH_MT32GM_EDITED,        /* a factory sound changed by the program; the original's was taken */
    MH_MT32GM_RHYTHM_SOUND   /* one of the rhythm sounds r01-r30: which one is not known */
};

/* What was chosen for a sound that has no certain equivalent. Given once for each sound, when it
 * is first played, before the note is sent. */
struct mh_mt32gm_report {
    enum mh_mt32gm_kind kind;
    unsigned part;           /* 0-7, or MH_MT32_RHYTHM_PART */
    unsigned key;            /* rhythm part: the MT-32's key */
    unsigned number;         /* factory sound 1-128, or rhythm sound 1-64, or 0 */
    char name[MH_MT32_NAME_SIZE + 1]; /* custom sounds: empty when not received */
    unsigned choice;         /* GM instrument 1-128; rhythm part: GM key, or 0 for silence */
};

/* Set from mh_mt32gm_defaults and changed as wished. */
struct mh_mt32gm_options {
    uint8_t unit;            /* unit number less 1 */
    uint8_t bender_range;    /* semitones, while no program has set it: the MT-32's is unconfirmed */
    uint8_t instrument;      /* GM instrument 1-128 for sounds without an equivalent */
};

extern const struct mh_mt32gm_options mh_mt32gm_defaults;

typedef void (*mh_mt32gm_send)(void *user, const uint8_t *message, size_t length);
typedef void (*mh_mt32gm_tell)(void *user, const struct mh_mt32gm_report *report);

/* The choice for a custom timbre, kept while its contents are the same. */
struct mh_mt32gm_choice {
    uint32_t id;             /* of the timbre, + 1 */
    uint8_t kind, choice;
};

/* What the synthesizer was last told about a part. */
struct mh_mt32gm_sent {
    int instrument, volume, pan, bender_range, fine_tune;
};

struct mh_mt32gm {
    struct mh_mt32 mt32;
    struct mh_mt32gm_options options;
    mh_mt32gm_send send;
    mh_mt32gm_tell tell;
    void *user;
    struct mh_mt32gm_sent sent[MH_MT32_ALL_PARTS];
    uint8_t held[MH_MT32_ALL_PARTS][128]; /* the GM key + 1 that sounds for a key */
    uint8_t parameter[MH_MT32_ALL_PARTS][2];
    struct mh_mt32gm_choice part_choice[MH_MT32_PARTS];
    struct mh_mt32gm_choice key_choice[MH_MT32_TIMBRES];
    uint8_t told_factory[24];
    uint32_t told_part[MH_MT32_PARTS];
    uint32_t told_timbre[MH_MT32_TIMBRES];
    uint32_t told_key[MH_MT32_KEYS];
    enum mh_mt32_result sysex;            /* of the last SysEx message */
};

enum mh_mt32gm_result {
    MH_MT32GM_TAKEN,
    MH_MT32GM_IGNORED,  /* the MT-32 would not recognise it, or no part is on its channel */
    MH_MT32GM_INVALID   /* not one complete MIDI message with its status byte */
};

/* options may be NULL for the defaults, and tell may be NULL. */
void mh_mt32gm_init(struct mh_mt32gm *gm, const struct mh_mt32gm_options *options,
                    mh_mt32gm_send send, mh_mt32gm_tell tell, void *user);

/* Bring the synthesizer to the MT-32's state at power-on. Call it before the first message. */
void mh_mt32gm_begin(struct mh_mt32gm *gm);

enum mh_mt32gm_result mh_mt32gm_message(struct mh_mt32gm *gm, const uint8_t *message, size_t length);

/* Send each part's instrument, volume, pan, bender range and tuning again, for a synthesizer that
 * was not there before. Notes and other controllers are left alone. */
void mh_mt32gm_refresh(struct mh_mt32gm *gm);

/* End the notes that are held: some of their note offs may have been lost. */
void mh_mt32gm_notes_off(struct mh_mt32gm *gm);

/* End all notes and set the controllers back. */
void mh_mt32gm_end(struct mh_mt32gm *gm);

#endif
