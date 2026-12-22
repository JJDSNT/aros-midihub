#include "netinfo_waiters_mock.h"
static int NetInfo__DevOpen(LIBBASETYPEPTR LIBBASE,
    struct IORequest *req,
    ULONG unit,
    ULONG flags
)
{
    D(bug("[NetInfo] %s()\n", __func__));

    req->io_Error  = IOERR_OPENFAIL;

    /* Enforce single threading so we can Wait() */
    ObtainSemaphore(LIBBASE->nid_Lock);
    if (unit >= NETINFO_UNITS)
        goto zap;

    /* Expunge may already have asked this worker to exit. Do not attach
     * a unit to maps it is about to free. Drop the lock while waiting,
     * since the worker needs it to finish its cleanup. */
    while (LIBBASE->nid_Task != NULL && LIBBASE->nid_Death != NULL &&
           LIBBASE->nid_Death->mn_Node.ln_Type != NT_MESSAGE) {
        ReleaseSemaphore(LIBBASE->nid_Lock);
        Delay(1);
        ObtainSemaphore(LIBBASE->nid_Lock);
    }

    /*
     * Create device task if necessary
     */
    while (LIBBASE->nid_Task == NULL) {
        struct MsgPort *mp;
        struct Message *msg;
        struct Process *task;

        LIBBASE->nid_DOSBase = OpenLibrary("dos.library",37L);
        if (LIBBASE->nid_DOSBase == NULL)
            break;

        /* A previous worker may still be leaving: expunge tracks one. */
        while (LIBBASE->nid_WorkerID != 0 &&
               FindTaskByPID(LIBBASE->nid_WorkerID) != NULL)
            Delay(1);
        LIBBASE->nid_WorkerID = 0;

        mp = CreateMsgPort();
        if (mp == NULL)
            break;
        msg = CreateIORequest(mp, sizeof(*msg));
        if (msg) {
            /* Create new process, wait for the message */
            msg->mn_Node.ln_Type = NT_MESSAGE;
            msg->mn_Node.ln_Name = (void *)LIBBASE;
            task = CreateNewProcTags(NP_Entry, NetInfoStartup,
                                     NP_Priority, NID_PRIORITY,
                                     NP_Name, MOD_NAME_STRING,
                                     NP_ExitData, msg,
                                     TAG_END);
            do {
                Wait(1L << mp->mp_SigBit);
            } while (GetMsg(mp) != msg);

            DeleteIORequest(msg);
        }
        DeleteMsgPort(mp);
        break;
    }

    if (LIBBASE->nid_Task == NULL)
        goto zap;

    D(bug("[NetInfo] %s: initializing unit...\n", __func__));

    /* OK, create a new unit structure, fill in a request and return */
    req->io_Device = (struct Device *) LIBBASE;
    if ((req->io_Unit = CreateNewUnit(LIBBASE, unit)) != NULL) {
        D(bug("[NetInfo] %s: unit @ 0x%p\n", __func__, req->io_Unit));
        req->io_Error = 0;
    }
zap:
    if (req->io_Error != 0) {
        req->io_Unit = (struct Unit *) -1;
        req->io_Device = (struct Device *) -1;
    }

    ReleaseSemaphore(LIBBASE->nid_Lock);

    D(bug("[NetInfo] %s: returning %s\n", __func__, req->io_Error ? "FALSE" : "TRUE"));

    return req->io_Error ? FALSE : TRUE;
}
static int NetInfo__DevExpunge(LIBBASETYPEPTR LIBBASE)
{
    int ready = FALSE;

    D(bug("[NetInfo] %s()\n", __func__));

    if (AttemptSemaphore(LIBBASE->nid_Lock)) {
        if (LIBBASE->nid_Task) {
            if (LIBBASE->nid_Death && LIBBASE->nid_Death->mn_Node.ln_Type == NT_MESSAGE)
                ReplyMsg(LIBBASE->nid_Death);
        } else if (LIBBASE->nid_WorkerID == 0 ||
                   FindTaskByPID(LIBBASE->nid_WorkerID) == NULL) {
            /* Exec removes the worker only after it has left this module
             * for DOS's exit code. Forbid() alone would not stop it on
             * another CPU. */
            LIBBASE->nid_WorkerID = 0;
            ready = TRUE;
        }
        ReleaseSemaphore(LIBBASE->nid_Lock);
    }
    /* The worker still needs this module and its auto-opened libraries. */
    return ready;
}
static int checks, failures;
#define CHECK(e, label) do { ++checks; if (!(e)) { ++failures; printf("FAIL %s\n", label); } } while (0)

static void run_case(ULONG other_waiters, int fail_open)
{
    struct Base base;
    struct IORequest request;
    memset(&base, 0, sizeof(base));
    memset(&request, 0, sizeof(request));
    active = &base;
    base.nid_Task = &process;
    base.nid_WorkerID = 7;
    base.nid_OpenWaiters = other_waiters;
    base.nid_Death = &death;
    death.mn_Node.ln_Type = NT_REPLYMSG;
    worker_alive = 1;
    library_fails = fail_open;
    expunge_calls = unload_allowed = 0;
    observed_waiters = 0;
    CHECK(NetInfo__DevOpen(&base, &request, 0, 0) == !fail_open, "open result");
    CHECK(expunge_calls == 2, "two expunges while the opener is sleeping");
    CHECK(unload_allowed == 0, "no expunge may unload an active waiting opener");
    CHECK(observed_waiters == other_waiters + 1, "waiting opener is counted before dropping its lock");
    CHECK(base.nid_OpenWaiters == other_waiters, "opener count restored after reacquiring lock");
    CHECK(base.nid_Lock->held == 0, "callback releases its lock");
    if (fail_open)
        CHECK(request.io_Error == IOERR_OPENFAIL, "failed restart remains an open failure");
    else
        CHECK(request.io_Error == 0 && request.io_Unit == &unit && base.nid_WorkerID == 99,
              "successful open uses a new worker");
    base.nid_Task = NULL;
    base.nid_Death = NULL;
    worker_alive = 0;
    base.nid_WorkerID = 0;
    CHECK(NetInfo__DevExpunge(&base) == (other_waiters == 0), "remaining openers still prevent expunge");
    base.nid_OpenWaiters = 0;
    CHECK(NetInfo__DevExpunge(&base), "expunge succeeds after all opens and workers leave");
}

int main(void)
{
    struct Base base;
    struct IORequest request;
    run_case(0, 0);
    run_case(2, 0);
    run_case(0, 1);
    memset(&base, 0, sizeof(base));
    memset(&request, 0, sizeof(request));
    active = &base;
    CHECK(!NetInfo__DevOpen(&base, &request, NETINFO_UNITS, 0), "invalid unit fails");
    CHECK(!base.nid_OpenWaiters && !base.nid_Lock->held, "invalid unit leaks no waiter or lock");
    base.nid_Lock->held = 1;
    CHECK(!NetInfo__DevExpunge(&base), "busy device lock still prevents expunge");
    base.nid_Lock->held = 0;
    base.nid_WorkerID = 13;
    worker_alive = 1;
    CHECK(!NetInfo__DevExpunge(&base), "worker ID still prevents premature unload");
    worker_alive = 0;
    CHECK(NetInfo__DevExpunge(&base), "completed worker allows expunge");
    printf("WAITING-OPEN %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
