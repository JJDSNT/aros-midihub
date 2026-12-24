/* The MT-32 to General MIDI converter as a CAMD service: docs/mt32-gm-converter.md.
 * It receives on one cluster and sends on another; routes connect them. */
#include "mt32_control.h"

#ifdef __AROS__
#include <dos/dos.h>
#include <exec/libraries.h>
#include <exec/tasks.h>
#include <midi/camd.h>
#include <proto/camd.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* As in the router. The MT-32's whole memory, sent at once, is about 20000 bytes of SysEx. */
#define MESSAGE_QUEUE 1024
#define SYSEX_QUEUE 65536
/* Messages taken before looking for Ctrl-C and commands again. */
#define TURN 256

struct Library *CamdBase;

struct converter {
    struct MidiNode *node;
    struct MidiLink *input, *output;
    struct MsgPort *control;
    int control_public;
    BYTE midi_signal, link_signal;
    ULONG receivers;
    struct mh_mt32_counts counts;
    struct mh_mt32gm_report reports[MH_MT32_REPORT_MAX];
    ULONG report_count;
    UBYTE sysex[MH_MT32_SYSEX_MAX];
    struct mh_mt32gm gm;
};

/* ---- called by the core ---- */

static void send_message(void *user, const uint8_t *message, size_t length)
{
    struct converter *converter = user;
    ULONG packed = (ULONG)message[0] << 24 | (ULONG)message[1] << 16;

    if (length > 2)
        packed |= (ULONG)message[2] << 8;
    PutMidi(converter->output, packed);
    ++converter->counts.sent;
}

/* Kept instead of printed: a console may stop whoever writes to it, and music with it. */
static void keep_report(void *user, const struct mh_mt32gm_report *report)
{
    struct converter *converter = user;
    ULONG i;

    for (i = 0; i < converter->report_count; ++i)
        if (memcmp(&converter->reports[i], report, sizeof(*report)) == 0)
            return;
    ++converter->counts.substitutions;
    if (converter->report_count < MH_MT32_REPORT_MAX)
        converter->reports[converter->report_count++] = *report;
}

/* ---- what the user sees ---- */

static void print_report(const struct mh_mt32gm_report *report)
{
    static const char *const reason[] = {
        "without a good equivalent", "loaded by the program, named like a factory sound",
        "loaded by the program, chosen by words in its name",
        "loaded by the program, unknown: the default", "factory sound changed by the program",
        "rhythm sound, which one is not known"
    };

    if (report->part == MH_MT32_RHYTHM_PART)
        printf("  Rhythm key %u", report->key);
    else
        printf("  Part %u", report->part + 1);
    if (report->name[0])
        printf(", \"%s\"", report->name);
    if (report->kind == MH_MT32GM_RHYTHM_SOUND)
        printf(", sound r%02u", report->number);
    else if (report->number)
        printf(", factory sound %u", report->number);
    printf(" (%s): ", (size_t)report->kind < sizeof(reason) / sizeof(reason[0]) ?
           reason[report->kind] : "?");
    if (report->choice == 0)
        puts("silent");
    else
        printf("GM %s %u\n", report->part == MH_MT32_RHYTHM_PART ? "drum key" : "instrument",
               report->choice);
}

static void print_state(const struct mh_mt32_counts *counts,
                        const struct mh_mt32gm_report *reports, ULONG count)
{
    ULONG i;

    printf("MIDIHubMT32: received=%lu sent=%lu ignored=%lu\n", (unsigned long)counts->received,
           (unsigned long)counts->sent, (unsigned long)counts->ignored);
    printf("MIDIHubMT32: sysex taken=%lu ignored=%lu\n", (unsigned long)counts->sysex_taken,
           (unsigned long)counts->sysex_ignored);
    if (counts->sysex_lost || counts->overflows || counts->errors)
        printf("MIDIHubMT32: INPUT WAS LOST: sysex=%lu overflows=%lu damaged=%lu\n",
               (unsigned long)counts->sysex_lost, (unsigned long)counts->overflows,
               (unsigned long)counts->errors);
    printf("MIDIHubMT32: %lu sounds were substituted\n", (unsigned long)counts->substitutions);
    for (i = 0; i < count; ++i)
        print_report(&reports[i]);
    if (counts->substitutions > count)
        printf("  and %lu more\n", (unsigned long)(counts->substitutions - count));
}

static int send_control(ULONG command)
{
    struct mh_mt32_message message;
    struct MsgPort *reply, *control;
    int result = 20;

    memset(&message, 0, sizeof(message));
    reply = CreateMsgPort();
    message.reports = malloc(MH_MT32_REPORT_MAX * sizeof(*message.reports));
    if (!reply || !message.reports) {
        fputs("MIDIHubMT32: not enough memory\n", stderr);
        goto done;
    }
    message.message.mn_ReplyPort = reply;
    message.message.mn_Length = sizeof(message);
    message.command = command;
    message.report_capacity = MH_MT32_REPORT_MAX;
    Forbid();
    control = FindPort((CONST_STRPTR)MIDIHUB_MT32_PORT);
    if (control)
        PutMsg(control, &message.message);
    Permit();
    if (!control) {
        fputs("MIDIHubMT32: service is not running\n", stderr);
        goto done;
    }
    WaitPort(reply);
    (void)GetMsg(reply);
    if (message.result == 0) {
        result = 0;
        printf("MIDIHubMT32: %s: %s\n", MIDIHUB_MT32_INPUT,
               message.input_connected ? "connected" : "nothing sends to it");
        printf("MIDIHubMT32: %s: %s\n", MIDIHUB_MT32_OUTPUT,
               message.output_connected ? "connected" : "nothing receives from it");
        print_state(&message.counts, message.reports, message.report_count);
    }
done:
    free(message.reports);
    if (reply)
        DeleteMsgPort(reply);
    return result;
}

/* ---- MIDI ---- */

static void receive_sysex(struct converter *converter)
{
    ULONG length = QuerySysEx(converter->node);

    if (length > sizeof(converter->sysex)) {
        SkipSysEx(converter->node);         /* an MT-32 cannot take it either */
        ++converter->counts.sysex_ignored;
    } else if (length < 2 || GetSysEx(converter->node, converter->sysex, length) != length) {
        SkipSysEx(converter->node);
        ++converter->counts.sysex_lost;
    } else if (mh_mt32gm_message(&converter->gm, converter->sysex, length) == MH_MT32GM_TAKEN) {
        ++converter->counts.sysex_taken;
    } else {
        ++converter->counts.sysex_ignored;
    }
}

/* After an overflow CAMD gives the node nothing more until its error is read. SysEx whose message
 * found no room has stayed in the SysEx queue, and would be taken for the next one: both queues are
 * made anew. All that was in them before has been converted by now. */
static void check_errors(struct converter *converter)
{
    static struct TagItem queues[] = {
        {MIDI_SysExSize, SYSEX_QUEUE},
        {MIDI_MsgQueue, MESSAGE_QUEUE},
        {TAG_DONE, 0}
    };
    ULONG error;

    Forbid();
    error = GetMidiErr(converter->node);
    if (error & CMEF_BufferFull)
        SetMidiAttrsA(converter->node, queues);
    Permit();
    if (error & (CMEF_SysExFull | CMEF_SysExTooBig))
        ++converter->counts.sysex_lost;
    if (error & (CMEF_MsgErr | CMEF_ParseMem | CMEF_RecvErr))
        ++converter->counts.errors;
    if (error & (CMEF_BufferFull | CMEF_RecvOverflow)) {
        ++converter->counts.overflows;
        mh_mt32gm_notes_off(&converter->gm);
    }
}

static void receive_midi(struct converter *converter)
{
    MidiMsg message;
    unsigned taken;

    for (taken = 0; taken < TURN; ++taken) {
        UBYTE bytes[3];

        if (!GetMidi(converter->node, &message)) {
            check_errors(converter);
            return;
        }
        ++converter->counts.received;
        if (message.mm_Status == 0xf0) {
            receive_sysex(converter);
            continue;
        }
        bytes[0] = message.mm_Status;
        bytes[1] = message.mm_Data1;
        bytes[2] = message.mm_Data2;
        if (mh_mt32gm_message(&converter->gm, bytes, (size_t)MidiMsgLen(message.mm_Msg)) !=
            MH_MT32GM_TAKEN)
            ++converter->counts.ignored;
    }
    Signal(FindTask(NULL), 1UL << converter->midi_signal);
}

static ULONG count_receivers(struct converter *converter)
{
    struct Node *node;
    ULONG count = 0;
    APTR lock = LockCAMD(CD_Linkages);

    for (node = converter->output->ml_Location->mcl_Receivers.lh_Head; node->ln_Succ;
         node = node->ln_Succ)
        ++count;
    UnlockCAMD(lock);
    return count;
}

/* A synthesizer that joins late does not know the state yet. */
static void check_receivers(struct converter *converter)
{
    ULONG count = count_receivers(converter);

    if (count > converter->receivers)
        mh_mt32gm_refresh(&converter->gm);
    converter->receivers = count;
}

static int handle_control(struct converter *converter)
{
    struct mh_mt32_message *message;
    int stop = 0;

    receive_midi(converter);        /* what was sent before the command comes first */
    while ((message = (struct mh_mt32_message *)GetMsg(converter->control)) != NULL) {
        message->result = 0;
        if (message->command == MH_MT32_RESEND)
            mh_mt32gm_refresh(&converter->gm);
        else if (message->command == MH_MT32_STOP)
            stop = 1;
        else if (message->command != MH_MT32_STATUS)
            message->result = -1;
        message->input_connected = MidiLinkConnected(converter->input);
        message->output_connected = MidiLinkConnected(converter->output);
        message->counts = converter->counts;
        message->report_count = converter->report_count < message->report_capacity ?
                                converter->report_count : message->report_capacity;
        if (message->report_count)
            memcpy(message->reports, converter->reports,
                   message->report_count * sizeof(*message->reports));
        ReplyMsg(&message->message);
    }
    return stop;
}

/* ---- start and end ---- */

static struct MidiLink *add_link(struct converter *converter, LONG type, const char *cluster)
{
    struct TagItem tags[] = {
        {MLINK_Name, (IPTR)cluster},
        {MLINK_Location, (IPTR)cluster},
        /* A receiver only. Clock, start, stop and song position mean nothing to an MT-32. It does
         * know Active Sensing, but nothing here keeps its time: see the document. */
        {type == MLTYPE_Receiver ? MLINK_EventMask : TAG_IGNORE, CMF_Channel | CMF_SysEx},
        {TAG_DONE, 0}
    };

    return AddMidiLinkA(converter->node, type, tags);
}

static const char *open_converter(struct converter *converter,
                                  const struct mh_mt32gm_options *options)
{
    struct TagItem tags[] = {
        {MIDI_Name, (IPTR)"MIDIHub MT-32"},
        {MIDI_ClientType, CCType_EventProcessor},
        {MIDI_MsgQueue, MESSAGE_QUEUE},
        {MIDI_SysExSize, SYSEX_QUEUE},
        {MIDI_RecvSignal, 0},
        {MIDI_PartSignal, 0},
        {TAG_DONE, 0}
    };

    CamdBase = OpenLibrary((CONST_STRPTR)"camd.library", 40);
    if (!CamdBase)
        return "camd.library 40 or newer is unavailable";
    converter->midi_signal = AllocSignal(-1);
    converter->link_signal = AllocSignal(-1);
    if (converter->midi_signal < 0 || converter->link_signal < 0)
        return "no free signal";
    tags[4].ti_Data = (IPTR)converter->midi_signal;
    /* A camd.library that does not know this tag ignores it; RESEND does the same by hand. */
    tags[5].ti_Data = (IPTR)converter->link_signal;
    converter->node = CreateMidiA(tags);
    converter->control = CreateMsgPort();
    if (!converter->node || !converter->control)
        return "not enough memory";
    converter->control->mp_Node.ln_Name = (char *)MIDIHUB_MT32_PORT;
    Forbid();
    if (!FindPort((CONST_STRPTR)MIDIHUB_MT32_PORT)) {
        AddPort(converter->control);
        converter->control_public = 1;
    }
    Permit();
    if (!converter->control_public)
        return "service is already running";
    converter->output = add_link(converter, MLTYPE_Sender, MIDIHUB_MT32_OUTPUT);
    if (!converter->output)
        return "cannot send on " MIDIHUB_MT32_OUTPUT;
    mh_mt32gm_init(&converter->gm, options, send_message, keep_report, converter);
    converter->receivers = count_receivers(converter);
    mh_mt32gm_begin(&converter->gm);
    converter->input = add_link(converter, MLTYPE_Receiver, MIDIHUB_MT32_INPUT);
    if (!converter->input)
        return "cannot receive on " MIDIHUB_MT32_INPUT;
    return NULL;
}

static void close_converter(struct converter *converter)
{
    struct mh_mt32_message *message;

    if (converter->input)
        RemoveMidiLink(converter->input);
    if (converter->output) {
        mh_mt32gm_end(&converter->gm);
        RemoveMidiLink(converter->output);
    }
    if (converter->node)
        DeleteMidi(converter->node);
    if (converter->link_signal >= 0)
        FreeSignal(converter->link_signal);
    if (converter->midi_signal >= 0)
        FreeSignal(converter->midi_signal);
    if (CamdBase)
        CloseLibrary(CamdBase);
    CamdBase = NULL;
    /* Last, so that no port means that nothing of the service is left. */
    if (converter->control) {
        Forbid();
        if (converter->control_public)
            RemPort(converter->control);
        while ((message = (struct mh_mt32_message *)GetMsg(converter->control)) != NULL) {
            message->result = -1;
            ReplyMsg(&message->message);
        }
        Permit();
        DeleteMsgPort(converter->control);
    }
}

static void run_converter(struct converter *converter)
{
    ULONG midi = 1UL << converter->midi_signal, link = 1UL << converter->link_signal;
    ULONG control = 1UL << converter->control->mp_SigBit;

    for (;;) {
        ULONG signals = Wait(SIGBREAKF_CTRL_C | midi | link | control);

        if (signals & SIGBREAKF_CTRL_C)
            return;
        if (signals & link)
            check_receivers(converter);
        if (signals & midi)
            receive_midi(converter);
        if ((signals & control) && handle_control(converter))
            return;
    }
}

static int usage(void)
{
    fputs("Usage: MIDIHubMT32 [--bender-range 0-24] [--instrument 1-128]\n"
          "       MIDIHubMT32 STATUS|RESEND|STOP\n", stderr);
    return 20;
}

static int read_number(const char *text, long least, long most, uint8_t *value)
{
    char *end;
    long number = strtol(text, &end, 10);

    if (end == text || *end || number < least || number > most)
        return -1;
    *value = (uint8_t)number;
    return 0;
}

int main(int argc, char **argv)
{
    struct mh_mt32gm_options options = mh_mt32gm_defaults;
    struct converter *converter;
    const char *problem;
    int arg;

    if (argc == 2 && strcmp(argv[1], "STATUS") == 0)
        return send_control(MH_MT32_STATUS);
    if (argc == 2 && strcmp(argv[1], "RESEND") == 0)
        return send_control(MH_MT32_RESEND);
    if (argc == 2 && strcmp(argv[1], "STOP") == 0)
        return send_control(MH_MT32_STOP);
    for (arg = 1; arg + 1 < argc; arg += 2) {
        if (strcmp(argv[arg], "--bender-range") == 0) {
            if (read_number(argv[arg + 1], 0, 24, &options.bender_range))
                return usage();
        } else if (strcmp(argv[arg], "--instrument") == 0) {
            if (read_number(argv[arg + 1], 1, 128, &options.instrument))
                return usage();
        } else {
            return usage();
        }
    }
    if (arg != argc)
        return usage();
    converter = calloc(1, sizeof(*converter));
    if (!converter) {
        fputs("MIDIHubMT32: not enough memory\n", stderr);
        return 20;
    }
    converter->midi_signal = converter->link_signal = -1;
    problem = open_converter(converter, &options);
    if (problem) {
        fprintf(stderr, "MIDIHubMT32: %s\n", problem);
    } else {
        printf("MIDIHubMT32: running, from '%s' to '%s'\n", MIDIHUB_MT32_INPUT,
               MIDIHUB_MT32_OUTPUT);
        fflush(stdout);
        run_converter(converter);
    }
    close_converter(converter);
    if (!problem)
        print_state(&converter->counts, converter->reports, converter->report_count);
    free(converter);
    return problem ? 20 : 0;
}

#else
#include <stdio.h>
int main(void)
{
    fputs("MIDIHubMT32 is an AROS CAMD service\n", stderr);
    return 1;
}
#endif
