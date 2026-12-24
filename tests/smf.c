#include <midihub/smf.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr, "smf test failed, line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static struct mh_smf smf;
static struct mh_smf_event event;
static uint8_t sysex[4096];

static const uint8_t song[] = {
    'M','T','h','d', 0,0,0,6, 0,1, 0,2, 0,96,
    'M','T','r','k', 0,0,0,23,
    0, 0xff,0x51,3, 0x0f,0x42,0x40,          /* a quarter is one second */
    96, 0xff,0x51,3, 0x07,0xa1,0x20,         /* then half of one */
    0, 0xff,0x01,1, 'x',
    0, 0xff,0x2f,0,
    'M','T','r','k', 0,0,0,35,
    0, 0xf0,3, 0x41,0x10,0xf7,
    0, 0xc1,87,
    48, 0x91,60,100,
    48, 62,90,                               /* running status */
    96, 0xf0,2, 1,2,                         /* a SysEx in two parts */
    0, 0xf7,2, 3,0xf7,
    0x81,0x40, 0x81,60,0,
    0, 0xff,0x2f,0
};

static void expect(uint64_t time, const uint8_t *message, size_t length)
{
    CHECK(mh_smf_next(&smf, &event) == MH_SMF_EVENT);
    CHECK(event.microseconds == time);
    CHECK(event.length == length && memcmp(event.message, message, length) == 0);
}

static void whole(void)
{
    CHECK(mh_smf_open(&smf, song, sizeof(song), sysex) == 0);
    expect(0, (const uint8_t[]){0xf0, 0x41, 0x10, 0xf7}, 4);
    expect(0, (const uint8_t[]){0xc1, 87}, 2);
    expect(500000, (const uint8_t[]){0x91, 60, 100}, 3);
    expect(1000000, (const uint8_t[]){0x91, 62, 90}, 3);
    expect(1500000, (const uint8_t[]){0xf0, 1, 2, 3, 0xf7}, 5);
    expect(2500000, (const uint8_t[]){0x81, 60, 0}, 3);
    CHECK(mh_smf_next(&smf, &event) == MH_SMF_END);
    CHECK(mh_smf_next(&smf, &event) == MH_SMF_END && event.microseconds == 2500000);
}

/* Read from memory of exactly its size, so that the sanitizer sees any step outside. */
static void read_all(const uint8_t *from, size_t size)
{
    uint8_t *file = malloc(size ? size : 1), *buffer = malloc(size ? size : 1);
    enum mh_smf_result result = MH_SMF_EVENT;
    unsigned events = 0;

    CHECK(file && buffer);
    memcpy(file, from, size);
    if (mh_smf_open(&smf, file, size, buffer) == 0)
        while ((result = mh_smf_next(&smf, &event)) == MH_SMF_EVENT)
            CHECK(event.length >= 2 && event.message[0] >= 0x80 && ++events <= size);
    free(file);
    free(buffer);
}

int main(void)
{
    uint8_t copy[sizeof(song)];
    unsigned long i;
    uint32_t random = 1;

    whole();
    for (i = 0; i <= sizeof(song); ++i)
        read_all(song, i);
    for (i = 0; i < 200000; ++i) {
        unsigned changes = 1 + i % 4;

        memcpy(copy, song, sizeof(song));
        while (changes--) {
            random = random * 1664525 + 1013904223;
            copy[(random >> 8) % sizeof(song)] = (uint8_t)(random >> 24);
        }
        read_all(copy, sizeof(copy));
    }
    memcpy(copy, song, sizeof(song));
    copy[9] = 2;
    CHECK(mh_smf_open(&smf, copy, sizeof(copy), sysex) != 0);       /* format 2: separate songs */
    copy[9] = 1;
    copy[12] = 0xe7;                                                /* 25 frames of 40 parts: 1 ms */
    copy[13] = 40;
    CHECK(mh_smf_open(&smf, copy, sizeof(copy), sysex) == 0);
    for (i = 0; i < 3; ++i)
        CHECK(mh_smf_next(&smf, &event) == MH_SMF_EVENT);
    CHECK(event.microseconds == 48000);
    whole();
    printf("smf: %lu checks passed\n", checks);
    return 0;
}
