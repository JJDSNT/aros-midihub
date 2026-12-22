#include "/home/jaime/aros-midihub/tests/review/usbmidi_tx_mock.h"
struct CAMDAdapter
{
    APTR                ca_ActivateFunc;  /* activate function -- filled by CAMD Driver */
    BOOL                ca_IsOpen;        /* TRUE if opened */
    struct Hook         ca_CAMDRXFunc;    /* RX function in CAMD driver */
    struct Interrupt    ca_CAMDTXFunc;    /* TX function in CAMD driver (internal) */
    ULONG               ca_PortNum;       /* Port Number -- filled by OpenPort() */
    APTR                ca_TXFunc;        /* TX Function -- filled by OpenPort() */
    APTR                ca_RXFunc;        /* RX Function -- filled by OpenPort() */
    APTR                ca_UserData;      /* Handler user data -- filled by OpenPort() */
    UBYTE              *ca_TXBuffer;      /* Ringbuffer to send data (to USB) */
    ULONG               ca_TXBufSize;     /* Size of ringbuffer */
    ULONG               ca_TXWritePos;    /* Writing position */
    BOOL                ca_TXPending;     /* CAMD may have bytes beyond this batch */
    ULONG               ca_TXReadPos;     /* Bytes already sent */
    struct MsgPort     *ca_MsgPort;       /* Pointer to MsgPort to signal task for TX data ready */
    BOOL                ca_SysExMode;     /* is in SysEx sending mode */
    ULONG               ca_SysExData;     /* three bytes of sysex information */
    UWORD               ca_SysExNum;      /* number of sysex bytes */
};
struct CAMDPortSet {struct CAMDAdapter cps_Adapters[16];};
struct NepClassHid {UBYTE *nch_EPOutBuf; void *nch_EPOutPipe; struct CAMDPortSet *nch_Ports;};
static AROS_INTH1(GetFromCAMD, struct CAMDAdapter *, port)
{
    AROS_INTFUNC_INIT

    ULONG val, pos, sent = 0;
    struct MsgPort *mp = port->ca_MsgPort;

    camdTransmitFunc portTransmit = (camdTransmitFunc)port->ca_TXFunc;

    if (mp == NULL)
    {
        /* The device is unplugged. Drop what CAMD has queued, or a client
           sending to the port would wait for room forever. */
        while (portTransmit(port->ca_UserData) <= 0xff)
            ;
        port->ca_TXPending = FALSE;
        return FALSE;
    }

    port->ca_TXPending = TRUE;
    do
    {
        pos = port->ca_TXWritePos;
        if (((pos + 1) & (port->ca_TXBufSize - 1)) == port->ca_TXReadPos)
            break;
        val = portTransmit(port->ca_UserData);
        if (val > 0xff)
        {
            port->ca_TXPending = FALSE;
            break;
        }
        port->ca_TXBuffer[pos] = val;
        pos++;
        pos &= port->ca_TXBufSize - 1;
        port->ca_TXWritePos = pos;
        sent++;
    } while (sent < 100); /* bound interrupt work; the consumer requests more */

    Signal(mp->mp_SigTask, (1 << mp->mp_SigBit));

    return FALSE;

    AROS_INTFUNC_EXIT
}
void nParseMidiOut(struct NepClassHid *nch)
{
    UBYTE *out = nch->nch_EPOutBuf;
    UWORD goodpkt = 0;
    UWORD cnt;
    struct CAMDAdapter *ca;
    ca = nch->nch_Ports->cps_Adapters;
    for(cnt = 0; cnt < 16; cnt++)
    {
        if(ca->ca_IsOpen && ca->ca_TXReadPos != ca->ca_TXWritePos)
        {
            ULONG before = ca->ca_TXReadPos;
            ULONG chan = ca->ca_PortNum<<4;
            ULONG mask = ca->ca_TXBufSize - 1;
            ULONG len = (ca->ca_TXWritePos + ca->ca_TXBufSize - ca->ca_TXReadPos) & mask;
            UBYTE *buf = ca->ca_TXBuffer;
            UBYTE cmd;
            if(len > 100)
            {
                KPRINTF(1, ("TXWritePos=%ld, TXReadPos=%ld, len=%ld", ca->ca_TXWritePos, ca->ca_TXReadPos, len));
            }
            //KPRINTF(1, ("Data OUT %ld\n", len));
            do
            {
                cmd = buf[ca->ca_TXReadPos];
                if(cmd & 0x80)
                {
                    if(ca->ca_SysExMode && (cmd != 0xf0) && (cmd != 0xf7))
                    {
                        KPRINTF(10, ("SysEx Paused\n"));
                        // sysex paused
                        ca->ca_SysExMode = 2;
                    }
                    switch(cmd>>4)
                    {
                        case 0x8:
                        case 0x9:
                        case 0xa:
                        case 0xb:
                        case 0xe:
                            if(len < 3)
                            {
                                len = 0;
                                break;
                            }
                            len -= 3;
                            *out++ = (cmd >> 4) | chan;
                            *out++ = cmd;
                            ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                            *out++ = buf[ca->ca_TXReadPos];
                            ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                            *out++ = buf[ca->ca_TXReadPos];
                            ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                            goodpkt++;
                            break;

                        case 0xc:
                        case 0xd:
                            if(len < 2)
                            {
                                len = 0;
                                break;
                            }
                            len -= 2;
                            *out++ = (cmd >> 4) | chan;
                            *out++ = cmd;
                            ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                            *out++ = buf[ca->ca_TXReadPos];
                            ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                            *out++ = 0;
                            goodpkt++;
                            break;

                        case 0xf:
                            switch(cmd & 0xf)
                            {
                                case 0x0: // SysEx start
                                    KPRINTF(10, ("SysEx Starts\n"));
                                    if(!ca->ca_SysExMode)
                                    {
                                        ca->ca_SysExMode = 1;
                                        ca->ca_SysExData = cmd;
                                        ca->ca_SysExNum = 1;
                                    }
                                    len--;
                                    ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                                    break;

                                case 0x2: // SPP
                                    if(len < 3)
                                    {
                                        len = 0;
                                        break;
                                    }
                                    len -= 3;
                                    *out++ = 0x3|chan;
                                    *out++ = cmd;
                                    ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                                    *out++ = buf[ca->ca_TXReadPos];
                                    ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                                    *out++ = buf[ca->ca_TXReadPos];
                                    ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                                    goodpkt++;
                                    break;

                                case 0x3: // SongSelect
                                    if(len < 2)
                                    {
                                        len = 0;
                                        break;
                                    }
                                    len -= 2;
                                    *out++ = 0x2|chan;
                                    *out++ = cmd;
                                    ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                                    *out++ = buf[ca->ca_TXReadPos];
                                    ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                                    *out++ = 0;
                                    goodpkt++;
                                    break;

                                case 0x7: // SysEx Ends
                                    len--;
                                    ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                                    if(ca->ca_SysExMode)
                                    {
                                        KPRINTF(10, ("SysEx Ends\n"));
                                        if(ca->ca_SysExMode == 2)
                                        {
                                            KPRINTF(10, ("SysEx Resume\n"));
                                            // was paused, continue
                                            ca->ca_SysExMode = 1;
                                            break;
                                        }

                                        if(ca->ca_SysExNum == 0)
                                        {
                                            *out++ = 0x5|chan;
                                            *out++ = cmd;
                                            *out++ = 0;
                                            *out++ = 0;
                                        }
                                        else if(ca->ca_SysExNum == 1)
                                        {
                                            *out++ = 0x6|chan;
                                            *out++ = ca->ca_SysExData;
                                            *out++ = cmd;
                                            *out++ = 0;
                                        } else {
                                            *out++ = 0x7|chan;
                                            *out++ = ca->ca_SysExData>>8;
                                            *out++ = ca->ca_SysExData;
                                            *out++ = cmd;
                                        }
                                        KPRINTF(10, ("LastPkt: %08lx\n", *((ULONG *) &out[-4])));
                                        goodpkt++;
                                        ca->ca_SysExMode = 0;
                                    } else {
                                        KPRINTF(10, ("SysEx End Ignored\n"));
                                    }
                                    break;

                                case 0x8: // Timing Clock.
                                case 0x9: // Undefined.  (Reserved)
                                case 0xa: // Start.
                                case 0xb: // Continue.
                                case 0xc: // Stop.
                                case 0xd: // Undefined.  (Reserved)
                                case 0xe: // Active Sensing.
                                case 0xf: // Reset.
                                    len--;
                                    *out++ = 0xf|chan;
                                    *out++ = cmd;
                                    ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                                    *out++ = 0;
                                    *out++ = 0;
                                    goodpkt++;
                                    break;
                            }
                            break;
                    }
                    if(!len)
                    {
                        break;
                    }
                } else {
                    if(ca->ca_SysExMode)
                    {
                        ca->ca_SysExData <<= 8;
                        ca->ca_SysExData |= cmd;
                        ca->ca_SysExNum++;
                        if(ca->ca_SysExNum == 3)
                        {
                            KPRINTF(1, ("Cont 3B SysEx %06lx\n", ca->ca_SysExData));
                            *out++ = 0x4|chan;
                            *out++ = (ca->ca_SysExData >> 16) & 0xff;
                            *out++ = (ca->ca_SysExData >> 8) & 0xff;
                            *out++ = ca->ca_SysExData & 0xff;
                            goodpkt++;
                            ca->ca_SysExData = 0;
                            ca->ca_SysExNum = 0;
                        }
                    }
                    len--;
                    ca->ca_TXReadPos = (ca->ca_TXReadPos+1) & mask;
                }
            } while(len && (goodpkt < 2040));
            /* ActivateXmit is called once for a SysEx, not once per batch.
               Pull another bounded batch after making room, including when
               a partial short message remains at the end of this one. */
            if(ca->ca_TXPending && ca->ca_TXReadPos != before)
            {
                Cause(&ca->ca_CAMDTXFunc);
            }
        }
        ca++;
    }
    if(goodpkt)
    {
        //KPRINTF(1, ("Sending %ld pkts\n", goodpkt));
        psdDoPipe(nch->nch_EPOutPipe, nch->nch_EPOutBuf, (ULONG) goodpkt<<2);
    }
}
#include "/home/jaime/aros-midihub/tests/review/usbmidi_tx_cases.c"
