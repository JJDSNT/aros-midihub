#include <midihub/mt32gm.h>

#include <string.h>

/* Section numbers are those of docs/mt32-gm-specification.md. */

#define FACTORY_TIMBRES 128
#define CENTRE 7

enum grade { SAME, NEAR, POOR };

struct entry {
    uint8_t choice;
    uint8_t grade;
};

const struct mh_mt32gm_options mh_mt32gm_defaults = {MH_MT32_DEFAULT_UNIT, 2, 1};

/* Sections 5 and 6. The tables start at 0, their numbers at 1 and 24. */
static const struct entry instruments[FACTORY_TIMBRES] = {
#define MT32_TIMBRE(number, name, choice, grade, reason) [(number) - 1] = {choice, grade},
#include "mt32gm_instruments.def"
#undef MT32_TIMBRE
};

static const struct entry rhythm_keys[MH_MT32_KEYS] = {
#define MT32_KEY(key, name, choice, grade, reason) [(key) - MH_MT32_FIRST_KEY] = {choice, grade},
#include "mt32gm_rhythm.def"
#undef MT32_KEY
};

struct named {
    const char *name;
    uint8_t choice;
};

static const struct named instrument_names[] = {
#define MT32_TIMBRE(number, name, choice, grade, reason) {name, choice},
#include "mt32gm_instruments.def"
#undef MT32_TIMBRE
};

static const struct named key_names[] = {
#define MT32_KEY(key, name, choice, grade, reason) {name, choice},
#include "mt32gm_rhythm.def"
#undef MT32_KEY
};

/* Section 7, rule 2. */
static const struct words {
    const char *word[2];
    uint8_t instrument, key;
} word_rules[] = {
#define MT32_WORDS(first, second, instrument, key) {{first, second}, instrument, key},
#include "mt32gm_names.def"
#undef MT32_WORDS
};

#define COUNT(array) (sizeof(array) / sizeof((array)[0]))

static unsigned at_most(unsigned value, unsigned limit)
{
    return value < limit ? value : limit;
}

/* Section 1: parts 1-8 play on channels 2-9 and the rhythm part on 10. */
static void send3(struct mh_mt32gm *gm, unsigned part, unsigned status, unsigned a, unsigned b)
{
    uint8_t message[3];

    message[0] = (uint8_t)(status | (part + 1));
    message[1] = (uint8_t)a;
    message[2] = (uint8_t)b;
    gm->send(gm->user, message, sizeof(message));
}

static void send_parameter(struct mh_mt32gm *gm, unsigned part, unsigned number, unsigned value)
{
    send3(gm, part, 0xb0, 101, 0);
    send3(gm, part, 0xb0, 100, number);
    send3(gm, part, 0xb0, 6, value >> 7);
    send3(gm, part, 0xb0, 38, value & 127);
}

/* ---- the choice of a sound ---- */

static int is_upper(char c) { return c >= 'A' && c <= 'Z'; }
static int is_lower(char c) { return c >= 'a' && c <= 'z'; }
static int is_digit(char c) { return c >= '0' && c <= '9'; }
static char lower(char c) { return is_upper(c) ? (char)(c - 'A' + 'a') : c; }

/* Equal, without regard to case, spaces and signs, and to digits unless they are wanted. */
static int same_name(const char *a, const char *b, int digits)
{
    for (;;) {
        while (*a && !is_upper(*a) && !is_lower(*a) && !(digits && is_digit(*a)))
            ++a;
        while (*b && !is_upper(*b) && !is_lower(*b) && !(digits && is_digit(*b)))
            ++b;
        if (lower(*a) != lower(*b))
            return 0;
        if (!*a)
            return 1;
        ++a;
        ++b;
    }
}

/* Whether word, in small letters, is a word of name. A word ends where the letters end, or
 * where a small letter is followed by a capital one: BassDrum has two. */
static int has_word(const char *name, const char *word)
{
    size_t length = strlen(word), i;

    while (*name) {
        size_t end = 0;

        while (is_upper(name[end]) || is_lower(name[end])) {
            ++end;
            if (is_lower(name[end - 1]) && is_upper(name[end]))
                break;
        }
        if (end == length) {
            for (i = 0; i < end && lower(name[i]) == word[i]; ++i)
                ;
            if (i == end)
                return 1;
        }
        name += end ? end : 1;
    }
    return 0;
}

static int fits(const char *name, const struct words *rule)
{
    char joined[32];

    if (has_word(name, rule->word[0]) && (!rule->word[1][0] || has_word(name, rule->word[1])))
        return 1;
    strcpy(joined, rule->word[0]);
    strcat(joined, rule->word[1]);
    return same_name(name, joined, 0);
}

/* Section 7, rules 1 and 2, for a part or for a rhythm key. Returns 0 when the name tells nothing. */
static int choose_by_name(const char *name, int key, struct mh_mt32gm_choice *result)
{
    const struct named *names = key ? key_names : instrument_names;
    size_t count = key ? COUNT(key_names) : COUNT(instrument_names);
    int digits, words;
    size_t i;

    if (same_name(name, "", 0))
        return 0;
    result->kind = MH_MT32GM_CUSTOM_NAME;
    for (digits = 1; digits >= 0; --digits)
        for (i = 0; i < count; ++i)
            if (same_name(name, names[i].name, digits)) {
                result->choice = names[i].choice;
                return 1;
            }
    result->kind = MH_MT32GM_CUSTOM_WORDS;
    for (words = 2; words > 0; --words) {
        unsigned found = 0;

        for (i = 0; i < COUNT(word_rules); ++i) {
            const struct words *rule = &word_rules[i];
            unsigned choice = key ? rule->key : rule->instrument;

            if (choice == 0 || (rule->word[1][0] ? 2 : 1) != words || !fits(name, rule))
                continue;
            if (found && found != choice)
                return 0;           /* they disagree: nothing is certain enough */
            found = choice;
        }
        if (found) {
            result->choice = (uint8_t)found;
            return 1;
        }
    }
    return 0;
}

/* The same from what was found before. choice is 0 when the name tells nothing. */
static const struct mh_mt32gm_choice *name_choice(struct mh_mt32gm_choice *kept,
                                                  const struct mh_mt32_timbre *timbre, int key)
{
    char name[MH_MT32_NAME_SIZE + 1];

    if (kept->id != timbre->id + 1) {
        kept->id = timbre->id + 1;
        if (!mh_mt32_timbre_name(timbre, name) || !choose_by_name(name, key, kept))
            kept->choice = 0;
    }
    return kept;
}

/* The instrument for the part's timbre; report->kind only counts when it returns nonzero. */
static int choose_instrument(struct mh_mt32gm *gm, unsigned part,
                             struct mh_mt32gm_report *report)
{
    const struct mh_mt32_timbre *timbre = &gm->mt32.timbre_in_use[part];
    const struct mh_mt32gm_choice *found;
    int factory = mh_mt32_timbre_factory(timbre);

    memset(report, 0, sizeof(*report));
    report->part = part;
    report->choice = gm->options.instrument;
    if (factory >= MH_MT32_FACTORY_RHYTHM && !mh_mt32_timbre_received(timbre)) {
        report->kind = MH_MT32GM_RHYTHM_SOUND;
        report->number = (unsigned)(factory - MH_MT32_FACTORY_RHYTHM) + 1;
        return 1;
    }
    if (factory >= 0 && factory < MH_MT32_FACTORY_RHYTHM) {
        report->number = (unsigned)factory + 1;
        report->choice = instruments[factory].choice;
        report->kind = MH_MT32GM_POOR;
        if (!mh_mt32_timbre_received(timbre))
            return instruments[factory].grade == POOR;
    }
    mh_mt32_timbre_name(timbre, report->name);
    found = name_choice(&gm->part_choice[part], timbre, 0);
    if (found->choice) {
        report->kind = (enum mh_mt32gm_kind)found->kind;
        report->choice = found->choice;
    } else {
        report->kind = factory >= 0 ? MH_MT32GM_EDITED : MH_MT32GM_CUSTOM_DEFAULT;
    }
    return 1;
}

/* The same for a rhythm key, 24-87. */
static int choose_key(struct mh_mt32gm *gm, unsigned key, struct mh_mt32gm_report *report)
{
    unsigned index = key - MH_MT32_FIRST_KEY;
    unsigned number = gm->mt32.rhythm[index][MH_MT32_KEY_TIMBRE];
    const struct mh_mt32gm_choice *found;

    memset(report, 0, sizeof(*report));
    report->part = MH_MT32_RHYTHM_PART;
    report->key = key;
    report->choice = rhythm_keys[index].choice;
    if (!(gm->mt32.rhythm_known[index] & 1u << MH_MT32_KEY_TIMBRE)) {
        report->kind = MH_MT32GM_POOR;
        return report->choice && rhythm_keys[index].grade == POOR;
    }
    if (number >= MH_MT32_TIMBRES) {
        report->kind = MH_MT32GM_RHYTHM_SOUND;
        report->number = number - MH_MT32_TIMBRES + 1;
        return 1;
    }
    mh_mt32_timbre_name(&gm->mt32.timbre[number], report->name);
    found = name_choice(&gm->key_choice[number], &gm->mt32.timbre[number], 1);
    report->kind = MH_MT32GM_CUSTOM_DEFAULT;
    if (found->choice) {
        report->kind = (enum mh_mt32gm_kind)found->kind;
        report->choice = found->choice;
    }
    return 1;
}

/* ---- reports, one for each sound ---- */

static int first_time(uint32_t *told, uint32_t id)
{
    int first = *told != id;

    *told = id;
    return first;
}

static void tell_instrument(struct mh_mt32gm *gm, unsigned part)
{
    const struct mh_mt32_timbre *timbre = &gm->mt32.timbre_in_use[part];
    struct mh_mt32gm_report report;
    unsigned i;

    if (!gm->tell || !choose_instrument(gm, part, &report))
        return;
    if (report.kind == MH_MT32GM_POOR || report.kind == MH_MT32GM_RHYTHM_SOUND) {
        unsigned bit = (unsigned)timbre->factory;

        if (gm->told_factory[bit / 8] & 1u << (bit % 8))
            return;
        gm->told_factory[bit / 8] |= (uint8_t)(1u << (bit % 8));
    } else {
        /* The numbers 0 of nothing received and nothing told differ by the 1. */
        if (!first_time(&gm->told_part[part], timbre->id + 1))
            return;
        for (i = 0; i < MH_MT32_TIMBRES; ++i)
            if (timbre->id != 0 && gm->mt32.timbre[i].id == timbre->id &&
                !first_time(&gm->told_timbre[i], timbre->id + 1))
                return;
    }
    gm->tell(gm->user, &report);
}

static void tell_key(struct mh_mt32gm *gm, const struct mh_mt32gm_report *report)
{
    unsigned index = report->key - MH_MT32_FIRST_KEY;
    unsigned number = gm->mt32.rhythm[index][MH_MT32_KEY_TIMBRE];
    uint32_t id = 0x80000000u | number;

    if (!gm->tell)
        return;
    if (report->kind == MH_MT32GM_POOR)
        id = 0xffffffffu;
    else if (number < MH_MT32_TIMBRES)
        id = gm->mt32.timbre[number].id + 1;
    if (first_time(&gm->told_key[index], id))
        gm->tell(gm->user, report);
}

/* ---- the state of a part ---- */

static unsigned volume_of(const struct mh_mt32gm *gm, unsigned part)
{
    unsigned level = at_most(gm->mt32.patch_in_use[part][MH_MT32_LEVEL], 100);
    unsigned master = at_most(gm->mt32.system[MH_MT32_MASTER_VOLUME], 100);

    return (level * master * 127 + 5000) / 10000;
}

static unsigned pan_of(const struct mh_mt32gm *gm, unsigned part)
{
    unsigned position = part == MH_MT32_RHYTHM_PART ? CENTRE :
        at_most(gm->mt32.patch_in_use[part][MH_MT32_PAN], 2 * CENTRE);

    return 64 + 9 * CENTRE - 9 * position;
}

static unsigned bender_of(const struct mh_mt32gm *gm, unsigned part)
{
    return gm->mt32.patch_in_use_known[part] & 1u << MH_MT32_BENDER ?
        at_most(gm->mt32.patch_in_use[part][MH_MT32_BENDER], 24) : gm->options.bender_range;
}

static unsigned fine_tune_of(const struct mh_mt32gm *gm, unsigned part)
{
    unsigned cents = gm->mt32.patch_in_use_known[part] & 1u << MH_MT32_FINE_TUNE ?
        at_most(gm->mt32.patch_in_use[part][MH_MT32_FINE_TUNE], 100) : 50;

    return (cents + 50) * 8192 / 100;   /* 8192 is in tune, and 100 cents from either end */
}

/* Tell the synthesizer what has changed in a part. */
static void update(struct mh_mt32gm *gm, unsigned part)
{
    struct mh_mt32gm_sent *sent = &gm->sent[part];
    struct mh_mt32gm_report report;
    int value;

    if (part != MH_MT32_RHYTHM_PART) {
        choose_instrument(gm, part, &report);
        value = (int)report.choice;
        if (sent->instrument != value) {
            uint8_t message[2];

            message[0] = (uint8_t)(0xc0 | (part + 1));
            message[1] = (uint8_t)(value - 1);
            gm->send(gm->user, message, sizeof(message));
            sent->instrument = value;
        }
    }
    value = (int)volume_of(gm, part);
    if (sent->volume != value) {
        send3(gm, part, 0xb0, 7, (unsigned)value);
        sent->volume = value;
    }
    value = (int)pan_of(gm, part);
    if (sent->pan != value) {
        send3(gm, part, 0xb0, 10, (unsigned)value);
        sent->pan = value;
    }
    value = (int)bender_of(gm, part);
    if (sent->bender_range != value) {
        send_parameter(gm, part, 0, (unsigned)value << 7);
        sent->bender_range = value;
    }
    value = (int)fine_tune_of(gm, part);
    if (sent->fine_tune != value) {
        send_parameter(gm, part, 1, (unsigned)value);
        sent->fine_tune = value;
    }
}

static void update_all(struct mh_mt32gm *gm, unsigned part)
{
    struct mh_mt32gm_sent *sent = &gm->sent[part];

    sent->instrument = sent->volume = sent->pan = sent->bender_range = sent->fine_tune = -1;
    update(gm, part);
}

/* ---- notes ---- */

/* Section 2, decision 5. Rhythm keys do not come here. */
static unsigned melodic_key(const struct mh_mt32gm *gm, unsigned part, unsigned key)
{
    int out = (int)key;

    while (out < 12)
        out += 12;
    while (out > 108)
        out -= 12;
    out += (int)at_most(gm->mt32.patch_in_use[part][MH_MT32_KEY_SHIFT], 48) - 24;
    while (out < 0)
        out += 12;
    while (out > 127)
        out -= 12;
    return (unsigned)out;
}

static void note_off(struct mh_mt32gm *gm, unsigned part, const uint8_t *message)
{
    unsigned held = gm->held[part][message[1]];

    if (held) {
        gm->held[part][message[1]] = 0;
        send3(gm, part, message[0] & 0xf0, held - 1, message[2]);
    } else if (part != MH_MT32_RHYTHM_PART) {
        send3(gm, part, message[0] & 0xf0, melodic_key(gm, part, message[1]), message[2]);
    }
}

static void note_on(struct mh_mt32gm *gm, unsigned part, unsigned key, unsigned velocity)
{
    unsigned held = gm->held[part][key];
    unsigned out;

    if (part == MH_MT32_RHYTHM_PART) {
        const uint8_t *setup = gm->mt32.rhythm[key - MH_MT32_FIRST_KEY];
        struct mh_mt32gm_report report;

        if (choose_key(gm, key, &report))
            tell_key(gm, &report);
        out = report.choice;
        if (gm->mt32.rhythm_known[key - MH_MT32_FIRST_KEY] & 1u << MH_MT32_KEY_LEVEL) {
            unsigned level = at_most(setup[MH_MT32_KEY_LEVEL], 100);

            if (level == 0)
                return;
            velocity = (velocity * level + 50) / 100;
            if (velocity == 0)
                velocity = 1;
        }
        if (out == 0)
            return;
    } else {
        tell_instrument(gm, part);
        out = melodic_key(gm, part, key);
    }
    /* The key plays another note than before: end the one that would hang. */
    if (held && held - 1 != out)
        send3(gm, part, 0x80, held - 1, 64);
    gm->held[part][key] = (uint8_t)(out + 1);
    send3(gm, part, 0x90, out, velocity);
}

/* Single note offs first, as a synthesizer need not know All Notes Off. */
static void all_notes_off(struct mh_mt32gm *gm, unsigned part)
{
    unsigned key;

    for (key = 0; key < 128; ++key)
        if (gm->held[part][key]) {
            send3(gm, part, 0x80, gm->held[part][key] - 1u, 64);
            gm->held[part][key] = 0;
        }
    send3(gm, part, 0xb0, 123, 0);
}

static void reset_controllers(struct mh_mt32gm *gm, unsigned part)
{
    send3(gm, part, 0xb0, 1, 0);
    send3(gm, part, 0xb0, 11, 127);
    send3(gm, part, 0xb0, 64, 0);
    send3(gm, part, 0xe0, 0, 64);
}

/* ---- messages ---- */

static enum mh_mt32gm_result control(struct mh_mt32gm *gm, unsigned part, unsigned number,
                                     unsigned value)
{
    uint8_t *patch = gm->mt32.patch_in_use[part];

    switch (number) {
    case 1: case 11: case 64:
        send3(gm, part, 0xb0, number, value);
        return MH_MT32GM_TAKEN;
    case 7:
        patch[MH_MT32_LEVEL] = (uint8_t)((value * 100 + 63) / 127);
        gm->sent[part].volume = -1;
        break;
    case 10:
        if (part == MH_MT32_RHYTHM_PART)
            return MH_MT32GM_IGNORED;
        {
            /* Section 2: the highest value of each position, from right to left. */
            static const uint8_t last[14] = {
                8, 16, 25, 33, 42, 50, 59, 67, 76, 84, 93, 101, 110, 118
            };
            unsigned position = 0;

            while (position < sizeof(last) && value > last[position])
                ++position;
            patch[MH_MT32_PAN] = (uint8_t)position;
        }
        gm->sent[part].pan = -1;
        break;
    case 101: case 100:
        gm->parameter[part][101 - number] = (uint8_t)value;
        return MH_MT32GM_TAKEN;
    case 6:
        if (gm->parameter[part][0] != 0 || gm->parameter[part][1] != 0)
            return MH_MT32GM_IGNORED;
        patch[MH_MT32_BENDER] = (uint8_t)at_most(value, 24);
        gm->mt32.patch_in_use_known[part] |= 1u << MH_MT32_BENDER;
        break;
    case 121:
        reset_controllers(gm, part);
        return MH_MT32GM_TAKEN;
    case 123: case 124: case 125: case 126: case 127:
        all_notes_off(gm, part);
        return MH_MT32GM_TAKEN;
    default:
        return MH_MT32GM_IGNORED;
    }
    update(gm, part);
    return MH_MT32GM_TAKEN;
}

static enum mh_mt32gm_result part_message(struct mh_mt32gm *gm, unsigned part,
                                          const uint8_t *message)
{
    switch (message[0] & 0xf0) {
    case 0x80:
    case 0x90:
        if (part == MH_MT32_RHYTHM_PART && (message[1] < MH_MT32_FIRST_KEY ||
                                            message[1] >= MH_MT32_FIRST_KEY + MH_MT32_KEYS))
            return MH_MT32GM_IGNORED;
        if ((message[0] & 0xf0) == 0x90 && message[2] != 0)
            note_on(gm, part, message[1], message[2]);
        else
            note_off(gm, part, message);
        return MH_MT32GM_TAKEN;
    case 0xb0:
        return control(gm, part, message[1], message[2]);
    case 0xc0:
        if (part == MH_MT32_RHYTHM_PART)
            return MH_MT32GM_IGNORED;
        mh_mt32_select_patch(&gm->mt32, part, message[1]);
        gm->sent[part].instrument = -1;
        update(gm, part);
        return MH_MT32GM_TAKEN;
    case 0xe0:
        send3(gm, part, 0xe0, message[1], message[2]);
        return MH_MT32GM_TAKEN;
    default:
        return MH_MT32GM_IGNORED;
    }
}

static enum mh_mt32gm_result sysex(struct mh_mt32gm *gm, const uint8_t *message, size_t length)
{
    unsigned channel[MH_MT32_ALL_PARTS];
    unsigned part;

    for (part = 0; part < MH_MT32_ALL_PARTS; ++part)
        channel[part] = mh_mt32_channel(&gm->mt32, part);
    gm->sysex = mh_mt32_sysex(&gm->mt32, message, length);
    if (gm->sysex == MH_MT32_IGNORED_FRAME)
        return MH_MT32GM_INVALID;
    if (gm->sysex > MH_MT32_IGNORED_FRAME)
        return MH_MT32GM_IGNORED;
    if (gm->sysex == MH_MT32_WAS_RESET) {
        for (part = 0; part < MH_MT32_ALL_PARTS; ++part)
            all_notes_off(gm, part);
        mh_mt32gm_begin(gm);
    }
    for (part = 0; part < MH_MT32_ALL_PARTS; ++part) {
        if (gm->sysex == MH_MT32_WRITTEN && channel[part] != mh_mt32_channel(&gm->mt32, part)) {
            all_notes_off(gm, part);
            reset_controllers(gm, part);
        }
        update(gm, part);
    }
    return MH_MT32GM_TAKEN;
}

void mh_mt32gm_init(struct mh_mt32gm *gm, const struct mh_mt32gm_options *options,
                    mh_mt32gm_send send, mh_mt32gm_tell tell, void *user)
{
    memset(gm, 0, sizeof(*gm));
    gm->options = options ? *options : mh_mt32gm_defaults;
    if (gm->options.instrument < 1 || gm->options.instrument > 128)
        gm->options.instrument = mh_mt32gm_defaults.instrument;
    if (gm->options.bender_range > 24)
        gm->options.bender_range = 24;
    gm->send = send;
    gm->tell = tell;
    gm->user = user;
    memset(gm->parameter, 127, sizeof(gm->parameter));
    mh_mt32_init(&gm->mt32, gm->options.unit);
}

void mh_mt32gm_begin(struct mh_mt32gm *gm)
{
    unsigned part;

    memset(gm->parameter, 127, sizeof(gm->parameter));   /* none selected */
    memset(gm->part_choice, 0, sizeof(gm->part_choice));
    memset(gm->key_choice, 0, sizeof(gm->key_choice));
    memset(gm->told_factory, 0, sizeof(gm->told_factory));
    memset(gm->told_part, 0, sizeof(gm->told_part));
    memset(gm->told_timbre, 0, sizeof(gm->told_timbre));
    memset(gm->told_key, 0, sizeof(gm->told_key));
    for (part = 0; part < MH_MT32_ALL_PARTS; ++part) {
        reset_controllers(gm, part);
        update_all(gm, part);
    }
}

void mh_mt32gm_refresh(struct mh_mt32gm *gm)
{
    unsigned part;

    for (part = 0; part < MH_MT32_ALL_PARTS; ++part)
        update_all(gm, part);
}

void mh_mt32gm_notes_off(struct mh_mt32gm *gm)
{
    unsigned part;

    for (part = 0; part < MH_MT32_ALL_PARTS; ++part)
        all_notes_off(gm, part);
}

enum mh_mt32gm_result mh_mt32gm_message(struct mh_mt32gm *gm, const uint8_t *message, size_t length)
{
    static const uint8_t lengths[7] = {3, 3, 3, 3, 2, 2, 3};
    enum mh_mt32gm_result result = MH_MT32GM_IGNORED;
    unsigned part;
    size_t i;

    if (!message || length == 0 || message[0] < 0x80)
        return MH_MT32GM_INVALID;
    if (message[0] == 0xf0)
        return sysex(gm, message, length);
    if (message[0] > 0xf0)
        return MH_MT32GM_IGNORED;
    if (length != lengths[(message[0] >> 4) - 8])
        return MH_MT32GM_INVALID;
    for (i = 1; i < length; ++i)
        if (message[i] > 0x7f)
            return MH_MT32GM_INVALID;
    for (part = 0; part < MH_MT32_ALL_PARTS; ++part)
        if (mh_mt32_channel(&gm->mt32, part) == (message[0] & 0x0fu) &&
            part_message(gm, part, message) == MH_MT32GM_TAKEN)
            result = MH_MT32GM_TAKEN;
    return result;
}

void mh_mt32gm_end(struct mh_mt32gm *gm)
{
    unsigned part;

    for (part = 0; part < MH_MT32_ALL_PARTS; ++part) {
        all_notes_off(gm, part);
        reset_controllers(gm, part);
    }
}
