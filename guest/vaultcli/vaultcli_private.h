#ifndef MIME_VAULTCLI_PRIVATE_H
#define MIME_VAULTCLI_PRIVATE_H

#include <winrt/winrt.h>
#include <mime/win32/roapi.h>
#include <mime/win32/winuser.h>

MIME_DEFINE_GUID(IID_ICredentialFactory, 0x54EF13A1, 0xBF26, 0x47B5, 0x97, 0xDD, 0xDE, 0x77, 0x9B, 0x7C, 0xAD, 0x58);
MIME_DEFINE_GUID(IID_IPasswordCredential, 0x6AB18989, 0xC720, 0x41A7, 0xA6, 0xC1, 0xFE, 0xAD, 0xB3, 0x63, 0x29, 0xA0);
/* IMap, IIterable of IKeyValuePair and IObservableMap of String and Object. */
MIME_DEFINE_GUID(IID_IMap_String_Object, 0x1B0D3570, 0x0877, 0x5EC2, 0x8A, 0x2C, 0x3B, 0x95, 0x39, 0x50, 0x6A, 0xCA);
MIME_DEFINE_GUID(IID_IIterable_Pair_String_Object, 0xFE2F3D47, 0x5D47, 0x5499, 0x83, 0x74, 0x43, 0x0C, 0x7C, 0xDA,
                 0x02, 0x04);
MIME_DEFINE_GUID(IID_IObservableMap_String_Object, 0x236AAC9D, 0xFB12, 0x5C4D, 0xA4, 0x1C, 0x9E, 0x44, 0x5F, 0xB4,
                 0xD7, 0xEC);

ROAPI BOOL WINAPI RoOriginateError(HRESULT error, HSTRING message);
ROAPI BOOL WINAPI RoOriginateErrorW(HRESULT error, UINT length, LPCWSTR message);

#define SLOT(p, i) ((*(void ***)(p))[i])

/* the strings of the errors, numbered as the string table of windows' library. */
enum {
    VAULT_INVALID_CREDENTIAL = 1000,
    VAULT_PROPERTY_NOT_FOUND = 1002,
    VAULT_INVALID_RESOURCE = 1003,
    VAULT_INVALID_USERNAME = 1004,
    VAULT_INVALID_PASSWORD = 1005,
    VAULT_GET_FAILED = 1009,
    VAULT_CREATE_CREDENTIAL = 1013,
    VAULT_INVALID_ARGUMENT = 1014,
    VAULT_CREATE_FACTORY = 1015,
    VAULT_CREATE_PASSWORD = 1016,
    VAULT_INVALID_TYPE = 1017,
    VAULT_CREATE_SET = 1018,
    VAULT_INSERT_FAILED = 1019,
    VAULT_RESTRICTED = 1020,
};

extern HINSTANCE VaultModule;

void VaultOriginate(HRESULT error, UINT message);
DWORD VaultPrivilege(BOOL unprivileged, BOOL *matches);
HRESULT VaultFactoryNew(const WRT_CLASS *class, const void *const *vtables, IActivationFactory **out);
void VaultFactoryDestroy(WRT_OBJECT *object);
HRESULT STDMETHODCALLTYPE VaultFactoryQuery(void *This, REFIID riid, void **object);
ULONG STDMETHODCALLTYPE VaultFactoryAddRef(void *This);
ULONG STDMETHODCALLTYPE VaultFactoryRelease(void *This);
#define VAULT_FACTORY_SLOTS                                                                                            \
    (const void *)VaultFactoryQuery, (const void *)VaultFactoryAddRef, (const void *)VaultFactoryRelease,              \
        (const void *)WrtSlotGetIids, (const void *)WrtSlotGetRuntimeClassName, (const void *)WrtSlotGetTrustLevel

HRESULT CredentialFactory(IActivationFactory **out);
HRESULT StoreFactory(IActivationFactory **out);
HRESULT StoreNew(IInspectable **out);
HRESULT StoreCreateSet(const GUID *application_id, BOOLEAN hidden, IInspectable **out);

#endif
