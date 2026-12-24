#ifndef MIDIHUB_MT32_CONTROL_H
#define MIDIHUB_MT32_CONTROL_H

#ifdef __AROS__
#include <exec/ports.h>
#include <midihub/mt32gm.h>

/* Public while the converter runs, like the router's port. Its task also stops with Ctrl-C. */
#define MIDIHUB_MT32_PORT "MIDIHub.MT32"

#define MIDIHUB_MT32_INPUT "MIDIHub MT-32 In"
#define MIDIHUB_MT32_OUTPUT "MIDIHub MT-32 Out"

/* More substitutions than this are counted, not kept. */
#define MH_MT32_REPORT_MAX 256

enum mh_mt32_command {
    MH_MT32_STATUS = 1,
    MH_MT32_RESEND,
    MH_MT32_STOP
};

struct mh_mt32_counts {
    ULONG received;         /* messages, with SysEx */
    ULONG sent;
    ULONG ignored;          /* messages that the MT-32 does not know, or without a part */
    ULONG sysex_taken;
    ULONG sysex_ignored;    /* for another device, damaged, or too long for an MT-32 */
    ULONG sysex_lost;       /* times that CAMD had no room for one: at least so many */
    ULONG overflows;        /* times that CAMD had no room for other messages */
    ULONG errors;           /* times that a MIDI interface reported damaged input */
    ULONG substitutions;
};

struct mh_mt32_message {
    struct Message message;
    ULONG command;
    LONG result;
    LONG input_connected, output_connected;
    struct mh_mt32_counts counts;
    /* The caller's memory for the substitutions; the service fills it. */
    struct mh_mt32gm_report *reports;
    ULONG report_capacity;
    ULONG report_count;
};
#endif

#endif
