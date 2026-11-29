#include "../ntos.h"
#include "../se/se.h"

#define ETW_START_LOGGER 1
#define ETW_STOP_LOGGER 2
#define ETW_QUERY_LOGGER 3
#define ETW_UPDATE_LOGGER 4
#define ETW_FLUSH_LOGGER 5
#define ETW_REALTIME_CONNECT 11
#define ETW_REALTIME_DISCONNECT 14
#define ETW_REGISTER_PROVIDER 15
#define ETW_RECEIVE_NOTIFICATION 16
#define ETW_SEND_DATA_BLOCK 17
#define ETW_REFERENCE_TIME 25
#define ETW_SET_NOTIFICATION_EVENT 27
#define ETW_MAX_LOGGERS_CODE 42
#define ETW_USED_PROCESSOR_COUNT 44
#define ETW_WOW64_CALLER 0x80000000u
#define ETW_REGISTRATION_SIZE 160
#define ETW_REGISTRATION_HANDLE 24
#define ETW_REGISTRATION_ALL_ACCESS 0x0804
#define ETW_CONSUMER_ALL_ACCESS 0x0400

/* a provider of an enable that does not ignore keyword 0 is told keyword 0 is enabled, ntdll tests that bit. */
#define EVENT_ENABLE_PROPERTY_IGNORE_KEYWORD_0 0x10
#define EVENT_ENABLE_PROPERTY_ENABLE_KEYWORD_0 0x40

#define STATUS_WMI_INSTANCE_NOT_FOUND_ ((NTSTATUS)0xC0000296L)

/* the logger ids windows hands out start at 4, the ones below are the kernel's own. */
#define ETW_MAX_LOGGERS 64
#define ETW_FIRST_LOGGER 4

/* WMI_LOGGER_INFORMATION, as sechost builds it for the start, stop and query of a session. */
#define LI_SIZE 0xB0
#define LI_HANDLE 0x08
#define LI_GUID 0x18
#define LI_CLIENT_CONTEXT 0x28
#define LI_FLAGS 0x2C
#define LI_BUFFER_SIZE 0x30
#define LI_MIN_BUFFERS 0x34
#define LI_MAX_BUFFERS 0x38
#define LI_MAX_FILE_SIZE 0x3C
#define LI_MODE 0x40
#define LI_FLUSH_TIMER 0x44
#define LI_ENABLE_FLAGS 0x48
#define LI_AGE_LIMIT 0x4C
#define LI_NUMBER_OF_BUFFERS 0x60
#define LI_FREE_BUFFERS 0x64
#define LI_EVENTS_LOST 0x68
#define LI_BUFFERS_WRITTEN 0x6C
#define LI_LOG_BUFFERS_LOST 0x70
#define LI_REALTIME_LOST 0x74
#define LI_THREAD_ID 0x78
#define LI_LOG_FILE_NAME 0x80
#define LI_LOGGER_NAME 0x90
#define LI_CONSUMER_COUNT 0xA0

#define MODE_REAL_TIME 0x100
#define MODE_PERSIST_ON_HYBRID_SHUTDOWN 0x800000

/* the notification packet of an enable, ETWP_NOTIFICATION_HEADER and TRACE_ENABLE_INFO after it. */
#define NP_TYPE 0
#define NP_SIZE 4
#define NP_REPLY_REQUESTED 12
#define NP_NOTIFYEE_COUNT 20
#define NP_REG_INDEX 24
#define NP_TARGET_PID 32
#define NP_SOURCE_PID 36
#define NP_DESTINATION 40
#define NP_SOURCE 56
#define NP_IS_ENABLED 72
#define NP_LEVEL 76
#define NP_LOGGER 78
#define NP_PROPERTY 80
#define NP_ANY 88
#define NP_ALL 96
#define NP_FILTER_COUNT 116
#define NP_FILTERS 120
#define NP_ENABLE_SIZE 0x78
#define NP_HEADER_SIZE 0x48
#define NOTIFICATION_ENABLE 3

#define EVENT_FILTER_TYPE_PID 0x80000004u
#define ETW_MAX_PIDS 8

/* the block of NtTraceEvent for EventWrite, read from ntdll and ntoskrnl 26300. */
#define TE_PROPERTY 6
#define TE_DESCRIPTOR 40
#define TE_LEVEL 44
#define TE_KEYWORD 48
#define TE_ACTIVITY 64
#define TE_HAS_RELATED 80
#define TE_DATA_COUNT 84
#define TE_DATA 88
#define TE_RELATED 96
#define TE_SIZE 0x78
#define TE_TYPE_EVENT 0x300
#define ETW_MAX_DATA_DESCRIPTORS 128

/* the record of an event in a buffer: an EVENT_HEADER whose second word is the header type with the marker flags. */
#define EVENT_HEADER_SIZE 80
#define HEADER_TYPE_EVENT64 0xC013
#define HEADER_TYPE_EVENT32 0xC012
#define EVENT_FLAG_EXTENDED_INFO 0x0001
#define EVENT_FLAG_PROCESSOR_INDEX 0x0200
#define EXT_RELATED_ACTIVITYID 1

/* WMI_BUFFER_HEADER, 72 bytes, then the records 8 aligned. */
#define BUFFER_HEADER_SIZE 72
#define BH_SIZE 0
#define BH_SAVED_OFFSET 4
#define BH_CURRENT_OFFSET 8
#define BH_TIMESTAMP 16
#define BH_SEQUENCE 24
#define BH_LINK 32
#define BH_LOGGER 42
#define BH_OFFSET 48
#define BH_FLAG 52
#define BH_TYPE 54

/* the block of a real-time connect, 96 bytes in and out. */
#define RC_SIZE 96
#define RC_LOGGER 0
#define RC_SPACE_SIZE 4
#define RC_SPACE 8
#define RC_BITMAP 16
#define RC_DISCONNECT 24
#define RC_DATA 32
#define RC_LIST 40
#define RC_COUNT 48
#define RC_EVENTS_LOST 56
#define RC_BUFFERS_LOST 64
#define RC_HANDLE 72
#define RC_START_TIME 80
#define RC_START_QPC 88

#define ETW_TAG KI_TAG('E', 't', 'w', 'K')

typedef struct ETW_ENABLE {
    LIST_ENTRY Link;
    USHORT Logger;
    UCHAR Level;
    ULONG Property;
    ULONG64 Any, All;
    ULONG PidCount;
    ULONG Pids[ETW_MAX_PIDS];
} ETW_ENABLE;

typedef struct ETW_GUID_ENTRY {
    LIST_ENTRY Link;
    GUID Guid;
    LIST_ENTRY Registrations;
    LIST_ENTRY Enables;
} ETW_GUID_ENTRY;

typedef struct ETW_REGISTRATION {
    GUID Provider;
    ULONG Kind;
    ULONG64 Callback;
    USHORT Index;
    BOOLEAN Wow64;
    HANDLE ProcessId;
    ETW_GUID_ENTRY *Guid;
    LIST_ENTRY GuidLink;
} ETW_REGISTRATION;

typedef struct ETW_NOTIFICATION {
    LIST_ENTRY Link;
    ETW_REGISTRATION *Target;
    BOOLEAN Wow64;
    ULONG Size;
    UCHAR Data[NP_ENABLE_SIZE];
} ETW_NOTIFICATION;

/* what the kernel keeps of a process for its providers: the event of its notification thread and what waits for it. */
typedef struct ETW_PROCESS {
    LIST_ENTRY Link;
    HANDLE ProcessId;
    PKEVENT Event;
    LIST_ENTRY Queue;
} ETW_PROCESS;

typedef struct ETW_BUFFER {
    LIST_ENTRY Link;
    ULONG Offset;
    UCHAR Data[];
} ETW_BUFFER;

typedef struct ETW_SESSION {
    USHORT Id;
    BOOLEAN Stopping;
    USHORT NameLength;
    WCHAR Name[256];
    GUID Guid;
    ULONG BufferKb, MinimumBuffers, MaximumBuffers, MaximumFileSize, FlushTimer, LogFileMode, EnableFlags, ClientContext;
    LONG AgeLimit;
    ULONG EventsLost, BuffersWritten, RealTimeBuffersLost;
    ULONG64 Sequence;
    ETW_BUFFER *Current;
    LIST_ENTRY Ready;
    ULONG ReadyCount;
    LIST_ENTRY Consumers;
    ULONG ConsumerCount;
    ULONG64 LastFlush;
} ETW_SESSION;

typedef struct ETW_CONSUMER {
    LIST_ENTRY Link;
    ETW_SESSION *Session;
    PEPROCESS Process;
    HANDLE ProcessHandle;
    BOOLEAN Wow64;
    PKEVENT Disconnect, Data;
    ULONG64 Space, Bitmap, List, Count, EventsLost, BuffersLost;
    ULONG SpaceSize;
} ETW_CONSUMER;

static POBJECT_TYPE g_registration_type, g_consumer_type;
static KGUARDED_MUTEX g_lock;
static LIST_ENTRY g_guids, g_processes;
static ETW_SESSION *g_sessions[ETW_MAX_LOGGERS];
static KEVENT g_wake;
static HANDLE g_logger_thread;

static void lock(void)
{
    KeAcquireGuardedMutex(&g_lock);
}

static void unlock(void)
{
    KeReleaseGuardedMutex(&g_lock);
}

static ULONG64 qpc(void)
{
    return (ULONG64)KeQueryPerformanceCounter(nullptr).QuadPart;
}

static ULONG64 frequency(void)
{
    LARGE_INTEGER f;
    KeQueryPerformanceCounter(&f);
    return (ULONG64)f.QuadPart;
}

static ULONG get32(const UCHAR *p, ULONG at)
{
    ULONG v;
    memcpy(&v, p + at, sizeof(v));
    return v;
}

static ULONG64 get64(const UCHAR *p, ULONG at)
{
    ULONG64 v;
    memcpy(&v, p + at, sizeof(v));
    return v;
}

static USHORT get16(const UCHAR *p, ULONG at)
{
    USHORT v;
    memcpy(&v, p + at, sizeof(v));
    return v;
}

static ULONG smaller(ULONG a, ULONG b)
{
    return a < b ? a : b;
}

static void put16(UCHAR *p, ULONG at, USHORT v)
{
    memcpy(p + at, &v, sizeof(v));
}

static void put32(UCHAR *p, ULONG at, ULONG v)
{
    memcpy(p + at, &v, sizeof(v));
}

static void put64(UCHAR *p, ULONG at, ULONG64 v)
{
    memcpy(p + at, &v, sizeof(v));
}

/* ------------------------------------------------------------------ access */

/*
 * the default security of the trace control guids: the system, the services, the administrators and the performance
 * log users control sessions and enable providers. a program of a filtered token gets access denied, as on windows.
 */
static BOOLEAN control_allowed(void)
{
    static const UCHAR local_service[12] = {1, 1, 0, 0, 0, 0, 0, 5, 19, 0, 0, 0};
    static const UCHAR network_service[12] = {1, 1, 0, 0, 0, 0, 0, 5, 20, 0, 0, 0};
    static const UCHAR performance_log_users[16] = {1, 2, 0, 0, 0, 0, 0, 5, 32, 0, 0, 0, 0x2F, 0x02, 0, 0};
    if (KeGetPreviousMode() == KernelMode)
        return TRUE;
    PTOKEN t = SepReferenceEffectiveToken(PsCurrentThread());
    if (!t)
        return FALSE;
    BOOLEAN allowed = FALSE;
    ExAcquireFastMutex(&SeLock);
    for (ULONG i = 0; i < t->GroupCount && !allowed; i++) {
        const SEP_GROUP *g = &t->Groups[i];
        if (i && (!(g->Attributes & SE_GROUP_ENABLED) || (g->Attributes & SE_GROUP_USE_FOR_DENY_ONLY)))
            continue;
        allowed = SepSidEqual(g->Sid, SeSidSystem) || SepSidEqual(g->Sid, local_service) ||
                  SepSidEqual(g->Sid, network_service) || SepSidEqual(g->Sid, SeSidAdministrators) ||
                  SepSidEqual(g->Sid, performance_log_users);
    }
    ExReleaseFastMutex(&SeLock);
    ObDereferenceObject(t);
    return allowed;
}

/* ------------------------------------------------------------------ providers */

static ETW_GUID_ENTRY *find_guid(const GUID *guid, BOOLEAN create)
{
    for (LIST_ENTRY *e = g_guids.Flink; e != &g_guids; e = e->Flink) {
        ETW_GUID_ENTRY *g = CONTAINING_RECORD(e, ETW_GUID_ENTRY, Link);
        if (!memcmp(&g->Guid, guid, sizeof(GUID)))
            return g;
    }
    if (!create)
        return nullptr;
    ETW_GUID_ENTRY *g = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*g), ETW_TAG);
    if (!g)
        return nullptr;
    g->Guid = *guid;
    InitializeListHead(&g->Registrations);
    InitializeListHead(&g->Enables);
    InsertTailList(&g_guids, &g->Link);
    return g;
}

static void drop_guid_if_unused(ETW_GUID_ENTRY *g)
{
    if (g && IsListEmpty(&g->Registrations) && IsListEmpty(&g->Enables)) {
        RemoveEntryList(&g->Link);
        ExFreePool(g);
    }
}

static BOOLEAN enable_covers(const ETW_ENABLE *e, HANDLE pid)
{
    if (!e->PidCount)
        return TRUE;
    for (ULONG i = 0; i < e->PidCount; i++)
        if (e->Pids[i] == (ULONG)(ULONG_PTR)pid)
            return TRUE;
    return FALSE;
}

/*
 * the enable packet a registration of a process gets: the sessions that enable the provider there, together. a level
 * of 0 lets every level through and so wins, the keywords any of them asks for add up and the ones all ask for meet.
 */
static BOOLEAN build_enable_packet(ETW_REGISTRATION *r, USHORT logger, ULONG control, const GUID *source, UCHAR *packet)
{
    memset(packet, 0, NP_ENABLE_SIZE);
    put32(packet, NP_TYPE, NOTIFICATION_ENABLE);
    put32(packet, NP_SIZE, NP_ENABLE_SIZE);
    put32(packet, NP_NOTIFYEE_COUNT, 1);
    put32(packet, NP_REG_INDEX, r->Index);
    put32(packet, NP_TARGET_PID, (ULONG)(ULONG_PTR)r->ProcessId);
    put32(packet, NP_SOURCE_PID, (ULONG)(ULONG_PTR)PsGetCurrentProcessId());
    memcpy(packet + NP_DESTINATION, &r->Provider, sizeof(GUID));
    if (source)
        memcpy(packet + NP_SOURCE, source, sizeof(GUID));
    BOOLEAN enabled = FALSE, all_set = FALSE;
    UCHAR level = 0;
    ULONG property = 0;
    ULONG64 any = 0, all = 0;
    for (LIST_ENTRY *e = r->Guid->Enables.Flink; e != &r->Guid->Enables; e = e->Flink) {
        ETW_ENABLE *en = CONTAINING_RECORD(e, ETW_ENABLE, Link);
        if (!enable_covers(en, r->ProcessId))
            continue;
        level = !enabled ? en->Level : (!level || !en->Level ? 0 : (en->Level > level ? en->Level : level));
        enabled = TRUE;
        property |= en->Property;
        if (!(en->Property & EVENT_ENABLE_PROPERTY_IGNORE_KEYWORD_0))
            property |= EVENT_ENABLE_PROPERTY_ENABLE_KEYWORD_0;
        any |= en->Any;
        all = all_set ? all & en->All : en->All;
        all_set = TRUE;
        if (!logger)
            logger = en->Logger;
    }
    put32(packet, NP_IS_ENABLED, control == 2 ? 2 : enabled);
    packet[NP_LEVEL] = level;
    put16(packet, NP_LOGGER, logger);
    put32(packet, NP_PROPERTY, property);
    put64(packet, NP_ANY, any);
    put64(packet, NP_ALL, all);
    return enabled;
}

static ETW_PROCESS *find_process(HANDLE pid, BOOLEAN create)
{
    for (LIST_ENTRY *e = g_processes.Flink; e != &g_processes; e = e->Flink) {
        ETW_PROCESS *p = CONTAINING_RECORD(e, ETW_PROCESS, Link);
        if (p->ProcessId == pid)
            return p;
    }
    if (!create)
        return nullptr;
    ETW_PROCESS *p = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*p), ETW_TAG);
    if (!p)
        return nullptr;
    p->ProcessId = pid;
    InitializeListHead(&p->Queue);
    InsertTailList(&g_processes, &p->Link);
    return p;
}

/* queues the packet for the notification thread of the process of the registration, and wakes it. */
static void notify(ETW_REGISTRATION *r, const UCHAR *packet)
{
    ETW_PROCESS *p = find_process(r->ProcessId, TRUE);
    ETW_NOTIFICATION *n = p ? ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*n), ETW_TAG) : nullptr;
    if (!n)
        return;
    n->Target = r;
    n->Wow64 = r->Wow64;
    n->Size = NP_ENABLE_SIZE;
    memcpy(n->Data, packet, NP_ENABLE_SIZE);
    InsertTailList(&p->Queue, &n->Link);
    if (p->Event)
        KeSetEvent(p->Event, 0, FALSE);
}

/* tells every registration of the provider in the processes the enable reaches what it is enabled for now. */
static void notify_guid(ETW_GUID_ENTRY *g, USHORT logger, ULONG control, const GUID *source, const ETW_ENABLE *changed)
{
    UCHAR packet[NP_ENABLE_SIZE];
    for (LIST_ENTRY *e = g->Registrations.Flink; e != &g->Registrations; e = e->Flink) {
        ETW_REGISTRATION *r = CONTAINING_RECORD(e, ETW_REGISTRATION, GuidLink);
        if (changed && !enable_covers(changed, r->ProcessId))
            continue;
        if (r->Kind != 2 && r->Kind != 3)
            continue;
        build_enable_packet(r, logger, control, source, packet);
        notify(r, packet);
    }
}

static void registration_delete(PVOID object)
{
    ETW_REGISTRATION *r = object;
    if (!r->Guid)
        return;
    lock();
    RemoveEntryList(&r->GuidLink);
    ETW_PROCESS *p = find_process(r->ProcessId, FALSE);
    for (LIST_ENTRY *e = p ? p->Queue.Flink : nullptr; p && e != &p->Queue;) {
        ETW_NOTIFICATION *n = CONTAINING_RECORD(e, ETW_NOTIFICATION, Link);
        e = e->Flink;
        if (n->Target == r) {
            RemoveEntryList(&n->Link);
            ExFreePool(n);
        }
    }
    drop_guid_if_unused(r->Guid);
    unlock();
}

/*
 * EventRegister: a block of 160 bytes in and out, the guid of the provider, the kind of the registration at 16, the
 * index ntdll keeps it under at 20 and the callback at 32. the kernel answers with a handle of an EtwRegistration object
 * at 24, which ntdll closes at EventUnregister, and from 40 on with the enable packet of the sessions that already
 * enable the provider in the process.
 */
static NTSTATUS register_provider(PVOID in, ULONG in_len, PVOID out, ULONG out_len, PULONG returned, BOOLEAN wow64)
{
    UCHAR block[ETW_REGISTRATION_SIZE];
    ULONG size = sizeof(block);
    if (returned && !NT_SUCCESS(KiCopyToUser(returned, &size, sizeof(size))))
        return STATUS_ACCESS_VIOLATION;
    if (in_len < sizeof(block))
        return STATUS_INVALID_PARAMETER;
    if (out_len < sizeof(block))
        return STATUS_BUFFER_TOO_SMALL;
    if (!NT_SUCCESS(KiCopyFromUser(block, in, sizeof(block))))
        return STATUS_ACCESS_VIOLATION;
    PVOID object;
    NTSTATUS status = ObCreateObject(g_registration_type, nullptr, KeGetPreviousMode(), sizeof(ETW_REGISTRATION), &object);
    if (!NT_SUCCESS(status))
        return status;
    ETW_REGISTRATION *registration = object;
    memset(registration, 0, sizeof(*registration));
    memcpy(&registration->Provider, block, sizeof(GUID));
    memcpy(&registration->Kind, block + 16, sizeof(ULONG));
    memcpy(&registration->Index, block + 20, sizeof(USHORT));
    memcpy(&registration->Callback, block + 32, sizeof(ULONG64));
    registration->Wow64 = wow64;
    registration->ProcessId = PsGetCurrentProcessId();
    memset(block + ETW_REGISTRATION_HANDLE, 0, sizeof(block) - ETW_REGISTRATION_HANDLE);
    lock();
    registration->Guid = find_guid(&registration->Provider, TRUE);
    if (registration->Guid) {
        InsertTailList(&registration->Guid->Registrations, &registration->GuidLink);
        if (registration->Kind == 2 || registration->Kind == 3)
            build_enable_packet(registration, 0, 1, nullptr, block + 40);
    }
    unlock();
    HANDLE handle;
    status = ObInsertObjectNamed(object, nullptr, ETW_REGISTRATION_ALL_ACCESS, KeGetPreviousMode(), &handle);
    if (!NT_SUCCESS(status))
        return status;
    ULONG64 value = (ULONG64)(ULONG_PTR)handle;
    memcpy(block + ETW_REGISTRATION_HANDLE, &value, sizeof(value));
    memcpy(block + 32, &registration->Callback, sizeof(ULONG64));
    if (!NT_SUCCESS(KiCopyToUser(out, block, sizeof(block)))) {
        NtClose(handle);
        return STATUS_ACCESS_VIOLATION;
    }
    return STATUS_SUCCESS;
}

/* the event the notification thread of ntdll waits on, given once per process as a handle in 32 bits. */
static NTSTATUS set_notification_event(PVOID in, ULONG in_len)
{
    ULONG handle;
    if (in_len != sizeof(handle))
        return STATUS_INVALID_PARAMETER;
    if (!NT_SUCCESS(KiCopyFromUser(&handle, in, sizeof(handle))))
        return STATUS_ACCESS_VIOLATION;
    PVOID event;
    NTSTATUS status = ObReferenceObjectByHandle((HANDLE)(ULONG_PTR)handle, EVENT_MODIFY_STATE, ExEventType,
                                                KeGetPreviousMode(), &event, nullptr);
    if (!NT_SUCCESS(status))
        return status;
    lock();
    ETW_PROCESS *p = find_process(PsGetCurrentProcessId(), TRUE);
    PKEVENT old = p ? p->Event : nullptr;
    if (p)
        p->Event = event;
    BOOLEAN pending = p && !IsListEmpty(&p->Queue);
    unlock();
    if (old)
        ObDereferenceObject(old);
    if (!p)
        ObDereferenceObject(event);
    else if (pending)
        KeSetEvent(event, 0, FALSE);
    return STATUS_SUCCESS;
}

/*
 * EtwpReceiveNotification: the oldest packet for a registration of the calling kind, 32 or 64 bit, with the index of
 * its registration at 24. STATUS_MORE_ENTRIES when others wait, STATUS_BUFFER_TOO_SMALL with the size when it does not
 * fit, STATUS_NO_MORE_ENTRIES when none waits.
 */
static NTSTATUS receive_notification(PVOID out, ULONG out_len, PULONG returned, BOOLEAN wow64)
{
    UCHAR packet[NP_ENABLE_SIZE];
    ULONG size = 0;
    BOOLEAN more = FALSE;
    lock();
    ETW_PROCESS *p = find_process(PsGetCurrentProcessId(), FALSE);
    ETW_NOTIFICATION *found = nullptr;
    for (LIST_ENTRY *e = p ? p->Queue.Flink : nullptr; p && e != &p->Queue; e = e->Flink) {
        ETW_NOTIFICATION *n = CONTAINING_RECORD(e, ETW_NOTIFICATION, Link);
        if (n->Wow64 != wow64)
            continue;
        if (!found)
            found = n;
        else
            more = TRUE;
    }
    if (found) {
        size = found->Size;
        if (size <= out_len) {
            memcpy(packet, found->Data, size);
            RemoveEntryList(&found->Link);
            ExFreePool(found);
        }
    }
    unlock();
    if (!found)
        return STATUS_NO_MORE_ENTRIES;
    if (returned && !NT_SUCCESS(KiCopyToUser(returned, &size, sizeof(size))))
        return STATUS_ACCESS_VIOLATION;
    if (size > out_len)
        return STATUS_BUFFER_TOO_SMALL;
    if (!NT_SUCCESS(KiCopyToUser(out, packet, size)))
        return STATUS_ACCESS_VIOLATION;
    return more ? STATUS_MORE_ENTRIES : STATUS_SUCCESS;
}

static void process_notify(HANDLE parent, HANDLE pid, BOOLEAN create)
{
    if (create)
        return;
    lock();
    ETW_PROCESS *p = find_process(pid, FALSE);
    if (p) {
        RemoveEntryList(&p->Link);
        while (!IsListEmpty(&p->Queue))
            ExFreePool(CONTAINING_RECORD(RemoveHeadList(&p->Queue), ETW_NOTIFICATION, Link));
    }
    unlock();
    if (p) {
        if (p->Event)
            ObDereferenceObject(p->Event);
        ExFreePool(p);
    }
}

/* ------------------------------------------------------------------ sessions */

static WCHAR upcase(WCHAR c)
{
    return c >= 'a' && c <= 'z' ? c - 32 : c;
}

static ETW_SESSION *session_by_id(ULONG id)
{
    return id < ETW_MAX_LOGGERS ? g_sessions[id] : nullptr;
}

static ETW_SESSION *session_by_name(const WCHAR *name, USHORT length)
{
    for (ULONG i = 0; i < ETW_MAX_LOGGERS; i++) {
        ETW_SESSION *s = g_sessions[i];
        if (!s || s->NameLength != length)
            continue;
        BOOLEAN same = TRUE;
        for (USHORT k = 0; k < length && same; k++)
            same = upcase(s->Name[k]) == upcase(name[k]);
        if (same)
            return s;
    }
    return nullptr;
}

static ETW_BUFFER *new_buffer(ETW_SESSION *s)
{
    ULONG size = s->BufferKb * 1024;
    ETW_BUFFER *b = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(ETW_BUFFER) + size, ETW_TAG);
    if (!b)
        return nullptr;
    b->Offset = BUFFER_HEADER_SIZE;
    memset(b->Data, 0, BUFFER_HEADER_SIZE);
    return b;
}

/* a buffer is sealed with its header when it is full or flushed, and waits for the consumers. */
static void seal(ETW_SESSION *s, ETW_BUFFER *b)
{
    put32(b->Data, BH_SIZE, s->BufferKb * 1024);
    put32(b->Data, BH_SAVED_OFFSET, b->Offset);
    put32(b->Data, BH_CURRENT_OFFSET, b->Offset);
    put64(b->Data, BH_TIMESTAMP, qpc());
    put64(b->Data, BH_SEQUENCE, ++s->Sequence);
    put16(b->Data, BH_LOGGER, s->Id);
    put32(b->Data, BH_OFFSET, b->Offset);
    put16(b->Data, BH_FLAG, 1);
    put16(b->Data, BH_TYPE, 0);
    InsertTailList(&s->Ready, &b->Link);
    s->ReadyCount++;
    s->BuffersWritten++;
    /* with no one to read them, a real-time session keeps the newest buffers it can hold. */
    while (!s->ConsumerCount && s->ReadyCount > s->MaximumBuffers) {
        ExFreePool(CONTAINING_RECORD(RemoveHeadList(&s->Ready), ETW_BUFFER, Link));
        s->ReadyCount--;
        s->RealTimeBuffersLost++;
    }
}

static BOOLEAN user_cas64(ULONG64 address, ULONG64 *expected, ULONG64 value)
{
    KJUMP_BUFFER jb;
    if (!KiIsUserRange((PVOID)(ULONG_PTR)address, 8) || (address & 7) || !KI_TRY_USER(jb))
        return FALSE;
    BOOLEAN done = __atomic_compare_exchange_n((volatile ULONG64 *)(ULONG_PTR)address, expected, value, FALSE,
                                               __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    KI_END_TRY_USER(jb);
    return done;
}

static BOOLEAN user_cas32(ULONG64 address, ULONG *expected, ULONG value)
{
    KJUMP_BUFFER jb;
    if (!KiIsUserRange((PVOID)(ULONG_PTR)address, 4) || (address & 3) || !KI_TRY_USER(jb))
        return FALSE;
    BOOLEAN done = __atomic_compare_exchange_n((volatile ULONG *)(ULONG_PTR)address, expected, value, FALSE,
                                               __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    KI_END_TRY_USER(jb);
    return done;
}

static BOOLEAN user_add32(ULONG64 address, LONG delta, ULONG *old)
{
    KJUMP_BUFFER jb;
    if (!KiIsUserRange((PVOID)(ULONG_PTR)address, 4) || (address & 3) || !KI_TRY_USER(jb))
        return FALSE;
    *old = __atomic_fetch_add((volatile ULONG *)(ULONG_PTR)address, (ULONG)delta, __ATOMIC_SEQ_CST);
    KI_END_TRY_USER(jb);
    return TRUE;
}

/* clears or sets the bits of a run, one word at a time, false when a set finds a bit taken. */
static BOOLEAN change_run(ETW_CONSUMER *c, ULONG start, ULONG count, BOOLEAN set, ULONG *done)
{
    for (ULONG bit = start; bit < start + count;) {
        ULONG first = bit % 32, n = smaller(32 - first, start + count - bit);
        ULONG mask = (n == 32 ? 0xFFFFFFFFu : ((1u << n) - 1)) << first;
        ULONG64 address = c->Bitmap + (bit / 32) * 4ull;
        ULONG old;
        if (!NT_SUCCESS(KiCopyFromUser(&old, (PVOID)(ULONG_PTR)address, 4)))
            return FALSE;
        for (;;) {
            if (set && (old & mask))
                return FALSE;
            if (user_cas32(address, &old, set ? old | mask : old & ~mask))
                break;
        }
        bit += n;
        if (done)
            *done = bit - start;
    }
    return TRUE;
}

/* sets a run of clear bits of the bitmap of the consumer, all or none, as RtlInterlockedSetClearRun does. */
static BOOLEAN claim_run(ETW_CONSUMER *c, ULONG start, ULONG count)
{
    ULONG done = 0;
    if (change_run(c, start, count, TRUE, &done))
        return TRUE;
    if (done)
        change_run(c, start, done, FALSE, nullptr);
    return FALSE;
}

/*
 * EtwpFindUserBufferSpace: the pages for a buffer in the space the consumer reserved, found in its bitmap, else memory
 * of its own that it frees once read.
 */
static ULONG64 find_space(ETW_CONSUMER *c, ULONG length)
{
    ULONG pages = (length + 4095) / 4096, bits = c->SpaceSize / 4096;
    ULONG words = (bits + 31) / 32;
    ULONG *map = words ? ExAllocatePool2(POOL_FLAG_PAGED, words * 4, ETW_TAG) : nullptr;
    if (map && NT_SUCCESS(KiCopyFromUser(map, (PVOID)(ULONG_PTR)c->Bitmap, words * 4))) {
        for (ULONG start = 0; start + pages <= bits; start++) {
            BOOLEAN clear = TRUE;
            for (ULONG k = 0; k < pages && clear; k++)
                clear = !(map[(start + k) / 32] & (1u << ((start + k) % 32)));
            if (clear && claim_run(c, start, pages)) {
                ExFreePool(map);
                return c->Space + (ULONG64)start * 4096;
            }
        }
    }
    if (map)
        ExFreePool(map);
    PVOID base = nullptr;
    SIZE_T size = (SIZE_T)pages * 4096;
    if (!NT_SUCCESS(ZwAllocateVirtualMemory(c->ProcessHandle, &base, 0, &size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)))
        return 0;
    return (ULONG64)(ULONG_PTR)base;
}

/*
 * EtwpRealtimeInjectEtwBuffer: the used part of the buffer is copied into the consumer, pushed on its list of buffers,
 * and the consumer is woken when the list was empty.
 */
static BOOLEAN deliver(ETW_SESSION *s, ETW_CONSUMER *c, ETW_BUFFER *b)
{
    PVOID saved[8];
    BOOLEAN done = FALSE;
    KeStackAttachProcess(&c->Process->Pcb, saved);
    ULONG count = 0;
    KiCopyFromUser(&count, (PVOID)(ULONG_PTR)c->Count, 4);
    if (count < 4 * s->MaximumBuffers) {
        KiCopyToUser((PVOID)(ULONG_PTR)c->EventsLost, &s->EventsLost, 4);
        KiCopyToUser((PVOID)(ULONG_PTR)c->BuffersLost, &s->RealTimeBuffersLost, 4);
        ULONG64 at = find_space(c, b->Offset);
        if (at && NT_SUCCESS(KiCopyToUser((PVOID)(ULONG_PTR)at, b->Data, b->Offset))) {
            BOOLEAN was_empty = FALSE;
            if (c->Wow64) {
                ULONG head = 0;
                KiCopyFromUser(&head, (PVOID)(ULONG_PTR)c->List, 4);
                for (;;) {
                    KiCopyToUser((PVOID)(ULONG_PTR)(at + BH_LINK), &head, 4);
                    if (user_cas32(c->List, &head, (ULONG)(at + BH_LINK)))
                        break;
                }
                was_empty = !head;
            } else {
                ULONG64 head = 0;
                KiCopyFromUser(&head, (PVOID)(ULONG_PTR)c->List, 8);
                for (;;) {
                    KiCopyToUser((PVOID)(ULONG_PTR)(at + BH_LINK), &head, 8);
                    if (user_cas64(c->List, &head, at + BH_LINK))
                        break;
                }
                was_empty = !head;
            }
            ULONG old;
            user_add32(c->Count, 1, &old);
            if (was_empty)
                KeSetEvent(c->Data, 0, FALSE);
            done = TRUE;
        }
    }
    KeUnstackDetachProcess(saved);
    return done;
}

/* hands the sealed buffers of the session to its consumers; with none they wait for one. */
static void deliver_ready(ETW_SESSION *s)
{
    if (!s->ConsumerCount)
        return;
    while (!IsListEmpty(&s->Ready)) {
        ETW_BUFFER *b = CONTAINING_RECORD(RemoveHeadList(&s->Ready), ETW_BUFFER, Link);
        s->ReadyCount--;
        BOOLEAN anyone = FALSE;
        for (LIST_ENTRY *e = s->Consumers.Flink; e != &s->Consumers; e = e->Flink)
            anyone |= deliver(s, CONTAINING_RECORD(e, ETW_CONSUMER, Link), b);
        if (!anyone)
            s->RealTimeBuffersLost++;
        ExFreePool(b);
    }
}

static void flush(ETW_SESSION *s)
{
    if (s->Current && s->Current->Offset > BUFFER_HEADER_SIZE) {
        seal(s, s->Current);
        s->Current = nullptr;
    }
    s->LastFlush = qpc();
    deliver_ready(s);
}

/* the logger thread: what is ready goes out at once, and what fills a buffer goes out every FlushTimer seconds. */
static void NTAPI logger_thread(PVOID context)
{
    for (;;) {
        LARGE_INTEGER timeout = {.QuadPart = -10000000LL / 4};
        KeWaitForSingleObject(&g_wake, Executive, KernelMode, FALSE, &timeout);
        lock();
        ULONG64 now = qpc(), f = frequency();
        for (ULONG i = 0; i < ETW_MAX_LOGGERS; i++) {
            ETW_SESSION *s = g_sessions[i];
            if (!s)
                continue;
            if (s->Current && s->Current->Offset > BUFFER_HEADER_SIZE &&
                now - s->LastFlush >= (ULONG64)(s->FlushTimer ? s->FlushTimer : 1) * f)
                flush(s);
            else
                deliver_ready(s);
        }
        unlock();
    }
}

static void fill_info(ETW_SESSION *s, UCHAR *info)
{
    put64(info, LI_HANDLE, s->Id);
    memcpy(info + LI_GUID, &s->Guid, sizeof(GUID));
    put32(info, LI_CLIENT_CONTEXT, s->ClientContext);
    put32(info, LI_BUFFER_SIZE, s->BufferKb);
    put32(info, LI_MIN_BUFFERS, s->MinimumBuffers);
    put32(info, LI_MAX_BUFFERS, s->MaximumBuffers);
    put32(info, LI_MAX_FILE_SIZE, s->MaximumFileSize);
    put32(info, LI_MODE, s->LogFileMode);
    put32(info, LI_FLUSH_TIMER, s->FlushTimer);
    put32(info, LI_ENABLE_FLAGS, s->EnableFlags);
    put32(info, LI_AGE_LIMIT, (ULONG)s->AgeLimit);
    put32(info, LI_NUMBER_OF_BUFFERS, s->MinimumBuffers);
    put32(info, LI_FREE_BUFFERS, s->MinimumBuffers - (s->Current ? 1 : 0));
    put32(info, LI_EVENTS_LOST, s->EventsLost);
    put32(info, LI_BUFFERS_WRITTEN, s->BuffersWritten);
    put32(info, LI_LOG_BUFFERS_LOST, 0);
    put32(info, LI_REALTIME_LOST, s->RealTimeBuffersLost);
    put64(info, LI_THREAD_ID, g_logger_thread ? (ULONG64)(ULONG_PTR)PsGetThreadId((PETHREAD)g_logger_thread) : 0);
    put32(info, LI_CONSUMER_COUNT, s->ConsumerCount);
}

/* the name of a UNICODE_STRING of the block of the caller, whose buffer points in its memory. */
static NTSTATUS read_name(const UCHAR *info, ULONG at, WCHAR *name, USHORT *length)
{
    USHORT bytes = get16(info, at);
    ULONG64 buffer = get64(info, at + 8);
    *length = 0;
    if (!bytes || !buffer)
        return STATUS_SUCCESS;
    if (bytes / 2 > 255)
        return STATUS_INVALID_PARAMETER;
    if (!NT_SUCCESS(KiCopyFromUser(name, (PVOID)(ULONG_PTR)buffer, bytes)))
        return STATUS_ACCESS_VIOLATION;
    *length = bytes / 2;
    while (*length && !name[*length - 1])
        (*length)--;
    return STATUS_SUCCESS;
}

/* writes the name of the session into the LoggerName of the block, BUFFER_OVERFLOW with the room needed when short. */
static NTSTATUS write_name(ETW_SESSION *s, UCHAR *info)
{
    USHORT room = get16(info, LI_LOGGER_NAME + 2);
    ULONG64 buffer = get64(info, LI_LOGGER_NAME + 8);
    USHORT bytes = s->NameLength * 2;
    put16(info, LI_LOG_FILE_NAME, 0);
    if (!buffer || room < bytes + 2) {
        put16(info, LI_LOGGER_NAME, 0);
        put16(info, LI_LOGGER_NAME + 2, bytes + 2);
        return STATUS_BUFFER_OVERFLOW;
    }
    WCHAR text[257];
    memcpy(text, s->Name, bytes);
    text[s->NameLength] = 0;
    if (!NT_SUCCESS(KiCopyToUser((PVOID)(ULONG_PTR)buffer, text, bytes + 2)))
        return STATUS_ACCESS_VIOLATION;
    put16(info, LI_LOGGER_NAME, bytes);
    return STATUS_SUCCESS;
}

static void disable_all(ETW_SESSION *s)
{
    for (LIST_ENTRY *e = g_guids.Flink; e != &g_guids;) {
        ETW_GUID_ENTRY *g = CONTAINING_RECORD(e, ETW_GUID_ENTRY, Link);
        e = e->Flink;
        for (LIST_ENTRY *x = g->Enables.Flink; x != &g->Enables;) {
            ETW_ENABLE *en = CONTAINING_RECORD(x, ETW_ENABLE, Link);
            x = x->Flink;
            if (en->Logger != s->Id)
                continue;
            ETW_ENABLE gone = *en;
            RemoveEntryList(&en->Link);
            ExFreePool(en);
            notify_guid(g, s->Id, 0, nullptr, &gone);
        }
        drop_guid_if_unused(g);
    }
}

static void detach_consumers(ETW_SESSION *s)
{
    while (!IsListEmpty(&s->Consumers)) {
        ETW_CONSUMER *c = CONTAINING_RECORD(RemoveHeadList(&s->Consumers), ETW_CONSUMER, Link);
        InitializeListHead(&c->Link);
        c->Session = nullptr;
        KeSetEvent(c->Disconnect, 0, FALSE);
    }
    s->ConsumerCount = 0;
}

static NTSTATUS logger_control(ULONG code, PVOID in, ULONG in_len, PVOID out, ULONG out_len, PULONG returned)
{
    if (in_len < LI_SIZE || out_len < LI_SIZE || !in || !out)
        return STATUS_INVALID_PARAMETER;
    UCHAR info[LI_SIZE];
    if (!NT_SUCCESS(KiCopyFromUser(info, in, LI_SIZE)))
        return STATUS_ACCESS_VIOLATION;
    WCHAR name[256];
    USHORT name_length;
    NTSTATUS status = read_name(info, LI_LOGGER_NAME, name, &name_length);
    if (!NT_SUCCESS(status))
        return status;
    USHORT id = (USHORT)get64(info, LI_HANDLE);
    if (code != ETW_QUERY_LOGGER && !control_allowed())
        return STATUS_ACCESS_DENIED;
    lock();
    ETW_SESSION *s = nullptr;
    if (code == ETW_START_LOGGER) {
        ULONG mode = get32(info, LI_MODE);
        if (!name_length) {
            status = STATUS_INVALID_PARAMETER;
        } else if (session_by_name(name, name_length)) {
            status = STATUS_OBJECT_NAME_COLLISION;
        } else if (!(mode & MODE_REAL_TIME) || get32(info, LI_LOG_FILE_NAME)) {
            /* only real-time sessions are kept: a session that logs to a file or keeps its buffers is not. */
            status = STATUS_NOT_SUPPORTED;
        } else {
            ULONG free_id = ETW_FIRST_LOGGER;
            while (free_id < ETW_MAX_LOGGERS && g_sessions[free_id])
                free_id++;
            s = free_id < ETW_MAX_LOGGERS ? ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*s), ETW_TAG) : nullptr;
            if (!s) {
                status = free_id < ETW_MAX_LOGGERS ? STATUS_NO_MEMORY : STATUS_NO_MORE_ENTRIES;
            } else {
                ULONG cpus = KeNumberProcessors ? KeNumberProcessors : 1;
                s->Id = (USHORT)free_id;
                s->NameLength = name_length;
                memcpy(s->Name, name, name_length * 2);
                memcpy(&s->Guid, info + LI_GUID, sizeof(GUID));
                s->BufferKb = get32(info, LI_BUFFER_SIZE) ? get32(info, LI_BUFFER_SIZE) : 64;
                if (s->BufferKb < 4)
                    s->BufferKb = 4;
                if (s->BufferKb > 1024)
                    s->BufferKb = 1024;
                s->MinimumBuffers = get32(info, LI_MIN_BUFFERS) > 2 * cpus ? get32(info, LI_MIN_BUFFERS) : 2 * cpus;
                s->MaximumBuffers = get32(info, LI_MAX_BUFFERS) > s->MinimumBuffers ? get32(info, LI_MAX_BUFFERS)
                                                                                     : s->MinimumBuffers + 22;
                s->MaximumFileSize = get32(info, LI_MAX_FILE_SIZE);
                s->LogFileMode = mode | MODE_PERSIST_ON_HYBRID_SHUTDOWN;
                s->FlushTimer = get32(info, LI_FLUSH_TIMER) ? get32(info, LI_FLUSH_TIMER) : 1;
                s->EnableFlags = get32(info, LI_ENABLE_FLAGS);
                s->ClientContext = get32(info, LI_CLIENT_CONTEXT) ? get32(info, LI_CLIENT_CONTEXT) : 1;
                s->AgeLimit = (LONG)get32(info, LI_AGE_LIMIT);
                s->LastFlush = qpc();
                InitializeListHead(&s->Ready);
                InitializeListHead(&s->Consumers);
                g_sessions[free_id] = s;
            }
        }
    } else {
        s = id && id != 0xFFFF ? session_by_id(id) : name_length ? session_by_name(name, name_length) : nullptr;
        if (!s)
            status = STATUS_WMI_INSTANCE_NOT_FOUND_;
    }
    if (s) {
        if (code == ETW_FLUSH_LOGGER || code == ETW_STOP_LOGGER)
            flush(s);
        fill_info(s, info);
        status = write_name(s, info);
        if (code == ETW_STOP_LOGGER) {
            disable_all(s);
            detach_consumers(s);
            g_sessions[s->Id] = nullptr;
            while (!IsListEmpty(&s->Ready))
                ExFreePool(CONTAINING_RECORD(RemoveHeadList(&s->Ready), ETW_BUFFER, Link));
            if (s->Current)
                ExFreePool(s->Current);
            ExFreePool(s);
            status = STATUS_SUCCESS;
        }
    }
    unlock();
    if (NT_SUCCESS(status) || status == STATUS_BUFFER_OVERFLOW) {
        if (!NT_SUCCESS(KiCopyToUser(out, info, LI_SIZE)))
            return STATUS_ACCESS_VIOLATION;
        ULONG size = LI_SIZE;
        if (returned)
            KiCopyToUser(returned, &size, sizeof(size));
    }
    return status;
}

/*
 * EnableTraceEx2 sends the packet of an enable: the provider at 40, the code at 72, the level at 76, the session at 78,
 * the properties at 80, the keywords at 88 and 96, then the filters, their data an offset from the packet. the kernel
 * keeps the filter of process ids itself and tells the registrations in those processes.
 */
static NTSTATUS send_data_block(PVOID in, ULONG in_len, PVOID out, ULONG out_len, PULONG returned)
{
    if (in_len < NP_FILTERS || in_len > 0x10000)
        return STATUS_INVALID_PARAMETER;
    UCHAR *packet = ExAllocatePool2(POOL_FLAG_PAGED, in_len, ETW_TAG);
    if (!packet)
        return STATUS_NO_MEMORY;
    NTSTATUS status = KiCopyFromUser(packet, in, in_len);
    if (!NT_SUCCESS(status) || get32(packet, NP_TYPE) != NOTIFICATION_ENABLE) {
        ExFreePool(packet);
        return NT_SUCCESS(status) ? STATUS_NOT_SUPPORTED : STATUS_ACCESS_VIOLATION;
    }
    ULONG control = get32(packet, NP_IS_ENABLED);
    USHORT logger = get16(packet, NP_LOGGER);
    GUID provider, source;
    memcpy(&provider, packet + NP_DESTINATION, sizeof(GUID));
    memcpy(&source, packet + NP_SOURCE, sizeof(GUID));
    ETW_ENABLE wanted = {.Logger = logger, .Level = packet[NP_LEVEL], .Property = get32(packet, NP_PROPERTY),
                         .Any = get64(packet, NP_ANY), .All = get64(packet, NP_ALL)};
    ULONG filters = get32(packet, NP_FILTER_COUNT);
    for (ULONG i = 0; i < filters && NP_FILTERS + (i + 1) * 16 <= in_len; i++) {
        ULONG64 offset = get64(packet, NP_FILTERS + i * 16);
        ULONG size = get32(packet, NP_FILTERS + i * 16 + 8), type = get32(packet, NP_FILTERS + i * 16 + 12);
        if (type != EVENT_FILTER_TYPE_PID || offset + size > in_len)
            continue;
        for (ULONG k = 0; k < size / 4 && wanted.PidCount < ETW_MAX_PIDS; k++)
            wanted.Pids[wanted.PidCount++] = get32(packet, (ULONG)offset + k * 4);
    }
    if (control > 2 || (logger & 0x8000)) {
        ExFreePool(packet);
        return STATUS_NOT_SUPPORTED;
    }
    if (!control_allowed()) {
        ExFreePool(packet);
        return STATUS_ACCESS_DENIED;
    }
    lock();
    if (!session_by_id(logger)) {
        status = STATUS_WMI_INSTANCE_NOT_FOUND_;
    } else {
        ETW_GUID_ENTRY *g = find_guid(&provider, control == 1);
        ETW_ENABLE *current = nullptr;
        for (LIST_ENTRY *e = g ? g->Enables.Flink : nullptr; g && e != &g->Enables && !current; e = e->Flink)
            if (CONTAINING_RECORD(e, ETW_ENABLE, Link)->Logger == logger)
                current = CONTAINING_RECORD(e, ETW_ENABLE, Link);
        if (control == 1 && g) {
            if (!current && (current = ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(*current), ETW_TAG)))
                InsertTailList(&g->Enables, &current->Link);
            if (current) {
                LIST_ENTRY link = current->Link;
                *current = wanted;
                current->Link = link;
                notify_guid(g, logger, 1, &source, current);
            } else {
                status = STATUS_NO_MEMORY;
            }
        } else if (control == 0 && current) {
            ETW_ENABLE gone = *current;
            RemoveEntryList(&current->Link);
            ExFreePool(current);
            notify_guid(g, logger, 0, &source, &gone);
            drop_guid_if_unused(g);
        } else if (control == 2 && current) {
            notify_guid(g, logger, 2, &source, current);
        }
    }
    unlock();
    if (NT_SUCCESS(status) && out && out_len >= NP_HEADER_SIZE) {
        put32(packet, NP_NOTIFYEE_COUNT, 0);
        put64(packet, NP_REG_INDEX, 0);
        status = KiCopyToUser(out, packet, NP_HEADER_SIZE);
        ULONG size = NP_HEADER_SIZE;
        if (NT_SUCCESS(status) && returned)
            KiCopyToUser(returned, &size, sizeof(size));
    }
    ExFreePool(packet);
    return status;
}

/* ------------------------------------------------------------------ consumers */

static void consumer_delete(PVOID object)
{
    ETW_CONSUMER *c = object;
    if (!c->Process)
        return;
    lock();
    if (c->Session) {
        RemoveEntryList(&c->Link);
        c->Session->ConsumerCount--;
        c->Session = nullptr;
    }
    unlock();
    ObDereferenceObject(c->Disconnect);
    ObDereferenceObject(c->Data);
    ZwClose(c->ProcessHandle);
    ObDereferenceObject(c->Process);
}

static NTSTATUS realtime_connect(PVOID in, ULONG in_len, PVOID out, ULONG out_len, PULONG returned)
{
    UCHAR block[RC_SIZE];
    if (in_len < RC_SIZE || out_len < RC_SIZE)
        return STATUS_INVALID_PARAMETER;
    if (!NT_SUCCESS(KiCopyFromUser(block, in, RC_SIZE)))
        return STATUS_ACCESS_VIOLATION;
    if (!control_allowed())
        return STATUS_ACCESS_DENIED;
    PVOID disconnect = nullptr, data = nullptr;
    NTSTATUS status = ObReferenceObjectByHandle((HANDLE)(ULONG_PTR)get64(block, RC_DISCONNECT), EVENT_MODIFY_STATE,
                                                ExEventType, KeGetPreviousMode(), &disconnect, nullptr);
    if (NT_SUCCESS(status))
        status = ObReferenceObjectByHandle((HANDLE)(ULONG_PTR)get64(block, RC_DATA), EVENT_MODIFY_STATE, ExEventType,
                                           KeGetPreviousMode(), &data, nullptr);
    PVOID object = nullptr;
    if (NT_SUCCESS(status))
        status = ObCreateObject(g_consumer_type, nullptr, KeGetPreviousMode(), sizeof(ETW_CONSUMER), &object);
    if (NT_SUCCESS(status))
        memset(object, 0, sizeof(ETW_CONSUMER));
    HANDLE process_handle = nullptr;
    if (NT_SUCCESS(status))
        status = ObOpenObjectByPointer(PsGetCurrentProcess(), OBJ_KERNEL_HANDLE, nullptr, PROCESS_VM_OPERATION,
                                       PsProcessTypeObject, KernelMode, &process_handle);
    if (!NT_SUCCESS(status)) {
        if (object)
            ObDereferenceObject(object);
        if (disconnect)
            ObDereferenceObject(disconnect);
        if (data)
            ObDereferenceObject(data);
        return status;
    }
    ETW_CONSUMER *c = object;
    InitializeListHead(&c->Link);
    c->Process = PsGetCurrentProcess();
    ObReferenceObject(c->Process);
    c->ProcessHandle = process_handle;
    c->Wow64 = PspIsWow64Process(c->Process);
    c->Disconnect = disconnect;
    c->Data = data;
    c->SpaceSize = get32(block, RC_SPACE_SIZE);
    c->Space = get64(block, RC_SPACE);
    c->Bitmap = get64(block, RC_BITMAP);
    c->List = get64(block, RC_LIST);
    c->Count = get64(block, RC_COUNT);
    c->EventsLost = get64(block, RC_EVENTS_LOST);
    c->BuffersLost = get64(block, RC_BUFFERS_LOST);
    lock();
    ETW_SESSION *s = session_by_id(get32(block, RC_LOGGER));
    if (!s || !(s->LogFileMode & MODE_REAL_TIME)) {
        status = STATUS_INVALID_PARAMETER;
    } else {
        c->Session = s;
        InsertTailList(&s->Consumers, &c->Link);
        s->ConsumerCount++;
    }
    unlock();
    if (!NT_SUCCESS(status)) {
        ObDereferenceObject(object);
        return status;
    }
    HANDLE handle;
    status = ObInsertObjectNamed(object, nullptr, ETW_CONSUMER_ALL_ACCESS, KeGetPreviousMode(), &handle);
    if (!NT_SUCCESS(status))
        return status;
    LARGE_INTEGER now;
    KeQuerySystemTime(&now);
    put64(block, RC_HANDLE, (ULONG64)(ULONG_PTR)handle);
    put64(block, RC_START_TIME, (ULONG64)now.QuadPart);
    put64(block, RC_START_QPC, qpc());
    ULONG size = RC_SIZE;
    if (!NT_SUCCESS(KiCopyToUser(out, block, RC_SIZE))) {
        NtClose(handle);
        return STATUS_ACCESS_VIOLATION;
    }
    if (returned)
        KiCopyToUser(returned, &size, sizeof(size));
    KeSetEvent(&g_wake, 0, FALSE);
    return STATUS_SUCCESS;
}

static NTSTATUS realtime_disconnect(PVOID in, ULONG in_len)
{
    ULONG64 value;
    if (in_len < sizeof(value))
        return STATUS_INVALID_PARAMETER;
    if (!NT_SUCCESS(KiCopyFromUser(&value, in, sizeof(value))))
        return STATUS_ACCESS_VIOLATION;
    PVOID object;
    NTSTATUS status = ObReferenceObjectByHandle((HANDLE)(ULONG_PTR)value, 0, g_consumer_type, KeGetPreviousMode(),
                                                &object, nullptr);
    if (!NT_SUCCESS(status))
        return status;
    ETW_CONSUMER *c = object;
    lock();
    if (c->Session) {
        RemoveEntryList(&c->Link);
        InitializeListHead(&c->Link);
        c->Session->ConsumerCount--;
        c->Session = nullptr;
    }
    unlock();
    KeSetEvent(c->Disconnect, 0, FALSE);
    ObDereferenceObject(object);
    return STATUS_SUCCESS;
}

/* the clock of the machine at once, the system time and the performance counter, as a pair. */
static NTSTATUS reference_time(PVOID out, ULONG out_len, PULONG returned)
{
    if (out_len < 16)
        return STATUS_INVALID_PARAMETER;
    LARGE_INTEGER now;
    KeQuerySystemTime(&now);
    ULONG64 pair[2] = {(ULONG64)now.QuadPart, qpc()};
    ULONG size = sizeof(pair);
    if (!NT_SUCCESS(KiCopyToUser(out, pair, sizeof(pair))))
        return STATUS_ACCESS_VIOLATION;
    if (returned)
        KiCopyToUser(returned, &size, sizeof(size));
    return STATUS_SUCCESS;
}

/*
 * a session of mime fills one buffer at a time whatever processor writes, so it uses one processor's worth of buffers,
 * as a session without per processor buffering does on windows. a consumer then waits for no other stream.
 */
static NTSTATUS used_processor_count(PVOID in, ULONG in_len, PVOID out, ULONG out_len, PULONG returned)
{
    ULONG64 handle;
    if (in_len < sizeof(handle) || out_len < sizeof(ULONG))
        return STATUS_INVALID_PARAMETER;
    if (!NT_SUCCESS(KiCopyFromUser(&handle, in, sizeof(handle))))
        return STATUS_ACCESS_VIOLATION;
    lock();
    BOOLEAN found = session_by_id((USHORT)handle) != nullptr;
    unlock();
    if (!found)
        return STATUS_WMI_INSTANCE_NOT_FOUND_;
    ULONG count = 1, size = sizeof(count);
    if (!NT_SUCCESS(KiCopyToUser(out, &count, sizeof(count))))
        return STATUS_ACCESS_VIOLATION;
    if (returned)
        KiCopyToUser(returned, &size, sizeof(size));
    return STATUS_SUCCESS;
}

/* ------------------------------------------------------------------ events */

static BOOLEAN wants(const ETW_ENABLE *e, UCHAR level, ULONG64 keyword)
{
    if (e->Level && level > e->Level)
        return FALSE;
    if (!keyword)
        return !(e->Property & EVENT_ENABLE_PROPERTY_IGNORE_KEYWORD_0);
    return (!e->Any || (keyword & e->Any)) && (keyword & e->All) == e->All;
}

/* appends the record to the current buffer of the session, sealing it for a new one when it does not fit. */
static void append(ETW_SESSION *s, const UCHAR *record, ULONG size)
{
    ULONG room = s->BufferKb * 1024;
    ULONG aligned = (size + 7) & ~7u;
    if (aligned > room - BUFFER_HEADER_SIZE) {
        s->EventsLost++;
        return;
    }
    if (s->Current && s->Current->Offset + aligned > room) {
        seal(s, s->Current);
        s->Current = nullptr;
        KeSetEvent(&g_wake, 0, FALSE);
    }
    if (!s->Current && !(s->Current = new_buffer(s))) {
        s->EventsLost++;
        return;
    }
    memcpy(s->Current->Data + s->Current->Offset, record, size);
    memset(s->Current->Data + s->Current->Offset + size, 0, aligned - size);
    s->Current->Offset += aligned;
}

/*
 * EventWrite: the block of 120 bytes holds the descriptor, the activity, a related activity and the descriptors of the
 * data. the record is an EVENT_HEADER, a related activity as an extended item, then the data, written to each session
 * that enables the provider for the level and keyword in this process.
 */
NTSTATUS NTAPI NtTraceEvent(HANDLE handle, ULONG flags, ULONG length, PVOID data)
{
    if ((flags & 0xFF00) != TE_TYPE_EVENT)
        return STATUS_SUCCESS;
    UCHAR block[TE_SIZE];
    if (length < TE_SIZE || !NT_SUCCESS(KiCopyFromUser(block, data, TE_SIZE)))
        return STATUS_INVALID_PARAMETER;
    PVOID object;
    NTSTATUS status = ObReferenceObjectByHandle(handle, 0x800, g_registration_type, KeGetPreviousMode(), &object, nullptr);
    if (!NT_SUCCESS(status))
        return status;
    ETW_REGISTRATION *r = object;
    UCHAR level = block[TE_LEVEL];
    ULONG64 keyword = get64(block, TE_KEYWORD);
    lock();
    BOOLEAN any = FALSE;
    for (LIST_ENTRY *e = r->Guid ? r->Guid->Enables.Flink : nullptr; r->Guid && e != &r->Guid->Enables && !any;
         e = e->Flink) {
        ETW_ENABLE *en = CONTAINING_RECORD(e, ETW_ENABLE, Link);
        any = session_by_id(en->Logger) && enable_covers(en, r->ProcessId) && wants(en, level, keyword);
    }
    unlock();
    if (!any) {
        ObDereferenceObject(object);
        return STATUS_SUCCESS;
    }
    ULONG count = get32(block, TE_DATA_COUNT);
    ULONG64 descriptors = get64(block, TE_DATA);
    BOOLEAN related = block[TE_HAS_RELATED] != 0;
    ULONG header = EVENT_HEADER_SIZE + (related ? 8 + 16 : 0);
    if (count > ETW_MAX_DATA_DESCRIPTORS) {
        ObDereferenceObject(object);
        return STATUS_INVALID_PARAMETER;
    }
    struct {
        ULONG64 Ptr;
        ULONG Size, Reserved;
    } desc[ETW_MAX_DATA_DESCRIPTORS];
    ULONG total = header;
    if (count && !NT_SUCCESS(KiCopyFromUser(desc, (PVOID)(ULONG_PTR)descriptors, count * sizeof(desc[0])))) {
        ObDereferenceObject(object);
        return STATUS_INVALID_PARAMETER;
    }
    for (ULONG i = 0; i < count; i++) {
        total += desc[i].Size;
        if (total > 0xFFFF) {
            ObDereferenceObject(object);
            return STATUS_INTEGER_OVERFLOW;
        }
    }
    UCHAR *record = ExAllocatePool2(POOL_FLAG_PAGED, total, ETW_TAG);
    if (!record) {
        ObDereferenceObject(object);
        return STATUS_NO_MEMORY;
    }
    memset(record, 0, header);
    put16(record, 0, (USHORT)total);
    put16(record, 2, r->Wow64 ? HEADER_TYPE_EVENT32 : HEADER_TYPE_EVENT64);
    put16(record, 4, EVENT_FLAG_PROCESSOR_INDEX | (related ? EVENT_FLAG_EXTENDED_INFO : 0));
    memcpy(record + 6, block + TE_PROPERTY, 2);
    put32(record, 8, (ULONG)(ULONG_PTR)PsGetCurrentThreadId());
    put32(record, 12, (ULONG)(ULONG_PTR)PsGetCurrentProcessId());
    put64(record, 16, qpc());
    memcpy(record + 24, &r->Provider, sizeof(GUID));
    memcpy(record + 40, block + TE_DESCRIPTOR, 16);
    memcpy(record + 64, block + TE_ACTIVITY, 16);
    if (related) {
        put16(record, EVENT_HEADER_SIZE, 8 + 16);
        put16(record, EVENT_HEADER_SIZE + 2, EXT_RELATED_ACTIVITYID);
        put16(record, EVENT_HEADER_SIZE + 4, 0);
        put16(record, EVENT_HEADER_SIZE + 6, 16);
        memcpy(record + EVENT_HEADER_SIZE + 8, block + TE_RELATED, 16);
    }
    ULONG at = header;
    for (ULONG i = 0; i < count && NT_SUCCESS(status); i++) {
        if (desc[i].Size && !NT_SUCCESS(KiCopyFromUser(record + at, (PVOID)(ULONG_PTR)desc[i].Ptr, desc[i].Size)))
            status = STATUS_INVALID_PARAMETER;
        at += desc[i].Size;
    }
    if (NT_SUCCESS(status)) {
        lock();
        for (LIST_ENTRY *e = r->Guid ? r->Guid->Enables.Flink : nullptr; r->Guid && e != &r->Guid->Enables;
             e = e->Flink) {
            ETW_ENABLE *en = CONTAINING_RECORD(e, ETW_ENABLE, Link);
            ETW_SESSION *s = session_by_id(en->Logger);
            if (s && enable_covers(en, r->ProcessId) && wants(en, level, keyword))
                append(s, record, total);
        }
        unlock();
    }
    ExFreePool(record);
    ObDereferenceObject(object);
    return status;
}

/* ------------------------------------------------------------------ */

void ExpInitializeEtw(void)
{
    OBJECT_TYPE_INITIALIZER init = {};
    init.ValidAccessMask = ETW_REGISTRATION_ALL_ACCESS;
    init.DeleteProcedure = registration_delete;
    ObSetGenericMapping(&init, 0, ETW_REGISTRATION_ALL_ACCESS, 0, ETW_REGISTRATION_ALL_ACCESS);
    g_registration_type = ObCreateObjectType(L"EtwRegistration", &init);
    OBJECT_TYPE_INITIALIZER consumer = {};
    consumer.ValidAccessMask = ETW_CONSUMER_ALL_ACCESS;
    consumer.DeleteProcedure = consumer_delete;
    ObSetGenericMapping(&consumer, 0, ETW_CONSUMER_ALL_ACCESS, 0, ETW_CONSUMER_ALL_ACCESS);
    g_consumer_type = ObCreateObjectType(L"EtwConsumer", &consumer);
    KeInitializeGuardedMutex(&g_lock);
    InitializeListHead(&g_guids);
    InitializeListHead(&g_processes);
    KeInitializeEvent(&g_wake, SynchronizationEvent, FALSE);
}

/* the logger thread and the cleanup of exiting processes start once threads can be made. */
void ExpStartEtw(void)
{
    PsSetCreateProcessNotifyRoutine(process_notify, FALSE);
    HANDLE thread;
    if (NT_SUCCESS(PsCreateSystemThread(&thread, 0, nullptr, nullptr, nullptr, logger_thread, nullptr))) {
        PVOID object;
        if (NT_SUCCESS(ObReferenceObjectByHandle(thread, 0, PsThreadTypeObject, KernelMode, &object, nullptr)))
            g_logger_thread = object;
        ZwClose(thread);
    }
}

NTSTATUS NTAPI NtTraceControl(ULONG code, PVOID in, ULONG in_len, PVOID out, ULONG out_len, PULONG returned)
{
    /* wow64 marks the calls of 32-bit programs with the high bit. */
    BOOLEAN wow64 = (code & ETW_WOW64_CALLER) != 0;
    switch (code & ~ETW_WOW64_CALLER) {
    case ETW_START_LOGGER:
    case ETW_STOP_LOGGER:
    case ETW_QUERY_LOGGER:
    case ETW_FLUSH_LOGGER:
        return logger_control(code & ~ETW_WOW64_CALLER, in, in_len, out, out_len, returned);
    case ETW_REALTIME_CONNECT:
        return realtime_connect(in, in_len, out, out_len, returned);
    case ETW_REALTIME_DISCONNECT:
        return realtime_disconnect(in, in_len);
    case ETW_REGISTER_PROVIDER:
        return register_provider(in, in_len, out, out_len, returned, wow64);
    case ETW_RECEIVE_NOTIFICATION:
        return receive_notification(out, out_len, returned, wow64);
    case ETW_SEND_DATA_BLOCK:
        return send_data_block(in, in_len, out, out_len, returned);
    case ETW_REFERENCE_TIME:
        return reference_time(out, out_len, returned);
    case ETW_SET_NOTIFICATION_EVENT:
        return set_notification_event(in, in_len);
    case ETW_USED_PROCESSOR_COUNT:
        return used_processor_count(in, in_len, out, out_len, returned);
    case ETW_MAX_LOGGERS_CODE: {
        ULONG max = ETW_MAX_LOGGERS, size = sizeof(max);
        if (out_len < sizeof(max))
            return STATUS_BUFFER_TOO_SMALL;
        if (!NT_SUCCESS(KiCopyToUser(out, &max, sizeof(max))))
            return STATUS_ACCESS_VIOLATION;
        if (returned)
            KiCopyToUser(returned, &size, sizeof(size));
        return STATUS_SUCCESS;
    }
    default:
        return STATUS_NOT_SUPPORTED;
    }
}
