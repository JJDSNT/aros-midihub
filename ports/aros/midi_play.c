/* Plays a Standard MIDI File to a CAMD input of the user's choice, such as MIDIHub Synth, a MIDI
 * device, or MIDIHub MT-32 In for music written for the MT-32. Messages are sent unchanged. */
#include <midihub/smf.h>

#if defined(__AROS__) || defined(__amigaos__) || defined(AMIGA)
#include <devices/timer.h>
#include <dos/dos.h>
#include <exec/libraries.h>
#include <midi/camd.h>
#include <proto/camd.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/timer.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Library *CamdBase;
struct Device *TimerBase;

struct player {
    struct mh_smf smf;
    uint8_t *file, *sysex;
    size_t size;
    struct MidiNode *node;
    struct MidiLink *output;
    struct MsgPort *port;
    struct timerequest *timer;
    int timer_open;
    ULONG messages, sysex_messages;
};

static const char *read_file(struct player *player, const char *name)
{
    BPTR file = Open((CONST_STRPTR)name, MODE_OLDFILE);
    LONG size = -1;

    if (!file)
        return "cannot open the file";
    if (Seek(file, 0, OFFSET_END) >= 0)
        size = Seek(file, 0, OFFSET_BEGINNING);
    if (size > 0) {
        player->file = malloc(size);
        player->sysex = malloc(size);
        if (player->file && player->sysex && Read(file, player->file, size) == size)
            player->size = size;
    }
    Close(file);
    if (!player->size)
        return "cannot read the file";
    return mh_smf_open(&player->smf, player->file, player->size, player->sysex) ?
           "this is not a MIDI file of format 0 or 1" : NULL;
}

static const char *open_player(struct player *player, const char *destination)
{
    struct TagItem node_tags[] = {{MIDI_Name, (IPTR)"MIDIHub Play"}, {TAG_DONE, 0}};
    struct TagItem link_tags[] = {{MLINK_Location, (IPTR)destination}, {TAG_DONE, 0}};

    CamdBase = OpenLibrary((CONST_STRPTR)"camd.library", 40);
    if (!CamdBase)
        return "camd.library 40 or newer is unavailable";
    player->port = CreateMsgPort();
    player->timer = player->port ? (struct timerequest *)CreateIORequest(player->port, sizeof(*player->timer)) : NULL;
    player->node = CreateMidiA(node_tags);
    if (!player->timer || !player->node)
        return "not enough memory";
    if (OpenDevice((CONST_STRPTR)"timer.device", UNIT_MICROHZ, (struct IORequest *)player->timer, 0))
        return "timer.device is unavailable";
    player->timer_open = 1;
    TimerBase = player->timer->tr_node.io_Device;
    player->output = AddMidiLinkA(player->node, MLTYPE_Sender, link_tags);
    if (!player->output)
        return "cannot send to this destination";
    return MidiLinkConnected(player->output) ? NULL :
           "nothing receives on this destination; LIST shows those that exist";
}

static void close_player(struct player *player)
{
    if (player->output)
        RemoveMidiLink(player->output);
    if (player->node)
        DeleteMidi(player->node);
    if (player->timer_open)
        CloseDevice((struct IORequest *)player->timer);
    if (player->timer)
        DeleteIORequest((struct IORequest *)player->timer);
    if (player->port)
        DeleteMsgPort(player->port);
    if (CamdBase)
        CloseLibrary(CamdBase);
    free(player->file);
    free(player->sysex);
}

/* Waits until so long after the start. 0 when the user wants to stop. */
static int wait_until(struct player *player, const struct timeval *start, uint64_t microseconds)
{
    struct timeval now;
    int64_t left;

    GetSysTime(&now);
    left = (int64_t)microseconds - ((int64_t)now.tv_secs - (int64_t)start->tv_secs) * 1000000 -
           ((int64_t)now.tv_micro - (int64_t)start->tv_micro);
    if (left > 0) {
        ULONG signals;

        player->timer->tr_node.io_Command = TR_ADDREQUEST;
        player->timer->tr_time.tv_secs = (ULONG)(left / 1000000);
        player->timer->tr_time.tv_micro = (ULONG)(left % 1000000);
        SendIO((struct IORequest *)player->timer);
        signals = Wait(1UL << player->port->mp_SigBit | SIGBREAKF_CTRL_C);
        if (signals & SIGBREAKF_CTRL_C)
            AbortIO((struct IORequest *)player->timer);
        WaitIO((struct IORequest *)player->timer);
        return !(signals & SIGBREAKF_CTRL_C);
    }
    return !(SetSignal(0, SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C);
}

static void send(struct player *player, const uint8_t *message, size_t length)
{
    if (message[0] == 0xf0) {
        PutSysEx(player->output, (UBYTE *)message);
        ++player->sysex_messages;
    } else {
        PutMidi(player->output, (ULONG)message[0] << 24 | (ULONG)message[1] << 16 |
                                (ULONG)(length > 2 ? message[2] : 0) << 8);
        ++player->messages;
    }
}

static int play(struct player *player)
{
    static const uint8_t ending[] = {64, 123, 121};     /* pedal up, notes off, controllers back */
    struct mh_smf_event event;
    enum mh_smf_result result;
    struct timeval start;
    int going = 1;
    unsigned channel, i;

    GetSysTime(&start);
    while (going && (result = mh_smf_next(&player->smf, &event)) == MH_SMF_EVENT)
        if ((going = wait_until(player, &start, event.microseconds)))
            send(player, event.message, event.length);
    if (going)
        going = wait_until(player, &start, event.microseconds);
    for (channel = 0; channel < 16; ++channel)
        for (i = 0; i < sizeof(ending); ++i)
            PutMidi(player->output, (ULONG)(0xb0 | channel) << 24 | (ULONG)ending[i] << 16);
    printf("MIDIHubPlay: %s, %lu messages and %lu SysEx sent\n",
           !going ? "stopped" : result == MH_SMF_DAMAGED ? "THE FILE IS DAMAGED" : "end",
           (unsigned long)player->messages, (unsigned long)player->sysex_messages);
    return going && result == MH_SMF_DAMAGED ? 10 : 0;
}

/* Every input that something receives on, whoever offers it. */
static int list_destinations(void)
{
    struct MidiCluster *cluster = NULL;
    APTR lock;

    CamdBase = OpenLibrary((CONST_STRPTR)"camd.library", 40);
    if (!CamdBase) {
        fputs("MIDIHubPlay: camd.library 40 or newer is unavailable\n", stderr);
        return 20;
    }
    lock = LockCAMD(CD_Linkages);
    while ((cluster = NextCluster(cluster)) != NULL)
        if (cluster->mcl_Receivers.lh_Head->ln_Succ)
            printf("%s\n", cluster->mcl_Node.ln_Name);
    UnlockCAMD(lock);
    CloseLibrary(CamdBase);
    return 0;
}

int main(int argc, char **argv)
{
    struct player *player;
    const char *problem;
    int result = 20;

    if (argc == 2 && strcmp(argv[1], "LIST") == 0)
        return list_destinations();
    if (argc != 3) {
        fputs("Usage: MIDIHubPlay FILE DESTINATION\n       MIDIHubPlay LIST\n", stderr);
        return 20;
    }
    player = calloc(1, sizeof(*player));
    if (!player) {
        fputs("MIDIHubPlay: not enough memory\n", stderr);
        return 20;
    }
    problem = read_file(player, argv[1]);
    if (!problem)
        problem = open_player(player, argv[2]);
    if (problem)
        fprintf(stderr, "MIDIHubPlay: %s\n", problem);
    else
        result = play(player);
    close_player(player);
    free(player);
    return result;
}

#else
#include <stdio.h>
int main(void)
{
    fputs("MIDIHubPlay is an AROS CAMD program\n", stderr);
    return 1;
}
#endif
