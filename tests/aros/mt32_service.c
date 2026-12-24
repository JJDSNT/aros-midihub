/* MIDIHubMT32 inside AROS: this program is the CAMD client that sends to it and the one that
 * receives from it. tools/mt32-service-hosted.sh builds and runs it.
 *
 *   mt32-service-test alone    the converter alone
 *   mt32-service-test synth    source, router, converter, router and the real MIDIHub Synth
 *
 * The expected output comes from the same core, linked in here and fed directly; a short tune is
 * also written out in full. */
#include "../../ports/aros/mt32_control.h"

#include <devices/timer.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <exec/libraries.h>
#include <exec/memory.h>
#include <midi/camd.h>
#include <proto/camd.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/timer.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROGRAM "MIDIHUB:C/MIDIHubMT32"
#define SERVICE_LOG "RAM:mt32-service.log"
#define COMMAND_LOG "RAM:mt32-command.log"
#define SYNTH_PORT "MIDIHub.Synth"
#define SYNTH_CLUSTER "MIDIHub Synth"
#define ROUTER_PORT "MIDIHub.Router"
#define SOURCE_CLUSTER "MT-32 Test Source"
#define MESSAGE_MAX 32768

struct Library *CamdBase;
struct Device *TimerBase;

static unsigned checks, failures;
static BYTE midi_signal;
static struct MidiNode *node;
static struct MidiLink *to_service, *from_service;
static struct mh_mt32gm model;
static ULONG expected[MESSAGE_MAX], received[MESSAGE_MAX];
static ULONG expected_count, received_count;
static char text[8192];

static int check(int good, const char *what)
{
    ++checks;
    if (!good)
        ++failures;
    printf("%s %s\n", good ? "PASS" : "FAIL", what);
    fflush(stdout);
    return good;
}

static ULONG pack(const uint8_t *message, size_t length)
{
    return (ULONG)message[0] << 24 | (ULONG)(length > 1 ? message[1] : 0) << 16 |
           (ULONG)(length > 2 ? message[2] : 0) << 8;
}

static void expect(void *user, const uint8_t *message, size_t length)
{
    (void)user;
    if (expected_count < MESSAGE_MAX)
        expected[expected_count++] = pack(message, length);
}

static void start_model(void)
{
    mh_mt32gm_init(&model, NULL, expect, NULL, NULL);
    mh_mt32gm_begin(&model);
}

/* ---- the two clients ---- */

static struct MidiLink *add_link(LONG type, const char *cluster)
{
    struct TagItem tags[] = {{MLINK_Location, (IPTR)cluster}, {TAG_DONE, 0}};

    return AddMidiLinkA(node, type, tags);
}

static void put(const uint8_t *message, size_t length)
{
    if (message[0] == 0xf0)
        PutSysEx(to_service, (UBYTE *)message);
    else
        PutMidi(to_service, pack(message, length));
}

static void play(const uint8_t *message, size_t length)
{
    mh_mt32gm_message(&model, message, length);
    put(message, length);
}

static void play3(unsigned status, unsigned a, unsigned b)
{
    uint8_t message[3] = {(uint8_t)status, (uint8_t)a, (uint8_t)b};

    play(message, (status & 0xe0) == 0xc0 ? 2 : 3);
}

static size_t build(uint8_t *out, ULONG address, const uint8_t *data, size_t count)
{
    static const uint8_t head[5] = {0xf0, 0x41, 0x10, 0x16, 0x12};
    size_t length = sizeof(head), i;
    unsigned sum = 0;

    memcpy(out, head, sizeof(head));
    out[length++] = (uint8_t)(address >> 16);
    out[length++] = (uint8_t)(address >> 8);
    out[length++] = (uint8_t)address;
    memcpy(out + length, data, count);
    length += count;
    for (i = 5; i < length; ++i)
        sum += out[i];
    out[length++] = (uint8_t)((128 - sum % 128) % 128);
    out[length++] = 0xf7;
    return length;
}

static void set(ULONG address, const uint8_t *data, size_t count)
{
    uint8_t message[700];

    play(message, build(message, address, data, count));
}

static void collect(void)
{
    MidiMsg message;

    while (GetMidi(node, &message))
        if (received_count < MESSAGE_MAX)
            received[received_count++] = message.mm_Msg & 0xffffff00;
}

static void forget(void)
{
    collect();
    expected_count = received_count = 0;
}

/* Until nothing has come for a fifth of a second. */
static void collect_all(void)
{
    ULONG before;

    do {
        before = received_count;
        Delay(10);
        collect();
    } while (received_count != before);
}

static int same(const char *what)
{
    char line[160];
    unsigned tries;
    ULONG i;

    for (tries = 0; tries < 250 && received_count < expected_count; ++tries) {
        Delay(1);
        collect();
    }
    Delay(5);
    collect();
    for (i = 0; i < received_count && i < expected_count && received[i] == expected[i]; ++i)
        ;
    if (i < received_count || i < expected_count)
        printf("  %lu expected, %lu received, first difference at %lu: %08lx and %08lx\n",
               (unsigned long)expected_count, (unsigned long)received_count, (unsigned long)i,
               i < expected_count ? (unsigned long)expected[i] : 0UL,
               i < received_count ? (unsigned long)received[i] : 0UL);
    snprintf(line, sizeof(line), "%s: %lu messages, byte by byte", what,
             (unsigned long)expected_count);
    i = check(i == received_count && i == expected_count && GetMidiErr(node) == 0, line);
    forget();
    return (int)i;
}

/* ---- programs ---- */

static int has_port(const char *name)
{
    struct MsgPort *port;

    Forbid();
    port = FindPort((CONST_STRPTR)name);
    Permit();
    return port != NULL;
}

static int wait_port(const char *name, int present, int seconds)
{
    int tries;

    for (tries = 0; tries < seconds * 25 && has_port(name) != present; ++tries)
        Delay(2);
    return has_port(name) == present;
}

static void read_text(const char *name)
{
    BPTR file = Open((CONST_STRPTR)name, MODE_OLDFILE);
    LONG length = file ? Read(file, text, sizeof(text) - 1) : 0;

    text[length > 0 ? length : 0] = 0;
    if (file)
        Close(file);
}

/* Run a command to its end; its output is in text. */
static LONG command(const char *line)
{
    BPTR in = Open((CONST_STRPTR)"NIL:", MODE_OLDFILE);
    BPTR out = Open((CONST_STRPTR)COMMAND_LOG, MODE_NEWFILE);
    LONG result = SystemTags((CONST_STRPTR)line, SYS_Input, (IPTR)in, SYS_Output, (IPTR)out,
                             SYS_Error, (IPTR)out, NP_StackSize, 65536, TAG_DONE);

    Close(in);
    Close(out);
    read_text(COMMAND_LOG);
    return result;
}

static int start(const char *line, const char *port, int seconds)
{
    command(line);
    return wait_port(port, 1, seconds);
}

static int start_service(const char *options)
{
    char line[200];

    snprintf(line, sizeof(line), "Run >" SERVICE_LOG " <NIL: " PROGRAM " %s", options);
    return start(line, MIDIHUB_MT32_PORT, 5);
}

static void break_service(const char *name)
{
    struct MsgPort *port;

    Forbid();
    port = FindPort((CONST_STRPTR)name);
    if (port)
        Signal((struct Task *)port->mp_SigTask, SIGBREAKF_CTRL_C);
    Permit();
}

static int says(const char *part)
{
    if (strstr(text, part))
        return 1;
    printf("  \"%s\" is not in:\n%s\n", part, text);
    return 0;
}

/* ---- the converter alone ---- */

static void without_camd(void)
{
    LONG result;

    if (!Rename((CONST_STRPTR)"LIBS:camd.library", (CONST_STRPTR)"LIBS:camd.away"))
        check(0, "camd.library can be put aside");
    result = command(PROGRAM);
    Rename((CONST_STRPTR)"LIBS:camd.away", (CONST_STRPTR)"LIBS:camd.library");
    check(result == 20 && says("camd.library") && !has_port(MIDIHUB_MT32_PORT),
          "without camd.library it says so and ends");
}

/* Written out by hand, not from the core. */
static void tune(void)
{
    static const ULONG in[] = {
        0xc1420000, 0xc2080000, 0xb20a7f00, 0xb1075a00, 0x99246400, 0x91246000, 0x923c4000,
        0x99264000, 0x81244000, 0x992c3000, 0xe2005000, 0x923c0000, 0xe2004000
    };
    static const ULONG out[] = {
        0xc1210000, 0xc2100000, 0xb20a0100, 0xb1075a00, 0x99246400, 0x91246000, 0x923c4000,
        0x99264000, 0x81244000, 0x992e3000, 0xe2005000, 0x923c0000, 0xe2004000
    };
    ULONG i;

    for (i = 0; i < sizeof(in) / sizeof(in[0]); ++i)
        play3(in[i] >> 24, in[i] >> 16 & 127, in[i] >> 8 & 127);
    collect_all();
    check(received_count == sizeof(out) / sizeof(out[0]) && memcmp(received, out, sizeof(out)) == 0,
          "a tune gives the messages written in the test");
    same("the same tune against the core");
}

/* As much as the MT-32 can hold: 64 timbres in the longest messages, 128 patches, the rhythm
 * setup and the patches in use, one after the other without a pause. */
static void whole_memory(void)
{
    static const char *const names[4] = {"MyTrumpet ", "Glimmer   ", "Bass Drum ", "Strings   "};
    uint8_t data[256];
    unsigned i, j;

    for (i = 0; i < 64; ++i) {
        for (j = 0; j < sizeof(data); ++j)
            data[j] = (uint8_t)((i + j) % 100);
        memcpy(data, names[i % 4], 10);
        set(0x080000 + i * 0x200, data, 256);
    }
    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 256; j += 8) {
            data[j] = 2;
            data[j + 1] = (uint8_t)((i * 32 + j / 8) % 64);
            data[j + 2] = 24;
            data[j + 3] = 50;
            data[j + 4] = 12;
            data[j + 5] = 0;
            data[j + 6] = 1;
            data[j + 7] = 0;
        }
        set(0x050000 + i * 0x200, data, 256);
    }
    for (j = 0; j < 256; j += 4) {
        data[j] = (uint8_t)(j / 4);
        data[j + 1] = 90;
        data[j + 2] = 7;
        data[j + 3] = 1;
    }
    set(0x030110, data, 256);
    for (i = 0; i < 8; ++i)
        play3(0xc1 + i, i, 0);
    for (i = 0; i < 8; ++i)
        play3(0x91 + i, 60, 100);
    for (i = 24; i < 88; ++i)
        play3(0x99, i, 100);
    for (i = 0; i < 8; ++i)
        play3(0x81 + i, 60, 64);
}

static void sysex(void)
{
    static const uint8_t foreign[] = {0xf0, 0x7e, 0x7f, 0x06, 0x01, 0xf7};
    static uint8_t huge[66000];
    uint8_t message[700], data[600];
    size_t length;

    whole_memory();
    same("69 SysEx in a row (18354 bytes, 266 in each) and music after them");
    check(command(PROGRAM " STATUS") == 0 && says("sysex taken=69 ignored=0") &&
          !strstr(text, "LOST"), "STATUS: all 69 were taken");
    check(says("\"Glimmer   \" (loaded by the program, unknown: the default): GM instrument 1") &&
          says("\"MyTrumpet \" (loaded by the program, chosen by words in its name): GM instrument 57") &&
          says("Rhythm key 26, \"Bass Drum \" (loaded by the program, chosen by words in its name): "
               "GM drum key 36"), "STATUS shows what was substituted");
    text[700] = 0;
    printf("%s...\n", text);

    memset(data, 1, sizeof(data));
    play(foreign, sizeof(foreign));
    length = build(message, 0x100016, data, 1);
    message[length - 2] ^= 1;
    play(message, length);
    play(message, build(message, 0x050000, data, 600));
    play3(0x91, 60, 100);
    play3(0x81, 60, 100);
    same("foreign, damaged and too long SysEx change nothing");
    check(command(PROGRAM " STATUS") == 0 && says("sysex taken=69 ignored=3") &&
          !strstr(text, "LOST"), "STATUS: these 3 were counted");

    memset(huge, 1, sizeof(huge));
    huge[0] = 0xf0;
    huge[sizeof(huge) - 1] = 0xf7;
    put(huge, sizeof(huge));
    play3(0x91, 60, 100);
    play3(0x81, 60, 100);
    same("music after a SysEx that CAMD cannot hold");
    check(command(PROGRAM " STATUS") == 0 && says("INPUT WAS LOST: sysex=1"),
          "STATUS: the lost SysEx is reported");
}

static void burst(void)
{
    unsigned round, i;

    for (round = 0; round < 5; ++round) {
        for (i = 0; i < 1000; ++i)
            play3((i & 1 ? 0x81 : 0x91) + i / 2 % 8, 36 + i / 2 % 48, 64);
        for (i = 0; i < 200 && received_count < expected_count; ++i) {
            Delay(1);
            collect();
        }
    }
    same("five bursts of 1000 messages");
}

static void realtime(void)
{
    static const uint8_t bytes[] = {0xf8, 0xfa, 0xfe, 0xfc, 0xfe};
    unsigned i;

    play3(0x91, 60, 100);
    for (i = 0; i < sizeof(bytes); ++i)
        play(&bytes[i], 1);
    Delay(30);                      /* longer than the 300 ms of Active Sensing */
    play3(0x81, 60, 100);
    same("clock, start, stop and Active Sensing send nothing and end nothing");
}

/* More than the queues hold, while the service cannot run. */
static void overflow(void)
{
    static const uint8_t reset = 0;
    uint8_t data[246], message[300];
    size_t length;
    unsigned i;
    int held = 0;
    static uint8_t sounding[16][128];

    memset(data, 5, sizeof(data));
    length = build(message, 0x080000, data, sizeof(data));
    Forbid();
    for (i = 0; i < 3000; ++i) {
        uint8_t note[3] = {(uint8_t)(0x91 + i % 8), (uint8_t)(30 + i % 60), 64};

        put(note, 3);
        if (i % 30 == 0)
            put(message, length);
    }
    Permit();
    collect_all();
    for (i = 0; i < received_count; ++i) {
        unsigned status = received[i] >> 28, channel = received[i] >> 24 & 15;

        if (status == 9 || status == 8)
            sounding[channel][received[i] >> 16 & 127] = status == 9 && (received[i] >> 8 & 127);
    }
    for (i = 0; i < sizeof(sounding); ++i)
        held += (&sounding[0][0])[i];
    check(received_count > 1000 && held == 0, "after an overflow no note is left sounding");
    check(command(PROGRAM " STATUS") == 0 && says("INPUT WAS LOST") && says("overflows=1"),
          "STATUS: the overflow is reported");
    mh_mt32gm_notes_off(&model);
    forget();
    set(0x7f0000, &reset, 1);
    same("the reset after an overflow");
    whole_memory();
    same("the whole memory after an overflow");
}

static void latency(void)
{
    struct timerequest *timer;
    struct MsgPort *port = CreateMsgPort();
    struct timeval before, after;
    ULONG i;

    timer = port ? (struct timerequest *)CreateIORequest(port, sizeof(*timer)) : NULL;
    if (timer && OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_MICROHZ, &timer->tr_node, 0) == 0) {
        TimerBase = timer->tr_node.io_Device;
        GetSysTime(&before);
        for (i = 0; i < 20000; ++i) {
            ULONG signal = 1UL << node->mi_ReceiveSigBit;

            SetSignal(0, signal);
            play3(i & 1 ? 0x81 : 0x91, 60, 64);
            Wait(signal);
            collect();
        }
        GetSysTime(&after);
        SubTime(&after, &before);
        printf("INFO there and back through the converter: %lu ns for each message\n",
               (unsigned long)((after.tv_secs * 1000000 + after.tv_micro) / 20));
        CloseDevice(&timer->tr_node);
    }
    if (timer)
        DeleteIORequest(&timer->tr_node);
    DeleteMsgPort(port);
    same("messages one at a time");
}

static void stop_with_notes(const char *what, int by_command)
{
    int ended;

    play3(0x91, 60, 100);
    play3(0x93, 64, 100);
    play3(0xb1, 64, 127);
    play3(0xe1, 0, 80);
    Delay(5);
    mh_mt32gm_end(&model);
    if (by_command)
        command(PROGRAM " STOP");
    else
        break_service(MIDIHUB_MT32_PORT);
    ended = wait_port(MIDIHUB_MT32_PORT, 0, 5);
    check(ended, what);
    same("notes, hold and bend are ended at the stop");
}

static void alone(void)
{
    ULONG before, after;
    unsigned i;

    without_camd();
    CamdBase = OpenLibrary((CONST_STRPTR)"camd.library", 40);
    if (!check(CamdBase != NULL, "camd.library opens"))
        return;
    printf("INFO camd.library %u.%u\n", CamdBase->lib_Version, CamdBase->lib_Revision);
    {
        struct TagItem tags[] = {
            {MIDI_Name, (IPTR)"MT-32 test"}, {MIDI_MsgQueue, 16384},
            {MIDI_RecvSignal, midi_signal}, {TAG_DONE, 0}
        };

        node = CreateMidiA(tags);
    }
    to_service = node ? add_link(MLTYPE_Sender, MIDIHUB_MT32_INPUT) : NULL;
    from_service = node ? add_link(MLTYPE_Receiver, MIDIHUB_MT32_OUTPUT) : NULL;
    if (!check(from_service && to_service, "the two clients"))
        return;

    check(command(PROGRAM " STATUS") == 20 && says("not running"), "STATUS without the service");
    check(command(PROGRAM " --bender-range 25") == 20 && says("Usage"), "a wrong option");
    start_model();
    check(start_service(""), "it starts");
    same("the state at power-on");
    check(command(PROGRAM) == 20 && says("already running"), "a second instance refuses");
    tune();
    sysex();
    burst();
    realtime();
    overflow();
    latency();
    mh_mt32gm_refresh(&model);
    check(command(PROGRAM " RESEND") == 0, "RESEND");
    same("RESEND gives the state again");
    stop_with_notes("STOP ends it", 1);
    read_text(SERVICE_LOG);
    check(says("running, from 'MIDIHub MT-32 In' to 'MIDIHub MT-32 Out'") &&
          says("sounds were substituted"), "its own output has the same report");

    start_model();
    check(start_service("--bender-range 12 --instrument 90"), "it starts with options");
    forget();
    play3(0x91, 60, 1);
    play3(0x81, 60, 1);
    same("music with options");
    stop_with_notes("Ctrl-C ends it", 0);

    /* Nobody receives; then somebody does. */
    RemoveMidiLink(from_service);
    start_model();
    check(start_service(""), "it starts without a receiver");
    play3(0xc1, 10, 0);
    whole_memory();
    check(command(PROGRAM " STATUS") == 0 && says("nothing receives from it") &&
          says("sysex taken=69") && !strstr(text, "LOST"), "it works on without a receiver");
    forget();
    mh_mt32gm_refresh(&model);
    from_service = add_link(MLTYPE_Receiver, MIDIHUB_MT32_OUTPUT);
    same("a receiver that joins late is told the state");
    stop_with_notes("and it ends", 1);

    for (i = 0, before = 0; i < 25; ++i) {
        start_model();
        if (!start_service("")) {
            check(0, "it starts again");
            break;
        }
        play3(0x91, 60, 100);
        Delay(1);
        mh_mt32gm_end(&model);
        break_service(MIDIHUB_MT32_PORT);
        if (!wait_port(MIDIHUB_MT32_PORT, 0, 5)) {
            check(0, "it ends again");
            break;
        }
        Delay(10);
        if (i == 4)
            before = AvailMem(MEMF_ANY);
    }
    after = AvailMem(MEMF_ANY);
    same("25 starts and stops");
    printf("INFO free memory changed by %ld bytes over the last 20\n", (long)(after - before));
    check(after + 4096 > before, "no memory is lost by starting and stopping");
    RemoveMidiLink(from_service);
    RemoveMidiLink(to_service);
    check(!has_port(MIDIHUB_MT32_PORT) && !FindCluster((STRPTR)MIDIHUB_MT32_INPUT) &&
          !FindCluster((STRPTR)MIDIHUB_MT32_OUTPUT) && !FindMidi((STRPTR)"MIDIHub MT-32"),
          "no port, cluster or CAMD node is left");
}

/* ---- the whole way to the synthesizer ---- */

static void with_synth(void)
{
    static const char routes[] =
        "route\t1\t1\t" SOURCE_CLUSTER "\t" MIDIHUB_MT32_INPUT "\n"
        "route\t1\t1\t" MIDIHUB_MT32_OUTPUT "\t" SYNTH_CLUSTER "\n";
    struct TagItem tags[] = {{MIDI_Name, (IPTR)"MT-32 test"}, {MIDI_MsgQueue, 16384}, {TAG_DONE, 0}};
    static const uint8_t trumpet[10] = {'M', 'y', 'T', 'r', 'u', 'm', 'p', 'e', 't', ' '};
    static const uint8_t patch[2] = {2, 0};
    uint8_t timbre[246] = {0};
    char line[64];
    BPTR file;
    ULONG total = 0, i;

    CamdBase = OpenLibrary((CONST_STRPTR)"camd.library", 40);
    node = CamdBase ? CreateMidiA(tags) : NULL;
    UnLock(CreateDir((CONST_STRPTR)"ENV:MidiHub"));
    file = Open((CONST_STRPTR)"ENV:MidiHub/Routes", MODE_NEWFILE);
    if (!check(node && file, "client and route file"))
        return;
    Write(file, routes, sizeof(routes) - 1);
    Close(file);
    if (!check(start("Run >RAM:synth.log <NIL: MIDIHUB:C/MIDIHubSynth SYS:bank.sf2",
                     SYNTH_PORT, 40), "MIDIHub Synth runs")) {
        read_text("RAM:synth.log");
        puts(text);
        return;
    }
    /* This link hears what the synthesizer is sent, on its own cluster. */
    from_service = add_link(MLTYPE_Receiver, SYNTH_CLUSTER);
    to_service = add_link(MLTYPE_Sender, SOURCE_CLUSTER);
    start_model();
    check(start_service(""), "the converter runs");
    forget();                       /* nobody received the state at power-on */
    mh_mt32gm_refresh(&model);
    check(start("Run >RAM:router.log <NIL: MIDIHUB:C/MIDIHubRouter", ROUTER_PORT, 5),
          "the router runs");
    total += expected_count;
    same("the synthesizer is told the state when the route is made");
    check(command("MIDIHUB:C/MIDIHubRouter STATUS") == 0 && says("configured=2 active=2"),
          "both routes are active");

    memcpy(timbre, trumpet, sizeof(trumpet));
    set(0x080000, timbre, sizeof(timbre));
    set(0x030000, patch, sizeof(patch));
    play3(0xb2, 10, 127);
    for (i = 0; i < 8; ++i) {
        play3(0x91, 60 + i, 100);
        play3(0x99, i & 1 ? 44 : 36, 100);
        Delay(8);
        play3(0x81, 60 + i, 64);
    }
    total += expected_count;
    check(expected[0] == 0xc1380000, "a custom timbre became GM instrument 57");
    same("music from the source reaches the synthesizer converted");
    play3(0x91, 60, 100);
    mh_mt32gm_end(&model);
    total += expected_count;
    Delay(5);
    check(command(PROGRAM " STOP") == 0 && wait_port(MIDIHUB_MT32_PORT, 0, 5), "STOP");
    same("its notes are ended");
    check(command("MIDIHUB:C/MIDIHubRouter STATUS") == 0 && says("active=0 waiting=2"),
          "both routes wait again");
    Delay(20);
    break_service(SYNTH_PORT);
    check(wait_port(SYNTH_PORT, 0, 10), "the synthesizer ends");
    Delay(25);
    read_text("RAM:synth.log");
    puts(text);
    snprintf(line, sizeof(line), "%lu MIDI messages received", (unsigned long)total);
    check(says(line), "MIDIHub Synth took exactly these messages");
    command("MIDIHUB:C/MIDIHubRouter STOP");
    check(wait_port(ROUTER_PORT, 0, 5), "the router ends");
}

int main(int argc, char **argv)
{
    midi_signal = AllocSignal(-1);
    if (argc == 2 && strcmp(argv[1], "synth") == 0)
        with_synth();
    else if (argc == 2 && strcmp(argv[1], "alone") == 0)
        alone();
    else
        check(0, "arguments");
    if (node)
        DeleteMidi(node);
    if (CamdBase)
        CloseLibrary(CamdBase);
    FreeSignal(midi_signal);
    printf("mt32 service, %s: %u checks, %u failed\n", argc > 1 ? argv[1] : "", checks, failures);
    return failures ? 20 : 0;
}
