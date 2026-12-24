#include <midihub/mt32.h>

#include <string.h>

/* Section numbers are those of docs/mt32-gm-specification.md. */

#define HEADER 5     /* f0 41 device 16 12 */
#define FRAME 10     /* with the address, checksum and f7 */
#define ADDRESS(a, b, c) (((uint32_t)(a) << 14) | ((uint32_t)(b) << 7) | (uint32_t)(c))
#define TIMBRE_STEP 256u
#define DISPLAY_SIZE 20u
#define DISPLAY_RESET ADDRESS(0, 1, 0)
#define PATCH_WRITE ADDRESS(0, 1, 0)
#define PATCHES_IN_USE (MH_MT32_ALL_PARTS * 16u)

static void clear_timbre(struct mh_mt32 *mt32, struct mh_mt32_timbre *timbre, int factory)
{
    memset(timbre, 0, sizeof(*timbre));
    timbre->factory = (int16_t)factory;
    timbre->id = ++mt32->last_id;
}

/* Copy the timbre that the part's patch names to the part. */
static void load_timbre(struct mh_mt32 *mt32, unsigned part)
{
    unsigned number = mt32->patch_in_use[part][MH_MT32_NUMBER] & 63;
    struct mh_mt32_timbre *timbre = &mt32->timbre_in_use[part];

    switch (mt32->patch_in_use[part][MH_MT32_GROUP] & 3) {
    case MH_MT32_GROUP_A:
        clear_timbre(mt32, timbre, (int)number);
        break;
    case MH_MT32_GROUP_B:
        clear_timbre(mt32, timbre, (int)number + 64);
        break;
    case MH_MT32_GROUP_INTERNAL:
        *timbre = mt32->timbre[number];
        break;
    default:
        clear_timbre(mt32, timbre, MH_MT32_FACTORY_RHYTHM + (int)number);
        break;
    }
}

static void write_timbre(struct mh_mt32 *mt32, struct mh_mt32_timbre *timbre,
                         size_t offset, uint8_t value)
{
    timbre->data[offset] = value;
    timbre->known[offset / 8] |= (uint8_t)(1u << (offset % 8));
    timbre->id = mt32->last_id;
}

void mh_mt32_init(struct mh_mt32 *mt32, uint8_t unit)
{
    /* Section 1: factory patch, and pan from 0 (right) to 14 (left). */
    static const uint8_t power_on[MH_MT32_PARTS][2] = {
        {68, 7}, {48, 7}, {95, 7}, {78, 7}, {41, 3}, {3, 11}, {110, 0}, {122, 14}
    };
    unsigned i;

    memset(mt32, 0, sizeof(*mt32));
    mt32->unit = unit;
    for (i = 0; i < MH_MT32_PATCHES; ++i) {
        mt32->patch[i][MH_MT32_GROUP] = (uint8_t)(i / 64);
        mt32->patch[i][MH_MT32_NUMBER] = (uint8_t)(i % 64);
        mt32->patch[i][MH_MT32_KEY_SHIFT] = 24;
        mt32->patch[i][MH_MT32_FINE_TUNE] = 50;
        mt32->patch_known[i] = 1u << MH_MT32_GROUP | 1u << MH_MT32_NUMBER;
    }
    for (i = 0; i < MH_MT32_TIMBRES; ++i)
        mt32->timbre[i].factory = MH_MT32_NOT_FACTORY;
    for (i = 0; i < MH_MT32_ALL_PARTS; ++i) {
        uint8_t *patch = mt32->patch_in_use[i];

        if (i < MH_MT32_PARTS)
            mh_mt32_select_patch(mt32, i, power_on[i][0]);
        patch[MH_MT32_LEVEL] = 79;     /* 100 of 127 */
        patch[MH_MT32_PAN] = i < MH_MT32_PARTS ? power_on[i][1] : 7;
        mt32->patch_in_use_known[i] |= 1u << MH_MT32_LEVEL | 1u << MH_MT32_PAN;
        mt32->system[MH_MT32_CHANNELS + i] = (uint8_t)(i + 1);
        mt32->system_known |= (uint32_t)1 << (MH_MT32_CHANNELS + i);
    }
    mt32->system[MH_MT32_MASTER_VOLUME] = 100;
}

void mh_mt32_select_patch(struct mh_mt32 *mt32, unsigned part, unsigned patch)
{
    if (part >= MH_MT32_PARTS || patch >= MH_MT32_PATCHES)
        return;
    memcpy(mt32->patch_in_use[part], mt32->patch[patch], MH_MT32_UNUSED);
    mt32->patch_in_use_known[part] =
        (uint16_t)((mt32->patch_in_use_known[part] & ~0x7fu) | (mt32->patch_known[patch] & 0x7fu));
    load_timbre(mt32, part);
}

unsigned mh_mt32_channel(const struct mh_mt32 *mt32, unsigned part)
{
    unsigned channel = part < MH_MT32_ALL_PARTS ?
        mt32->system[MH_MT32_CHANNELS + part] : MH_MT32_NO_CHANNEL;

    return channel < 16 ? channel : MH_MT32_NO_CHANNEL;
}

int mh_mt32_timbre_received(const struct mh_mt32_timbre *timbre)
{
    size_t i;

    for (i = 0; i < sizeof(timbre->known); ++i)
        if (timbre->known[i])
            return 1;
    return 0;
}

int mh_mt32_timbre_factory(const struct mh_mt32_timbre *timbre)
{
    size_t i;

    for (i = 0; i < MH_MT32_TIMBRE_SIZE; ++i)
        if (!(timbre->known[i / 8] & 1u << (i % 8)))
            return timbre->factory;
    return MH_MT32_NOT_FACTORY;
}

int mh_mt32_timbre_name(const struct mh_mt32_timbre *timbre, char name[MH_MT32_NAME_SIZE + 1])
{
    size_t i;

    memset(name, 0, MH_MT32_NAME_SIZE + 1);
    for (i = 0; i < MH_MT32_NAME_SIZE; ++i)
        if (!(timbre->known[i / 8] & 1u << (i % 8)))
            return 0;
    for (i = 0; i < MH_MT32_NAME_SIZE; ++i)
        name[i] = timbre->data[i] >= 32 && timbre->data[i] < 127 ? (char)timbre->data[i] : '?';
    return 1;
}

static int inside(size_t offset, size_t count, size_t size)
{
    return offset < size && count <= size - offset;
}

/* Section 4, write request: pairs of a number and 0, one pair for each part. */
static enum mh_mt32_result write_request(struct mh_mt32 *mt32, size_t offset,
                                         const uint8_t *data, size_t count)
{
    int patches = offset >= PATCH_WRITE;
    size_t i;

    if (patches)
        offset -= PATCH_WRITE;
    if (offset % 2 != 0 || !inside(offset, count, MH_MT32_PARTS * 2))
        return MH_MT32_IGNORED_ADDRESS;
    if (count % 2 != 0)
        return MH_MT32_IGNORED_LENGTH;
    for (i = 0; i < count; i += 2)
        if (data[i + 1] != 0 || (!patches && data[i] >= MH_MT32_TIMBRES))
            return MH_MT32_IGNORED_ADDRESS;
    for (i = 0; i < count; i += 2) {
        size_t part = (offset + i) / 2;

        if (patches) {
            memcpy(mt32->patch[data[i]], mt32->patch_in_use[part], MH_MT32_UNUSED);
            mt32->patch_known[data[i]] = mt32->patch_in_use_known[part] & 0x7f;
        } else {
            mt32->timbre[data[i]] = mt32->timbre_in_use[part];
        }
    }
    return MH_MT32_WRITTEN;
}

static void write_parts(struct mh_mt32 *mt32, size_t offset, const uint8_t *data, size_t count)
{
    unsigned part;
    size_t i;

    for (i = 0; i < count; ++i) {
        size_t at = offset + i;

        if (at < PATCHES_IN_USE) {
            mt32->patch_in_use[at / 16][at % 16] = data[i];
            mt32->patch_in_use_known[at / 16] |= (uint16_t)(1u << (at % 16));
        } else {
            at -= PATCHES_IN_USE;
            mt32->rhythm[at / 4][at % 4] = data[i];
            mt32->rhythm_known[at / 4] |= (uint8_t)(1u << (at % 4));
        }
    }
    /* A new group or number brings its timbre with it. */
    for (part = 0; part < MH_MT32_PARTS; ++part)
        if (offset <= part * 16u + MH_MT32_NUMBER && offset + count > part * 16u)
            load_timbre(mt32, part);
}

static enum mh_mt32_result write_data(struct mh_mt32 *mt32, uint8_t device, uint32_t address,
                                      const uint8_t *data, size_t count)
{
    size_t offset = address & 0x3fff;
    size_t i;
    unsigned part;

    switch (address >> 14) {
    case 0x02:
        if (!inside(offset, count, MH_MT32_TIMBRE_SIZE))
            return MH_MT32_IGNORED_ADDRESS;
        ++mt32->last_id;
        for (part = 0; part < MH_MT32_PARTS; ++part)
            if (mh_mt32_channel(mt32, part) == device)
                for (i = 0; i < count; ++i)
                    write_timbre(mt32, &mt32->timbre_in_use[part], offset + i, data[i]);
        return MH_MT32_WRITTEN;
    case 0x03:
        if (!inside(offset, count, PATCHES_IN_USE + MH_MT32_KEYS * 4))
            return MH_MT32_IGNORED_ADDRESS;
        write_parts(mt32, offset, data, count);
        return MH_MT32_WRITTEN;
    case 0x04:
        if (!inside(offset, count, MH_MT32_PARTS * MH_MT32_TIMBRE_SIZE))
            return MH_MT32_IGNORED_ADDRESS;
        ++mt32->last_id;
        for (i = 0; i < count; ++i)
            write_timbre(mt32, &mt32->timbre_in_use[(offset + i) / MH_MT32_TIMBRE_SIZE],
                         (offset + i) % MH_MT32_TIMBRE_SIZE, data[i]);
        return MH_MT32_WRITTEN;
    case 0x05:
        if (!inside(offset, count, MH_MT32_PATCHES * 8))
            return MH_MT32_IGNORED_ADDRESS;
        for (i = 0; i < count; ++i) {
            mt32->patch[(offset + i) / 8][(offset + i) % 8] = data[i];
            mt32->patch_known[(offset + i) / 8] |= (uint8_t)(1u << ((offset + i) % 8));
        }
        return MH_MT32_WRITTEN;
    case 0x08:
        /* At most 256 bytes: unless the first is in a timbre, only the last can be. */
        if (!inside(offset, count, MH_MT32_TIMBRES * TIMBRE_STEP) ||
            (offset % TIMBRE_STEP >= MH_MT32_TIMBRE_SIZE &&
             offset % TIMBRE_STEP + count <= TIMBRE_STEP))
            return MH_MT32_IGNORED_ADDRESS;
        ++mt32->last_id;
        for (i = 0; i < count; ++i)
            if ((offset + i) % TIMBRE_STEP < MH_MT32_TIMBRE_SIZE)
                write_timbre(mt32, &mt32->timbre[(offset + i) / TIMBRE_STEP],
                             (offset + i) % TIMBRE_STEP, data[i]);
        return MH_MT32_WRITTEN;
    case 0x10:
        if (!inside(offset, count, MH_MT32_SYSTEM_SIZE))
            return MH_MT32_IGNORED_ADDRESS;
        for (i = 0; i < count; ++i) {
            mt32->system[offset + i] = data[i];
            mt32->system_known |= (uint32_t)1 << (offset + i);
        }
        return MH_MT32_WRITTEN;
    case 0x20:
        if (inside(offset, count, DISPLAY_SIZE) || (offset == DISPLAY_RESET && count == 1))
            return MH_MT32_NO_EFFECT;
        return MH_MT32_IGNORED_ADDRESS;
    case 0x40:
        return write_request(mt32, offset, data, count);
    case 0x7f:
        mh_mt32_init(mt32, mt32->unit);
        return MH_MT32_WAS_RESET;
    default:
        return MH_MT32_IGNORED_ADDRESS;
    }
}

static int channel_in_use(const struct mh_mt32 *mt32, uint8_t channel)
{
    unsigned part;

    for (part = 0; part < MH_MT32_PARTS; ++part)
        if (mh_mt32_channel(mt32, part) == channel)
            return 1;
    return 0;
}

enum mh_mt32_result mh_mt32_sysex(struct mh_mt32 *mt32, const uint8_t *message, size_t length)
{
    unsigned sum = 0;
    size_t i;

    if (!mt32 || !message || length < 2 || message[0] != 0xf0 || message[length - 1] != 0xf7)
        return MH_MT32_IGNORED_FRAME;
    for (i = 1; i < length - 1; ++i)
        if (message[i] > 0x7f)
            return MH_MT32_IGNORED_FRAME;
    if (length < HEADER + 1)
        return MH_MT32_IGNORED_LENGTH;
    if (message[1] != 0x41 || message[3] != 0x16)
        return MH_MT32_IGNORED_DEVICE;
    if (message[4] != 0x12)
        return MH_MT32_IGNORED_COMMAND;
    if (length <= FRAME || length > MH_MT32_SYSEX_MAX)
        return MH_MT32_IGNORED_LENGTH;
    if (message[HEADER] == 0x02 ? !channel_in_use(mt32, message[2]) : message[2] != mt32->unit)
        return MH_MT32_IGNORED_DEVICE;
    for (i = HEADER; i < length - 1; ++i)
        sum += message[i];
    if (sum % 128 != 0)
        return MH_MT32_IGNORED_CHECKSUM;
    return write_data(mt32, message[2],
                      ADDRESS(message[HEADER], message[HEADER + 1], message[HEADER + 2]),
                      message + HEADER + 3, length - FRAME);
}
