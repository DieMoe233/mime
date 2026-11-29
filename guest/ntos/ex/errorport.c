/*
 * the error port of windows error reporting. the kernel makes \KernelObjects\SystemErrorPortReady, a notification event
 * as DbgkpInitializePhase1SiloState of 26300 does; WerSvc names its port through SystemErrorPortInformation once it
 * listens and sets the event, and ntdll's SendMessageToWERService waits on it before it connects.
 */
#include "../ntos.h"
#include "../se/se.h"
#include <mime/ntrtlsec.h>

static WCHAR g_port[128];
static FAST_MUTEX g_lock;

void ExpInitializeErrorPort(void)
{
    static const UCHAR world[] = {1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0};
    static const UCHAR system[] = {1, 1, 0, 0, 0, 0, 0, 5, 18, 0, 0, 0};
    static const UCHAR admins[] = {1, 2, 0, 0, 0, 0, 0, 5, 32, 0, 0, 0, 32, 2, 0, 0};
    ExInitializeFastMutex(&g_lock);
    UCHAR acl[128];
    SECURITY_DESCRIPTOR sd;
    RtlCreateAcl((PACL)acl, sizeof(acl), 2);
    RtlAddAccessAllowedAce((PACL)acl, 2, READ_CONTROL | SYNCHRONIZE | EVENT_QUERY_STATE, (PSID)world);
    RtlAddAccessAllowedAce((PACL)acl, 2, EVENT_ALL_ACCESS, (PSID)admins);
    RtlAddAccessAllowedAce((PACL)acl, 2, EVENT_ALL_ACCESS, (PSID)system);
    RtlCreateSecurityDescriptor(&sd, SECURITY_DESCRIPTOR_REVISION);
    RtlSetDaclSecurityDescriptor(&sd, TRUE, (PACL)acl, FALSE);
    UNICODE_STRING name;
    RtlInitUnicodeString(&name, L"\\KernelObjects\\SystemErrorPortReady");
    OBJECT_ATTRIBUTES oa;
    InitializeObjectAttributes(&oa, &name, OBJ_PERMANENT, nullptr, &sd);
    HANDLE handle;
    if (NT_SUCCESS(ZwCreateEvent(&handle, EVENT_ALL_ACCESS, &oa, NotificationEvent, FALSE)))
        ZwClose(handle);
    else
        KiLogPrintf("dbgk: \\KernelObjects\\SystemErrorPortReady is not made");
}

/* SystemErrorPortInformation: the name of the port, as DbgkRegisterErrorPort checks it. it takes the tcb privilege. */
NTSTATUS ExpSetErrorPort(PVOID info, ULONG length)
{
    if (!SepSinglePrivilegeCheck(SE_TCB_PRIVILEGE, KeGetPreviousMode()))
        return STATUS_PRIVILEGE_NOT_HELD;
    if (!length || (length & 1) || length > 0xFFFF)
        return STATUS_INVALID_PARAMETER;
    if (length > sizeof(g_port) - sizeof(WCHAR))
        return STATUS_NAME_TOO_LONG;
    WCHAR name[RTL_NUMBER_OF(g_port)] = {};
    if (!NT_SUCCESS(KiCopyFromUser(name, info, length)))
        return STATUS_ACCESS_VIOLATION;
    ExAcquireFastMutex(&g_lock);
    memcpy(g_port, name, sizeof(g_port));
    ExReleaseFastMutex(&g_lock);
    return STATUS_SUCCESS;
}
