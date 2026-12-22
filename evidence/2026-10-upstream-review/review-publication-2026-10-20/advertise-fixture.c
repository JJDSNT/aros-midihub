#include "mdns_advertise_mock.h"
/*
    Copyright (C) 2026, The AROS Development Team. All rights reserved.
*/








/* The library's calls take their base from this name. */
struct Library *BonamiBase;

void netmidi_discovery_init(struct netmidi_discovery *discovery)
{
    memset(discovery, 0, sizeof(*discovery));
}

int netmidi_discovery_add_text(struct netmidi_discovery *discovery,
                               const char *name, const char *type,
                               uint16_t port, const char *text,
                               uint32_t seconds)
{
    if (!discovery || !name || !type || !port ||
        discovery->count == NETMIDI_DISCOVERY_SERVICES)
        return -1;
    discovery->service[discovery->count].name = name;
    discovery->service[discovery->count].type = type;
    discovery->service[discovery->count].port = port;
    discovery->service[discovery->count].text = text;
    discovery->service[discovery->count].seconds = seconds;
    discovery->service[discovery->count].reference = NULL;
    ++discovery->count;
    return 0;
}

int netmidi_discovery_add(struct netmidi_discovery *discovery,
                          const char *name, const char *type, uint16_t port)
{
    return netmidi_discovery_add_text(discovery, name, type, port, NULL, 0);
}

int netmidi_discovery_item(char *text, unsigned long size, const char *key,
                           const char *value)
{
    unsigned long start, out;
    const char *part[3];
    int p;

    if (!text || !size || !key || !value)
        return -1;
    for (start = 0; start < size && text[start]; ++start)
        ;
    if (start == size)
        return -1;
    out = start;
    part[0] = key;
    part[1] = "=";
    part[2] = value;
    if (out && out + 1 < size)
        text[out++] = ' ';
    for (p = 0; p < 3; ++p) {
        const char *c;

        for (c = part[p]; *c; ++c) {
            if (out + 3 > size) {
                text[start] = 0;
                return -1;
            }
            if (*c == ' ' || *c == '\\')
                text[out++] = '\\';
            text[out++] = *c;
        }
    }
    text[out] = 0;
    return 0;
}




/* The service went away: what it held for us went with it. */
static void forget(struct netmidi_discovery *discovery)
{
    int i;
    if (discovery->engine)
        CloseMDNSEngine();
    discovery->engine = 0;
    for (i = 0; i < discovery->count; ++i)
        discovery->service[i].reference = NULL;
}

int netmidi_discovery_poll(struct netmidi_discovery *discovery, uint64_t now)
{
    int registered = 0;
    int pending = 0;
    int i;

    if (!discovery)
        return -1;
    for (i = 0; i < discovery->count; ++i) {
        if (discovery->service[i].reference)
            ++registered;
        else
            ++pending;
    }
    if (!discovery->count && !pending)
        return 0;
    if (discovery->last_attempt && now - discovery->last_attempt < 100000)
        return registered;
    discovery->last_attempt = now ? now : 1;

    if (!discovery->library) {
        discovery->library = OpenLibrary((CONST_STRPTR)"bonami.library", 40);
        BonamiBase = discovery->library;
        if (!discovery->library)
            return -1;
    }
    if (!discovery->engine) {
        if (OpenMDNSEngine() != MDNS_OK)
            return registered;      /* mdnsd is not running, yet */
        discovery->engine = 1;
    }
    /* A successful registration is not proof that mdnsd is still the same
       process. A harmless update validates its handle even if the daemon
       stopped and restarted between polls. On success mdnsd also refreshes
       the announcement; the check is bounded to once per ten seconds.
       No private daemon data or callback API is needed. */
    for (i = 0; i < discovery->count; ++i) {
        struct TagItem unchanged[] = { { TAG_DONE, 0 } };
        LONG result;

        if (!discovery->service[i].reference)
            continue;
        result = UpdateServiceA(discovery->service[i].reference, unchanged);
        if (result == MDNSERR_NOENGINE || result == MDNSERR_NOTFOUND ||
            result == MDNSERR_BADPARAM) {
            forget(discovery);
            return 0;
        }
    }
    for (i = 0; i < discovery->count; ++i) {
        /* the service writes the registration where the tag says */
        struct TagItem tags[] = {
            { MDNS_ServiceName, (IPTR)discovery->service[i].name },
            { MDNS_ServiceType, (IPTR)discovery->service[i].type },
            { MDNS_Port, (IPTR)discovery->service[i].port },
            { MDNS_RegisterRef, (IPTR)&discovery->service[i].reference },
            { TAG_IGNORE, 0 },
            { TAG_IGNORE, 0 },
            { TAG_DONE, 0 }
        };
        LONG result;

        if (discovery->service[i].reference)
            continue;
        if (discovery->service[i].text) {
            tags[4].ti_Tag = MDNS_TXTRecord;
            tags[4].ti_Data = (IPTR)discovery->service[i].text;
        }
        if (discovery->service[i].seconds) {
            tags[5].ti_Tag = MDNS_TimeToLive;
            tags[5].ti_Data = (IPTR)discovery->service[i].seconds;
        }
        result = RegisterServiceA(tags);
        if (result != MDNS_OK)
            discovery->service[i].reference = NULL;
        if (discovery->service[i].reference) {
            ++registered;
        } else if (result == MDNSERR_NOENGINE) {
            forget(discovery);
            return 0;
        }
    }
    return registered;
}

void netmidi_discovery_close(struct netmidi_discovery *discovery)
{
    int i;

    if (!discovery || !discovery->library)
        return;
    BonamiBase = discovery->library;
    for (i = 0; i < discovery->count; ++i) {
        if (discovery->service[i].reference)
            DeregisterService(discovery->service[i].reference);
        discovery->service[i].reference = NULL;
    }
    if (discovery->engine)
        CloseMDNSEngine();
    discovery->engine = 0;
    CloseLibrary(discovery->library);
    discovery->library = NULL;
    BonamiBase = NULL;
}


int main(void)
{
    struct netmidi_discovery d;
    unsigned long checks = 0;
#define CHECK(condition) do { assert(condition); ++checks; } while (0)
    netmidi_discovery_init(&d);
    CHECK(netmidi_discovery_poll(&d, 1) == 0 && !opens);
    CHECK(netmidi_discovery_add(&d, "AROS Test", "_apple-midi._udp", 5004) == 0);
    library_available = 0;
    CHECK(netmidi_discovery_poll(&d, 1) == -1 && !registrations);
    library_available = 1;
    available = 0;
    CHECK(netmidi_discovery_poll(&d, 100001) == 0 && !registrations);
    available = 1;
    CHECK(netmidi_discovery_poll(&d, 200001) == 1 && active && registrations == 1);
    CHECK(netmidi_discovery_poll(&d, 200002) == 1 && !refreshes);
    CHECK(netmidi_discovery_poll(&d, 300001) == 1 && refreshes == 1);
    available = 0;
    CHECK(netmidi_discovery_poll(&d, 400001) == 0 && !d.engine && !d.service[0].reference);
    available = 1;
    ++generation;
    CHECK(netmidi_discovery_poll(&d, 500001) == 1 && registrations == 2);
    /* Fast restart: the process was never observed absent. */
    ++generation;
    CHECK(netmidi_discovery_poll(&d, 600001) == 0 && !d.service[0].reference);
    CHECK(netmidi_discovery_poll(&d, 700001) == 1 && registrations == 3);
    /* A restarted daemon may have reused an ID owned by another task. */
    forced_update = MDNSERR_BADPARAM;
    CHECK(netmidi_discovery_poll(&d, 800001) == 0 && !d.engine);
    forced_update = 0;
    CHECK(netmidi_discovery_poll(&d, 900001) == 1 && registrations == 4);
    /* Transient memory failure does not discard a valid registration. */
    forced_update = MDNSERR_NOMEM;
    CHECK(netmidi_discovery_poll(&d, 1000001) == 1 && d.service[0].reference);
    forced_update = 0;
    netmidi_discovery_close(&d);
    CHECK(!active && !d.library && !d.engine && !d.service[0].reference);
    CHECK(withdrawals == 1 && releases == 4);
    netmidi_discovery_close(&d);
    CHECK(withdrawals == 1);
    printf("PASS %lu advertisement lifecycle checks\n", checks);
    return 0;
}
