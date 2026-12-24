/* The MT-32 to General MIDI converter, tested with messages and a tune written
 * for this test from docs/mt32-gm-specification.md. */
#include <midihub/mt32gm.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;

#define CHECK(x) do { ++checks; if (!(x)) { \
    fprintf(stderr, "mt32gm test failed, line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static struct mh_mt32gm gm;
static char output[65536];
static size_t used;
static int sounding[16][128];

/* Every message sent is checked here, and written to output in hexadecimal. */
static void capture(void *user, const uint8_t *message, size_t length)
{
    size_t i;
    unsigned channel = message[0] & 15;

    CHECK(user == &gm);
    CHECK(message[0] >= 0x80 && message[0] < 0xf0);
    CHECK(channel >= 1 && channel <= 9);
    CHECK(length == ((message[0] & 0xf0) == 0xc0 ? 2u : 3u));
    for (i = 1; i < length; ++i)
        CHECK(message[i] < 128);
    if ((message[0] & 0xf0) == 0x90 && message[2])
        ++sounding[channel][message[1]];
    else if ((message[0] & 0xe0) == 0x80)
        sounding[channel][message[1]] = 0;
    for (i = 0; i < length && used + 4 < sizeof(output); ++i)
        used += (size_t)sprintf(output + used, i + 1 < length ? "%02x " : "%02x, ", message[i]);
}

static struct mh_mt32gm_report reports[8];
static unsigned told;

static void tell(void *user, const struct mh_mt32gm_report *report)
{
    CHECK(user == &gm);
    reports[told++ % 8] = *report;
}

static void clear(void)
{
    used = 0;
    output[0] = 0;
    told = 0;
}

static void start(const struct mh_mt32gm_options *options)
{
    memset(sounding, 0, sizeof(sounding));
    mh_mt32gm_init(&gm, options, capture, tell, &gm);
    mh_mt32gm_begin(&gm);
    clear();
}

static int begins(const char *expected)
{
    if (strncmp(output, expected, strlen(expected)) == 0)
        return 1;
    fprintf(stderr, "expected at the start: %s\n     got: %s\n", expected, output);
    return 0;
}

/* Send messages written in hexadecimal and separated by commas; compare all that comes out. */
static int converts(const char *input, const char *expected)
{
    uint8_t message[512];
    size_t length = 0;
    int ok;

    used = 0;
    output[0] = 0;
    for (;;) {
        char *end;
        unsigned long value = strtoul(input, &end, 16);

        if (end != input) {
            message[length++] = (uint8_t)value;
            input = end;
        }
        if (*input == ',' || *input == 0) {
            if (length && mh_mt32gm_message(&gm, message, length) == MH_MT32GM_INVALID)
                return 0;
            length = 0;
            if (*input == 0)
                break;
            ++input;
        }
    }
    if (used >= 2)
        output[used - 2] = 0;
    ok = strcmp(output, expected) == 0;
    if (!ok)
        fprintf(stderr, "expected: %s\n     got: %s\n", expected, output);
    return ok;
}

/* A data set; address as 0x030110 for 03 01 10. */
static enum mh_mt32_result set(uint32_t address, const uint8_t *data, size_t count)
{
    uint8_t message[MH_MT32_SYSEX_MAX] = {0xf0, 0x41, 0x10, 0x16, 0x12};
    unsigned sum = 0;
    size_t i, length = 5;

    message[length++] = (uint8_t)(address >> 16);
    message[length++] = (uint8_t)(address >> 8);
    message[length++] = (uint8_t)address;
    for (i = 0; i < count; ++i)
        message[length++] = data[i];
    for (i = 5; i < length; ++i)
        sum += message[i];
    message[length++] = (uint8_t)((128 - sum % 128) % 128);
    message[length++] = 0xf7;
    clear();
    mh_mt32gm_message(&gm, message, length);
    if (used >= 2)
        output[used - 2] = 0;
    return gm.sysex;
}

static enum mh_mt32_result set1(uint32_t address, uint8_t value)
{
    return set(address, &value, 1);
}

static void tables(void)
{
    static const struct { int number; const char *name; int choice; const char *grade, *reason; } all[] = {
#define MT32_TIMBRE(number, name, choice, grade, reason) {number, name, choice, #grade, reason},
#include "../src/mt32gm_instruments.def"
#undef MT32_TIMBRE
    }, keys[] = {
#define MT32_KEY(key, name, choice, grade, reason) {key, name, choice, #grade, reason},
#include "../src/mt32gm_rhythm.def"
#undef MT32_KEY
    };
    unsigned i, poor = 0;

    CHECK(sizeof(all) / sizeof(all[0]) == 128);
    for (i = 0; i < 128; ++i) {
        CHECK(all[i].number == (int)i + 1);
        CHECK(all[i].choice >= 1 && all[i].choice <= 128);
        CHECK(strlen(all[i].name) > 0 && strlen(all[i].name) <= 11 && strlen(all[i].reason) > 3);
        poor += strcmp(all[i].grade, "POOR") == 0;
        /* Every factory program, through the converter. */
        start(NULL);
        {
            uint8_t change[2] = {0xc1, (uint8_t)i};
            char expected[16];

            CHECK(mh_mt32gm_message(&gm, change, 2) == MH_MT32GM_TAKEN);
            sprintf(expected, "c1 %02x, ", all[i].choice - 1);
            CHECK(strcmp(output, expected) == 0);
        }
        CHECK(converts("91 3c 40", "91 3c 40"));
        CHECK(told == (strcmp(all[i].grade, "POOR") == 0));
    }
    CHECK(poor == 11);
    CHECK(sizeof(keys) / sizeof(keys[0]) == 34);
    for (i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        uint8_t note[3] = {0x99, (uint8_t)keys[i].number, 100};
        char expected[16];

        CHECK(keys[i].choice >= 35 && keys[i].choice <= 81);
        CHECK(i == 0 || keys[i].number > keys[i - 1].number);
        start(NULL);
        mh_mt32gm_message(&gm, note, 3);
        sprintf(expected, "99 %02x 64, ", keys[i].choice);
        CHECK(strcmp(output, expected) == 0);
    }
}

static void power_on(void)
{
    mh_mt32gm_init(&gm, NULL, capture, tell, &gm);
    clear();
    mh_mt32gm_begin(&gm);
    /* Part 1: controllers, slap bass, volume 100, centre, range 2, in tune. */
    CHECK(begins("b1 01 00, b1 0b 7f, b1 40 00, e1 00 40, c1 24, b1 07 64, b1 0a 40, "
                          "b1 65 00, b1 64 00, b1 06 02, b1 26 00, "
                          "b1 65 00, b1 64 01, b1 06 40, b1 26 00, b2 01 00, "));
    CHECK(strstr(output, "b5 0a 64, "));    /* 4 steps right */
    CHECK(strstr(output, "b6 0a 1c, "));    /* 4 steps left */
    CHECK(strstr(output, "b7 0a 7f, "));    /* right */
    CHECK(strstr(output, "b8 0a 01, "));    /* left */
    CHECK(strstr(output, "c9 ") == NULL);
}

static void channel_messages(void)
{
    start(NULL);
    /* Order is kept, and nothing is added. */
    CHECK(converts("91 30 50, b1 01 10, e1 01 41, b1 0b 60, b1 40 7f, 81 30 22, 91 31 01, 91 31 00",
                   "91 30 50, b1 01 10, e1 01 41, b1 0b 60, b1 40 7f, 81 30 22, 91 31 01, 91 31 00"));
    /* No part on channels 1 and 11-16; pressure, bank and other controls unknown. */
    CHECK(converts("90 30 50, 9a 30 50, 9f 30 50, a1 30 50, d1 30, b1 00 01, b1 5b 40, b1 78 00", ""));
    CHECK(converts("f8, fa, fe, ff, f2 00 01, f6", ""));
    /* Pan is mirrored, in 15 positions. */
    CHECK(converts("b1 0a 7f, b1 0a 00, b1 0a 3f, b1 0a 40, b1 0a 08, b1 0a 09, b1 0a 77, b1 0a 76, b1 0a 44",
                   "b1 0a 01, b1 0a 7f, b1 0a 40, b1 0a 40, b1 0a 7f, b1 0a 76, b1 0a 01, b1 0a 0a, b1 0a 37"));
    CHECK(converts("b1 07 7f, b1 07 64, b1 07 00", "b1 07 7f, b1 07 64, b1 07 00"));
    CHECK(converts("b1 79 00", "b1 01 00, b1 0b 7f, b1 40 00, e1 00 40"));
    /* Every mode message means All Notes Off; held notes end one by one. */
    CHECK(converts("91 30 50, 91 34 50, b1 7e 01", "91 30 50, 91 34 50, 81 30 40, 81 34 40, b1 7b 00"));
    CHECK(converts("b1 7b 00", "b1 7b 00"));
    /* Bender range: whole, only when complete, at most 24, and only this parameter. */
    CHECK(converts("b1 06 05", ""));
    CHECK(converts("b1 64 00, b1 65 00, b1 06 0c", "b1 65 00, b1 64 00, b1 06 0c, b1 26 00"));
    CHECK(converts("b1 06 7f", "b1 65 00, b1 64 00, b1 06 18, b1 26 00"));
    CHECK(converts("b1 64 01, b1 06 05", ""));
    /* A factory patch has a range that is not known: back to the option. */
    CHECK(converts("c1 00", "c1 00, b1 65 00, b1 64 00, b1 06 02, b1 26 00"));
}

static void notes(void)
{
    start(NULL);
    CHECK(converts("91 00 40, 81 00 40, 91 0b 40, 81 0b 40, 91 0c 40, 81 0c 40",
                   "91 0c 40, 81 0c 40, 91 17 40, 81 17 40, 91 0c 40, 81 0c 40"));
    CHECK(converts("91 6c 40, 81 6c 40, 91 6d 40, 81 6d 40, 91 7f 40, 81 7f 40",
                   "91 6c 40, 81 6c 40, 91 61 40, 81 61 40, 91 67 40, 81 67 40"));
    /* Key shift +12, set while a note is held: the note off finds the old key. */
    CHECK(converts("91 3c 40", "91 3c 40"));
    CHECK(set1(0x030002, 36) == MH_MT32_WRITTEN && used == 0);
    CHECK(converts("81 3c 40, 91 3c 40", "81 3c 40, 91 48 40"));
    CHECK(set1(0x030002, 24) == MH_MT32_WRITTEN);
    CHECK(converts("91 3c 40, 91 3c 00", "81 48 40, 91 3c 40, 91 3c 00"));
    /* The furthest shifts stay within MIDI. */
    set1(0x030002, 48);
    CHECK(converts("91 6c 40, 81 6c 40", "91 78 40, 81 78 40"));
    set1(0x030002, 0);
    CHECK(converts("91 0c 40, 81 0c 40", "91 00 40, 81 00 40"));
}

static void rhythm(void)
{
    static const uint8_t off = 0;

    start(NULL);
    CHECK(converts("99 2c 40, 89 2c 40", "99 2e 40, 89 2e 40"));
    /* Out of range, without a sound, and what the rhythm part ignores. */
    CHECK(converts("99 17 40, 99 58 40, 99 34 40, 89 34 40, c9 05, b9 0a 00", ""));
    CHECK(converts("b9 07 7f, b9 0b 40, e9 00 40", "b9 07 7f, b9 0b 40, e9 00 40"));
    CHECK(told == 0);
    /* The level of a key, once it has been written: key 38 at 50 %, and silent. */
    CHECK(set1(0x030149, 50) == MH_MT32_WRITTEN);
    CHECK(converts("99 26 64, 99 26 01", "99 26 32, 99 26 01"));
    CHECK(set(0x030149, &off, 1) == MH_MT32_WRITTEN);
    CHECK(converts("99 26 64, 89 26 40", "89 26 40"));
}

static void system_area(void)
{
    static const uint8_t channels[9] = {0, 1, 2, 3, 4, 5, 6, 7, 9};
    static const uint8_t layered[2] = {4, 4};
    unsigned i;

    /* Master volume scales every part. */
    start(NULL);
    CHECK(set1(0x100016, 50) == MH_MT32_WRITTEN);
    CHECK(strcmp(output, "b1 07 32, b2 07 32, b3 07 32, b4 07 32, b5 07 32, "
                         "b6 07 32, b7 07 32, b8 07 32, b9 07 32") == 0);
    CHECK(converts("b1 07 7f", "b1 07 40"));
    CHECK(set1(0x100016, 100) == MH_MT32_WRITTEN);

    /* The second arrangement: input channels 1-8. Output channels stay with the parts. */
    start(NULL);
    CHECK(converts("91 30 40", "91 30 40"));
    CHECK(set(0x10000d, channels, 9) == MH_MT32_WRITTEN);
    CHECK(begins("81 30 40, b1 7b 00, b1 01 00, b1 0b 7f, b1 40 00, e1 00 40, b2 7b 00"));
    CHECK(strstr(output, "b9") == NULL);
    CHECK(converts("90 30 40, 80 30 40, 91 30 40, 98 30 40, 99 26 40",
                   "91 30 40, 81 30 40, 92 30 40, 99 26 40"));

    /* Two parts on one channel remain two sounds, and a part can be off. */
    CHECK(set(0x10000d, layered, 2) == MH_MT32_WRITTEN);
    CHECK(set1(0x100011, 16) == MH_MT32_WRITTEN);
    CHECK(converts("94 40 40", "91 40 40, 92 40 40"));

    /* Reset: held notes end and the state at power-on is sent again. */
    CHECK(set1(0x7f0000, 0) == MH_MT32_WAS_RESET);
    CHECK(begins("81 40 40, b1 7b 00, 82 40 40, b2 7b 00, "));
    CHECK(strstr(output, "c1 24, ") != NULL);
    for (i = 0; i < 128; ++i)
        CHECK(!sounding[1][i] && !sounding[2][i]);
    CHECK(converts("91 40 40", "91 40 40"));
}

static void patches(void)
{
    /* Group B, timbre 9: flute; +2 semitones, -25 cents, range 12. */
    static const uint8_t patch[8] = {1, 8, 26, 25, 12, 0, 1, 0};
    static const uint8_t level_pan[2] = {50, 14};

    start(NULL);
    CHECK(set(0x050000, patch, 8) == MH_MT32_WRITTEN && used == 0);
    CHECK(converts("c1 00", "c1 49, b1 65 00, b1 64 00, b1 06 0c, b1 26 00, "
                            "b1 65 00, b1 64 01, b1 06 30, b1 26 00"));
    CHECK(converts("91 3c 40, 81 3c 00", "91 3e 40, 81 3e 00"));
    CHECK(set(0x030008, level_pan, 2) == MH_MT32_WRITTEN);
    CHECK(strcmp(output, "b1 07 40, b1 0a 01") == 0);
    /* A patch in use, without a program change. */
    CHECK(set(0x030010, patch, 2) == MH_MT32_WRITTEN);
    CHECK(strcmp(output, "c2 49") == 0);
}

static void faults(void)
{
    static const uint8_t bad[][3] = {{0x30, 0x40, 0x40}, {0x91, 0x80, 0x40}, {0x91, 0x40, 0xff}};
    static const uint8_t foreign[] = {0xf0, 0x43, 0x10, 0x01, 0xf7};
    static const uint8_t cut[] = {0xf0, 0x41, 0x10};
    unsigned i;

    start(NULL);
    for (i = 0; i < 3; ++i)
        CHECK(mh_mt32gm_message(&gm, bad[i], 3) == MH_MT32GM_INVALID);
    CHECK(mh_mt32gm_message(&gm, bad[1], 0) == MH_MT32GM_INVALID);
    CHECK(mh_mt32gm_message(&gm, NULL, 3) == MH_MT32GM_INVALID);
    CHECK(mh_mt32gm_message(&gm, (const uint8_t *)"\x91\x40", 2) == MH_MT32GM_INVALID);
    CHECK(mh_mt32gm_message(&gm, foreign, sizeof(foreign)) == MH_MT32GM_IGNORED);
    CHECK(mh_mt32gm_message(&gm, cut, sizeof(cut)) == MH_MT32GM_INVALID);
    CHECK(used == 0 && told == 0);
}

/* Four bars written for this test: a bass, a chord with a bend, and drums. */
static void tune(void)
{
    static const char input[] =
        "c1 42, c2 08, b2 0a 7f, b1 07 5a, "
        "99 24 64, 91 24 60, 92 3c 40, 92 40 40, 92 43 40, 99 2a 40, "
        "81 24 40, 99 26 60, 99 2c 30, 91 2b 60, e2 00 50, 81 2b 40, "
        "99 24 64, 91 29 60, 92 3c 00, 92 40 00, 92 43 00, e2 00 40, 91 29 00, 99 31 7f";
    static const char expected[] =
        "c1 21, c2 10, b2 0a 01, b1 07 5a, "
        "99 24 64, 91 24 60, 92 3c 40, 92 40 40, 92 43 40, 99 2a 40, "
        "81 24 40, 99 26 60, 99 2e 30, 91 2b 60, e2 00 50, 81 2b 40, "
        "99 24 64, 91 29 60, 92 3c 00, 92 40 00, 92 43 00, e2 00 40, 91 29 00, 99 31 7f";

    start(NULL);
    CHECK(converts(input, expected));
    CHECK(told == 0);
}

/* What a program around the core needs when a synthesizer joins late, or input was lost. */
static void again(void)
{
    start(NULL);
    CHECK(converts("c1 30, 91 40 40, 92 41 40", "c1 30, 91 40 40, 92 41 40"));
    clear();
    mh_mt32gm_refresh(&gm);
    CHECK(begins("c1 30, b1 07 64, b1 0a 40, b1 65 00, b1 64 00, b1 06 02, b1 26 00, "
                 "b1 65 00, b1 64 01, b1 06 40, b1 26 00, c2 30, "));
    CHECK(sounding[1][0x40] == 1 && sounding[2][0x41] == 1);
    clear();
    mh_mt32gm_notes_off(&gm);
    CHECK(begins("81 40 40, b1 7b 00, 82 41 40, b2 7b 00, b3 7b 00, "));
    CHECK(sounding[1][0x40] == 0 && sounding[2][0x41] == 0);
}

static void reported(void)
{
    static const uint8_t to_rhythm[2] = {3, 4};
    uint8_t timbre[246] = "Zzyzx     ";
    static const uint8_t patch[2] = {2, 9};
    struct mh_mt32gm_options options = mh_mt32gm_defaults;

    options.instrument = 90;
    start(&options);
    /* POOR: once, when it is played. */
    CHECK(converts("c1 72", "c1 76"));
    CHECK(told == 0);
    CHECK(converts("91 30 40, 91 31 40, c1 72, 91 30 40", "91 30 40, 91 31 40, c1 76, 91 30 40"));
    CHECK(told == 1 && reports[0].kind == MH_MT32GM_POOR && reports[0].number == 115);
    CHECK(reports[0].choice == 119 && reports[0].part == 0);

    /* A custom timbre: the default, once, with its name. Again after new contents. */
    CHECK(set(0x081200, timbre, 246) == MH_MT32_WRITTEN);
    CHECK(set(0x050008, patch, 2) == MH_MT32_WRITTEN);
    CHECK(converts("c1 01, 91 30 40, 81 30 40, c2 01, 92 30 40, c1 00, 91 30 40, c1 01, 91 30 40",
                   "c1 59, 91 30 40, 81 30 40, c2 59, 92 30 40, c1 00, 91 30 40, c1 59, 91 30 40"));
    CHECK(told == 1 && reports[0].kind == MH_MT32GM_CUSTOM_DEFAULT);
    CHECK(strcmp(reports[0].name, "Zzyzx     ") == 0 && reports[0].choice == 90);
    CHECK(set1(0x081214, 50) == MH_MT32_WRITTEN);
    CHECK(converts("c1 01, 91 30 40", "c1 59, 91 30 40"));
    CHECK(told == 1);

    /* A factory timbre changed in place keeps its instrument. */
    CHECK(converts("c3 48", "c3 49"));
    CHECK(set1(0x04036c + 0x13, 50) == MH_MT32_WRITTEN);
    CHECK(converts("93 30 40, 93 32 40", "93 30 40, 93 32 40"));
    CHECK(told == 1 && reports[0].kind == MH_MT32GM_EDITED);
    CHECK(reports[0].number == 73 && reports[0].choice == 74);

    /* A rhythm sound on a part: which one it is, is not known. */
    CHECK(set(0x030040, to_rhythm, 2) == MH_MT32_WRITTEN);
    CHECK(converts("95 30 40, 95 30 40", "95 30 40, 95 30 40"));
    CHECK(told == 1 && reports[0].kind == MH_MT32GM_RHYTHM_SOUND && reports[0].number == 5);

    /* Rhythm keys: r02 on 38 keeps the key's own sound; on 52, which has none, silence.
     * A custom timbre on 40 keeps the key's own sound. */
    CHECK(set1(0x030148, 65) == MH_MT32_WRITTEN);
    CHECK(converts("99 26 40, 99 26 40", "99 26 40, 99 26 40"));
    CHECK(told == 1 && reports[0].kind == MH_MT32GM_RHYTHM_SOUND);
    CHECK(reports[0].key == 38 && reports[0].number == 2 && reports[0].choice == 38);
    CHECK(set1(0x030200, 65) == MH_MT32_WRITTEN);
    CHECK(converts("99 34 40, 89 34 40", ""));
    CHECK(told == 1 && reports[0].key == 52 && reports[0].choice == 0);
    CHECK(set1(0x030150, 9) == MH_MT32_WRITTEN);
    CHECK(converts("99 28 40, 99 28 40", "99 28 40, 99 28 40"));
    CHECK(told == 1 && reports[0].kind == MH_MT32GM_CUSTOM_DEFAULT && reports[0].choice == 40);

    /* Without anybody to tell. */
    mh_mt32gm_init(&gm, NULL, capture, NULL, &gm);
    mh_mt32gm_begin(&gm);
    CHECK(converts("c1 72, 91 30 40", "c1 76, 91 30 40"));
}

/* Load timbre 1 with a name, play it on part 1 and on the rhythm key 52, which has no sound of
 * its own, and compare both choices. */
static void named(const char *name, enum mh_mt32gm_kind kind, unsigned instrument,
                  enum mh_mt32gm_kind key_kind, unsigned key)
{
    uint8_t timbre[246] = {0};
    static const uint8_t patch[2] = {2, 0};
    char expected[32], padded[11];

    sprintf(padded, "%-10s", name);
    memcpy(timbre, padded, 10);
    start(NULL);
    set(0x080000, timbre, sizeof(timbre));
    set(0x030000, patch, 2);
    set1(0x030200, 0);
    clear();
    CHECK(converts("91 40 40, 91 41 40", "91 40 40, 91 41 40"));
    CHECK(told == 1 && reports[0].kind == kind && reports[0].choice == instrument);
    CHECK(strcmp(reports[0].name, padded) == 0 && reports[0].number == 0);
    CHECK(gm.sent[0].instrument == (int)instrument);
    sprintf(expected, "99 %02x 40", key);
    CHECK(converts("99 34 40", key ? expected : ""));
    CHECK(told == 2 && reports[1].kind == key_kind && reports[1].choice == key);
}

static void custom_names(void)
{
    static const struct {
        const char *word[2];
        int instrument, key;
    } rules[] = {
#define MT32_WORDS(first, second, instrument, key) {{first, second}, instrument, key},
#include "../src/mt32gm_names.def"
#undef MT32_WORDS
    };
    const enum mh_mt32gm_kind name = MH_MT32GM_CUSTOM_NAME, words = MH_MT32GM_CUSTOM_WORDS,
                              none = MH_MT32GM_CUSTOM_DEFAULT;
    static const uint8_t half[5] = "Flute";
    unsigned i, j;

    for (i = 0; i < sizeof(rules) / sizeof(rules[0]); ++i) {
        CHECK(rules[i].instrument >= 1 && rules[i].instrument <= 128);
        CHECK(rules[i].key == 0 || (rules[i].key >= 35 && rules[i].key <= 81));
        CHECK(rules[i].word[0][0] && strlen(rules[i].word[0]) + strlen(rules[i].word[1]) < 32);
        for (j = 0; j < i; ++j)
            CHECK(strcmp(rules[i].word[0], rules[j].word[0]) || strcmp(rules[i].word[1], rules[j].word[1]));
    }

    named("Str Sect 2", name, 50, none, 0);
    named("STRSECT2", name, 50, none, 0);
    named("Str Sect 7", name, 49, none, 0);
    named("My Trumpet", words, 57, none, 0);
    named("BigTrumpet", words, 57, none, 0);
    named("Trumpeter", none, 1, none, 0);          /* only whole words */
    named("BassDrum", words, 117, words, 36);      /* two words before one: not a bass */
    named("BASSDRUM", words, 117, words, 36);
    named("Fat Snare3", words, 119, words, 38);
    named("OpenHi Hat", words, 119, name, 46);     /* the name of a rhythm sound */
    named("Open Hat", words, 119, words, 46);
    named("Hand Clap", words, 119, name, 39);
    named("Low Tom", words, 118, words, 41);
    named("FluteHarp", none, 1, none, 0);          /* they disagree */
    named("Glimmer", none, 1, none, 0);
    named("12 34 !!", none, 1, none, 0);
    named("", none, 1, none, 0);

    /* A name that has not arrived whole tells nothing; the factory sound below remains. */
    start(NULL);
    CHECK(set(0x040000, half, 5) == MH_MT32_WRITTEN && used == 0);
    CHECK(converts("91 40 40", "91 40 40"));
    CHECK(told == 1 && reports[0].kind == MH_MT32GM_EDITED && reports[0].choice == 37);
    /* The rest arrives: the part changes at once. */
    CHECK(set(0x040005, (const uint8_t *)"     ", 5) == MH_MT32_WRITTEN);
    CHECK(strcmp(output, "c1 49") == 0);
}

static uint32_t seed = 7;

static unsigned any(unsigned limit)
{
    seed = seed * 1103515245u + 12345u;
    return (seed >> 16) % limit;
}

/* Whatever comes in, only valid messages go out (see capture), and no note hangs at the end. */
static void random_stream(void)
{
    static const uint32_t areas[] = {0x030000, 0x030100, 0x030200, 0x040000, 0x050000, 0x080000, 0x100000};
    unsigned round, i, j;

    for (round = 0; round < 200; ++round) {
        start(NULL);
        for (i = 0; i < 400; ++i) {
            uint8_t data[24];

            used = 0;
            if (any(4) == 0) {
                for (j = 0; j < sizeof(data); ++j)
                    data[j] = (uint8_t)any(128);
                set(areas[any(7)] + any(any(2) ? 128 : 24), data, 1 + any(sizeof(data)));
            } else {
                data[0] = (uint8_t)(0x80 + any(112));
                data[1] = (uint8_t)any(128);
                data[2] = (uint8_t)any(128);
                mh_mt32gm_message(&gm, data, (data[0] & 0xe0) == 0xc0 ? 2 : 3);
            }
        }
        used = 0;
        mh_mt32gm_end(&gm);
        for (i = 0; i < 16; ++i)
            for (j = 0; j < 128; ++j)
                CHECK(sounding[i][j] == 0);
    }
}

int main(void)
{
    tables();
    power_on();
    channel_messages();
    notes();
    rhythm();
    system_area();
    patches();
    faults();
    tune();
    again();
    reported();
    custom_names();
    random_stream();
    printf("mt32gm: %u checks passed\n", checks);
    return 0;
}
