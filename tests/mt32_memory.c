/* The copy of the MT-32's memory, tested with SysEx messages written for this
 * test from docs/mt32-gm-specification.md. */
#include <midihub/mt32.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;

#define CHECK(x) do { ++checks; if (!(x)) { \
    fprintf(stderr, "mt32 memory test failed, line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static struct mh_mt32 mt32, before;

/* The message is in a block of its own size, so that a sanitizer sees any read beyond it. */
static enum mh_mt32_result send(const uint8_t *message, size_t length)
{
    uint8_t *copy = malloc(length ? length : 1);
    enum mh_mt32_result result;

    if (!copy)
        exit(1);
    if (length)
        memcpy(copy, message, length);
    memcpy(&before, &mt32, sizeof(mt32));
    result = mh_mt32_sysex(&mt32, copy, length);
    if (result >= MH_MT32_NO_EFFECT)
        CHECK(memcmp(&before, &mt32, sizeof(mt32)) == 0);
    free(copy);
    return result;
}

static size_t build(uint8_t *out, uint8_t device, uint32_t address, const uint8_t *data, size_t count)
{
    size_t length = 0, i;
    unsigned sum = 0;

    out[length++] = 0xf0;
    out[length++] = 0x41;
    out[length++] = device;
    out[length++] = 0x16;
    out[length++] = 0x12;
    out[length++] = (uint8_t)(address >> 16);
    out[length++] = (uint8_t)(address >> 8);
    out[length++] = (uint8_t)address;
    for (i = 0; i < count; ++i)
        out[length++] = data[i];
    for (i = 5; i < length; ++i)
        sum += out[i];
    out[length++] = (uint8_t)((128 - sum % 128) % 128);
    out[length++] = 0xf7;
    return length;
}

/* address is written as in the manual: 0x030110 is 03 01 10. */
static enum mh_mt32_result set_as(uint8_t device, uint32_t address, const uint8_t *data, size_t count)
{
    uint8_t message[2048];

    return send(message, build(message, device, address, data, count));
}

static enum mh_mt32_result set(uint32_t address, const uint8_t *data, size_t count)
{
    return set_as(0x10, address, data, count);
}

static void power_on(void)
{
    static const uint8_t patches[8] = {68, 48, 95, 78, 41, 3, 110, 122};
    char name[MH_MT32_NAME_SIZE + 1];
    unsigned i;

    mh_mt32_init(&mt32, MH_MT32_DEFAULT_UNIT);
    for (i = 0; i < 8; ++i) {
        CHECK(mt32.timbre_in_use[i].factory == patches[i]);
        CHECK(mh_mt32_channel(&mt32, i) == i + 1);
        CHECK(!mh_mt32_timbre_received(&mt32.timbre_in_use[i]));
        CHECK(!mh_mt32_timbre_name(&mt32.timbre_in_use[i], name) && name[0] == 0);
    }
    CHECK(mh_mt32_channel(&mt32, MH_MT32_RHYTHM_PART) == 9);
    CHECK(mh_mt32_channel(&mt32, 9) == MH_MT32_NO_CHANNEL);
    CHECK(mt32.patch_in_use[5][MH_MT32_PAN] == 11);
    CHECK(!(mt32.patch_in_use_known[0] & 1u << MH_MT32_BENDER));
}

/* The byte strings printed in Roland's manuals. */
static void manual_examples(void)
{
    static const uint8_t reserve[] = {      /* CM-32L, p. 29 */
        0xf0, 0x41, 0x10, 0x16, 0x12, 0x10, 0x00, 0x04, 0x08, 0x0a,
        0, 0, 0, 0, 0, 0, 0x08, 0x52, 0xf7
    };
    static const uint8_t patch_write[] = {  /* MT-32 MIDI Implementation, p. 13 */
        0xf0, 0x41, 0x10, 0x16, 0x12, 0x40, 0x01, 0x04, 0x4b, 0x00, 0x70, 0xf7
    };
    static const uint8_t request[] = {      /* the same, p. 11 */
        0xf0, 0x41, 0x10, 0x16, 0x11, 0x04, 0x01, 0x76, 0x00, 0x01, 0x76, 0x0e, 0xf7
    };
    uint8_t misprint[sizeof(reserve)];

    mh_mt32_init(&mt32, MH_MT32_DEFAULT_UNIT);
    CHECK(send(reserve, sizeof(reserve)) == MH_MT32_WRITTEN);
    CHECK(mt32.system[4] == 8 && mt32.system[5] == 10 && mt32.system[12] == 8);
    CHECK(mh_mt32_channel(&mt32, 0) == 1);
    memcpy(misprint, reserve, sizeof(reserve));
    misprint[17] = 0x66;                    /* as printed in the MT-32's, p. 12 */
    CHECK(send(misprint, sizeof(misprint)) == MH_MT32_IGNORED_CHECKSUM);
    CHECK(send(patch_write, sizeof(patch_write)) == MH_MT32_WRITTEN);
    /* Part 3 has patch 96 at power-on: group B, timbre 32. */
    CHECK(mt32.patch[75][MH_MT32_GROUP] == 1 && mt32.patch[75][MH_MT32_NUMBER] == 31);
    CHECK(send(request, sizeof(request)) == MH_MT32_IGNORED_COMMAND);
}

static void areas(void)
{
    static const uint8_t patch[8] = {2, 5, 12, 60, 7, 1, 1, 0};
    static const uint8_t key[4] = {5, 90, 14, 0};
    static const uint8_t letters[21] = "Hello from the test.";
    uint8_t timbre[256];
    char name[MH_MT32_NAME_SIZE + 1];
    uint8_t value;
    uint32_t id;
    unsigned i;

    mh_mt32_init(&mt32, MH_MT32_DEFAULT_UNIT);
    for (i = 0; i < sizeof(timbre); ++i)
        timbre[i] = (uint8_t)(i % 101);
    memcpy(timbre, "MyOwnSound", 10);

    /* Timbre memory, 6th and last. */
    CHECK(set(0x080a00, timbre, 246) == MH_MT32_WRITTEN);
    CHECK(memcmp(mt32.timbre[5].data, timbre, 246) == 0);
    CHECK(mh_mt32_timbre_name(&mt32.timbre[5], name) && strcmp(name, "MyOwnSound") == 0);
    CHECK(!mh_mt32_timbre_received(&mt32.timbre[4]) && !mh_mt32_timbre_received(&mt32.timbre[6]));
    CHECK(set(0x087e00, timbre, 246) == MH_MT32_WRITTEN);
    CHECK(mt32.timbre[63].data[245] == timbre[245]);
    CHECK(set(0x087f75, timbre, 1) == MH_MT32_WRITTEN);
    CHECK(mt32.timbre[63].data[245] == timbre[0]);

    /* A patch that uses it, chosen by a program change. */
    CHECK(set(0x050018, patch, 8) == MH_MT32_WRITTEN);
    CHECK(mt32.timbre_in_use[1].factory == 48);
    mh_mt32_select_patch(&mt32, 1, 3);
    CHECK(memcmp(mt32.patch_in_use[1], patch, 7) == 0);
    CHECK(mt32.patch_in_use[1][MH_MT32_LEVEL] == 79);
    CHECK(mt32.timbre_in_use[1].factory == MH_MT32_NOT_FACTORY);
    CHECK(mt32.timbre_in_use[1].id == mt32.timbre[5].id);
    CHECK(memcmp(mt32.timbre_in_use[1].data, timbre, 246) == 0);
    CHECK(mt32.patch_in_use_known[1] & 1u << MH_MT32_BENDER);
    CHECK(set(0x050778, patch, 8) == MH_MT32_WRITTEN && mt32.patch[127][1] == 5);
    mh_mt32_select_patch(&mt32, 8, 0);
    mh_mt32_select_patch(&mt32, 0, 128);
    CHECK(mt32.timbre_in_use[0].factory == 68);

    /* The patch in use, directly. A level alone does not load the timbre again. */
    CHECK(set(0x030010, patch, 2) == MH_MT32_WRITTEN);
    id = mt32.timbre_in_use[1].id;
    CHECK(set(0x040176, timbre, 1) == MH_MT32_WRITTEN);
    CHECK(mt32.timbre_in_use[1].id != id);
    value = 33;
    CHECK(set(0x030018, &value, 1) == MH_MT32_WRITTEN);
    CHECK(mt32.patch_in_use[1][MH_MT32_LEVEL] == 33 && mt32.timbre_in_use[1].id != id);

    /* Rhythm: the first key, the last key, and patches in use running on into it. */
    CHECK(set(0x030110, key, 4) == MH_MT32_WRITTEN && memcmp(mt32.rhythm[0], key, 4) == 0);
    CHECK(set(0x03030c, key, 4) == MH_MT32_WRITTEN && memcmp(mt32.rhythm[63], key, 4) == 0);
    CHECK(mt32.rhythm_known[63] == 15 && mt32.rhythm_known[62] == 0);
    CHECK(set(0x03010f, key, 2) == MH_MT32_WRITTEN);
    CHECK(mt32.patch_in_use[8][15] == 5 && mt32.rhythm[0][0] == 90);

    /* Timbres in use: the last part, and two parts in one message. */
    CHECK(set(0x040d3a, timbre, 246) == MH_MT32_WRITTEN);
    CHECK(memcmp(mt32.timbre_in_use[7].data, timbre, 246) == 0);
    CHECK(mh_mt32_timbre_factory(&mt32.timbre_in_use[7]) == MH_MT32_NOT_FACTORY);
    CHECK(set(0x040175, timbre, 2) == MH_MT32_WRITTEN);
    CHECK(mt32.timbre_in_use[0].data[245] == 'M' && mt32.timbre_in_use[1].data[0] == 'y');
    CHECK(mh_mt32_timbre_factory(&mt32.timbre_in_use[0]) == 68);

    /* The timbre in use by channel: part 3 is on channel 4, device 3. */
    CHECK(set_as(3, 0x020000, timbre, 246) == MH_MT32_WRITTEN);
    CHECK(memcmp(mt32.timbre_in_use[2].data, timbre, 246) == 0);
    CHECK(set_as(0, 0x020000, timbre, 246) == MH_MT32_IGNORED_DEVICE);

    /* Channels, the display and the reset. */
    value = 16;
    CHECK(set(0x10000d, &value, 1) == MH_MT32_WRITTEN);
    CHECK(mh_mt32_channel(&mt32, 0) == MH_MT32_NO_CHANNEL);
    CHECK(set(0x200000, letters, 20) == MH_MT32_NO_EFFECT);
    CHECK(set(0x200100, &value, 1) == MH_MT32_NO_EFFECT);
    CHECK(set(0x7f0000, &value, 1) == MH_MT32_WAS_RESET);
    CHECK(mh_mt32_channel(&mt32, 0) == 1 && !mh_mt32_timbre_received(&mt32.timbre[5]));
}

static void write_requests(void)
{
    static const uint8_t to_seven[2] = {7, 0}, not_zero[2] = {7, 1}, too_high[2] = {64, 0};
    uint8_t name[10];

    mh_mt32_init(&mt32, MH_MT32_DEFAULT_UNIT);
    memcpy(name, "Edited    ", 10);
    CHECK(set(0x040000, name, 10) == MH_MT32_WRITTEN);
    CHECK(set(0x400000, to_seven, 2) == MH_MT32_WRITTEN);
    CHECK(memcmp(mt32.timbre[7].data, name, 10) == 0 && mt32.timbre[7].factory == 68);
    CHECK(set(0x400000, not_zero, 2) == MH_MT32_IGNORED_ADDRESS);
    CHECK(set(0x400000, too_high, 2) == MH_MT32_IGNORED_ADDRESS);
    CHECK(set(0x400000, to_seven, 1) == MH_MT32_IGNORED_LENGTH);
    CHECK(set(0x400001, to_seven, 2) == MH_MT32_IGNORED_ADDRESS);
    CHECK(set(0x400010, to_seven, 2) == MH_MT32_IGNORED_ADDRESS);
    CHECK(set(0x400110, to_seven, 2) == MH_MT32_IGNORED_ADDRESS);
    CHECK(set(0x401000, to_seven, 1) == MH_MT32_IGNORED_ADDRESS);
}

static void faults(void)
{
    /* Addresses outside every area, most of them just after one. Then the last address of
     * each area with two bytes. */
    static const uint32_t outside[] = {
        0x000000, 0x010000, 0x030310, 0x040f30, 0x050800, 0x060000, 0x070000,
        0x090000, 0x100017, 0x110000, 0x200014, 0x210000, 0x410000, 0x7e0000, 0x080176
    };
    static const uint32_t last[] = {0x03030f, 0x040f2f, 0x05077f, 0x087f7f, 0x100016, 0x200013};
    uint8_t message[2048], damaged[2048], data[600];
    size_t length, i;
    unsigned value, sum;

    mh_mt32_init(&mt32, MH_MT32_DEFAULT_UNIT);
    for (i = 0; i < sizeof(data); ++i)
        data[i] = (uint8_t)(i % 90 + 1);
    for (i = 0; i < sizeof(outside) / sizeof(outside[0]); ++i)
        CHECK(set(outside[i], data, 1) == MH_MT32_IGNORED_ADDRESS);
    for (i = 0; i < sizeof(last) / sizeof(last[0]); ++i)
        CHECK(set(last[i], data, 2) == MH_MT32_IGNORED_ADDRESS);
    CHECK(set_as(1, 0x020176, data, 1) == MH_MT32_IGNORED_ADDRESS);
    CHECK(set_as(1, 0x020175, data, 2) == MH_MT32_IGNORED_ADDRESS);

    /* Unused addresses only, and passing over them into the next timbre. */
    CHECK(set(0x080176, data, 10) == MH_MT32_IGNORED_ADDRESS);
    CHECK(set(0x080176, data, 11) == MH_MT32_WRITTEN);
    CHECK(mt32.timbre[1].data[0] == data[10] && !mh_mt32_timbre_received(&mt32.timbre[0]));

    /* The longest message, one more, many more, none. */
    CHECK(set(0x050000, data, 256) == MH_MT32_WRITTEN);
    CHECK(set(0x050000, data, 257) == MH_MT32_IGNORED_LENGTH);
    CHECK(set(0x050000, data, 600) == MH_MT32_IGNORED_LENGTH);
    CHECK(set(0x050000, data, 0) == MH_MT32_IGNORED_LENGTH);

    /* Cut at every length; then the same with an f7 put at the end. By chance, a cut message can
     * have a correct sum: then it is a correct, shorter message. */
    length = build(message, 0x10, 0x080000, data, 246);
    for (i = 0; i < length; ++i) {
        CHECK(send(message, i) == MH_MT32_IGNORED_FRAME);
        if (i == 0)
            continue;
        memcpy(damaged, message, i);
        damaged[i - 1] = 0xf7;
        for (sum = 0, value = 5; value + 1 < i; ++value)
            sum += damaged[value];
        CHECK((send(damaged, i) == MH_MT32_WRITTEN) == (i > 10 && sum % 128 == 0));
    }
    CHECK(mh_mt32_sysex(&mt32, NULL, 0) == MH_MT32_IGNORED_FRAME);
    CHECK(mh_mt32_sysex(NULL, message, length) == MH_MT32_IGNORED_FRAME);

    /* Every other value in every place of a short message. */
    length = build(message, 0x10, 0x100016, data, 1);
    for (i = 0; i < length; ++i)
        for (value = 0; value < 256; ++value) {
            if (value == message[i])
                continue;
            memcpy(damaged, message, length);
            damaged[i] = (uint8_t)value;
            CHECK(send(damaged, length) >= MH_MT32_IGNORED_FRAME);
        }
    CHECK(send(message, length) == MH_MT32_WRITTEN);
    CHECK(set_as(0x11, 0x100016, data, 1) == MH_MT32_IGNORED_DEVICE);
}

static uint32_t seed = 1;

static unsigned any(unsigned limit)
{
    seed = seed * 1103515245u + 12345u;
    return (seed >> 16) % limit;
}

/* Correct checksums at any address, so that the area checks are reached. Every byte of an
 * accepted message is looked up through an address map written separately from the code. */
static void random_messages(void)
{
    static const uint8_t areas[] = {2, 3, 4, 5, 8, 0x10, 0x20, 0x40};
    uint8_t data[300];
    unsigned round, accepted = 0;

    mh_mt32_init(&mt32, MH_MT32_DEFAULT_UNIT);
    for (round = 0; round < 40000; ++round) {
        uint8_t area = areas[any(sizeof(areas))];
        size_t count = any(4) ? any(20) : any(300);
        unsigned high = any(3) ? any(16) : any(128), low = any(128);
        uint8_t device = area == 2 ? (uint8_t)any(16) : 0x10;
        size_t i;

        for (i = 0; i < count; ++i)
            data[i] = (uint8_t)any(128);
        if (set_as(device, (uint32_t)area << 16 | high << 8 | low, data, count) != MH_MT32_WRITTEN)
            continue;
        ++accepted;
        for (i = 0; i < count; ++i) {
            size_t at = high * 128 + low + i;

            if (area == 5)
                CHECK(mt32.patch[at >> 3][at & 7] == data[i]);
            else if (area == 8 && (at & 255) < 246)
                CHECK(mt32.timbre[at >> 8].data[at & 255] == data[i]);
            else if (area == 4)
                CHECK(mt32.timbre_in_use[at / 246].data[at % 246] == data[i]);
            else if (area == 0x10)
                CHECK(mt32.system[at] == data[i]);
            else if (area == 3 && at >= 144)
                CHECK(mt32.rhythm[(at - 144) >> 2][(at - 144) & 3] == data[i]);
            else if (area == 3)
                CHECK(mt32.patch_in_use[at >> 4][at & 15] == data[i]);
        }
    }
    CHECK(accepted > 5000);
}

int main(void)
{
    power_on();
    manual_examples();
    areas();
    write_requests();
    faults();
    random_messages();
    printf("mt32 memory: %u checks passed\n", checks);
    return 0;
}
