#ifndef MIDIHUB_MT32_H
#define MIDIHUB_MT32_H

#include <stddef.h>
#include <stdint.h>

/* A copy of the memory of a Roland MT-32, kept from the SysEx that it would
 * receive. docs/mt32-gm-specification.md, section 4, has the sources.
 * It makes no sound, sends nothing and knows nothing of General MIDI. */

#define MH_MT32_PARTS 8            /* besides the rhythm part */
#define MH_MT32_RHYTHM_PART 8
#define MH_MT32_ALL_PARTS 9
#define MH_MT32_PATCHES 128
#define MH_MT32_TIMBRES 64
#define MH_MT32_TIMBRE_SIZE 246
#define MH_MT32_NAME_SIZE 10
#define MH_MT32_FIRST_KEY 24
#define MH_MT32_KEYS 64
#define MH_MT32_DATA_MAX 256
#define MH_MT32_SYSEX_MAX (MH_MT32_DATA_MAX + 10)
#define MH_MT32_DEFAULT_UNIT 0x10  /* the device ID of unit number 17 */
#define MH_MT32_NO_CHANNEL 16

/* Offsets in a patch. The last two exist only in a patch in use. */
enum {
    MH_MT32_GROUP, MH_MT32_NUMBER, MH_MT32_KEY_SHIFT, MH_MT32_FINE_TUNE,
    MH_MT32_BENDER, MH_MT32_ASSIGN, MH_MT32_REVERB, MH_MT32_UNUSED,
    MH_MT32_LEVEL, MH_MT32_PAN
};

/* Offsets in the setup of a rhythm key. */
enum { MH_MT32_KEY_TIMBRE, MH_MT32_KEY_LEVEL, MH_MT32_KEY_PAN, MH_MT32_KEY_REVERB };

/* Offsets in the system area. */
enum { MH_MT32_CHANNELS = 0x0d, MH_MT32_MASTER_VOLUME = 0x16, MH_MT32_SYSTEM_SIZE = 0x17 };

enum mh_mt32_group { MH_MT32_GROUP_A, MH_MT32_GROUP_B, MH_MT32_GROUP_INTERNAL, MH_MT32_GROUP_RHYTHM };

/* Where a timbre came from before any byte of it was received. */
enum { MH_MT32_NOT_FACTORY = -1, MH_MT32_FACTORY_RHYTHM = 128 };

struct mh_mt32_timbre {
    uint8_t data[MH_MT32_TIMBRE_SIZE];
    uint8_t known[(MH_MT32_TIMBRE_SIZE + 7) / 8];  /* a bit for each byte received */
    int16_t factory;   /* 0-127, MH_MT32_FACTORY_RHYTHM + n, or MH_MT32_NOT_FACTORY */
    uint32_t id;       /* changes with the contents; a copy keeps it */
};

/* "known" has a bit for each byte whose value was received or is documented. */
struct mh_mt32 {
    uint8_t unit;
    uint8_t patch_in_use[MH_MT32_ALL_PARTS][16];
    uint16_t patch_in_use_known[MH_MT32_ALL_PARTS];
    uint8_t rhythm[MH_MT32_KEYS][4];
    uint8_t rhythm_known[MH_MT32_KEYS];
    uint8_t patch[MH_MT32_PATCHES][8];
    uint8_t patch_known[MH_MT32_PATCHES];
    uint8_t system[MH_MT32_SYSTEM_SIZE];
    uint32_t system_known;
    struct mh_mt32_timbre timbre_in_use[MH_MT32_PARTS];
    struct mh_mt32_timbre timbre[MH_MT32_TIMBRES];
    uint32_t last_id;
};

/* Everything below MH_MT32_IGNORED_FRAME was applied. From there on, nothing was changed. */
enum mh_mt32_result {
    MH_MT32_WRITTEN,
    MH_MT32_WAS_RESET,         /* all parameters are initial again */
    MH_MT32_NO_EFFECT,         /* valid, for the display */
    MH_MT32_IGNORED_FRAME,     /* no complete SysEx message, or a byte above 7f in it */
    MH_MT32_IGNORED_DEVICE,    /* another manufacturer, model, unit or channel */
    MH_MT32_IGNORED_COMMAND,   /* a request, or the handshake */
    MH_MT32_IGNORED_LENGTH,
    MH_MT32_IGNORED_CHECKSUM,
    MH_MT32_IGNORED_ADDRESS    /* unknown, or the data run beyond the area */
};

/* The state at power-on. unit is a unit number less 1, 0-31. */
void mh_mt32_init(struct mh_mt32 *mt32, uint8_t unit);

/* One complete message, from f0 to f7. It is applied whole or not at all. */
enum mh_mt32_result mh_mt32_sysex(struct mh_mt32 *mt32, const uint8_t *message, size_t length);

/* A program change for a part, 0-7. */
void mh_mt32_select_patch(struct mh_mt32 *mt32, unsigned part, unsigned patch);

/* 0-15, or MH_MT32_NO_CHANNEL. */
unsigned mh_mt32_channel(const struct mh_mt32 *mt32, unsigned part);

/* Nonzero when any byte of the timbre has been received. */
int mh_mt32_timbre_received(const struct mh_mt32_timbre *timbre);

/* The factory timbre that it began as, as in the field; MH_MT32_NOT_FACTORY too when every byte
 * has been replaced. */
int mh_mt32_timbre_factory(const struct mh_mt32_timbre *timbre);

/* The name with a zero at the end, unprintable letters as '?'. Returns 0, and an empty name,
 * unless all ten letters have been received. */
int mh_mt32_timbre_name(const struct mh_mt32_timbre *timbre, char name[MH_MT32_NAME_SIZE + 1]);

#endif
