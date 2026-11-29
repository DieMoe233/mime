#include "vaultcli_private.h"

typedef struct CREDENTIAL {
    WRT_AGILE Object;
    SRWLOCK Lock;
    HSTRING Resource, UserName, Password;
    BOOL PasswordLoaded;
    IInspectable *Properties;
} CREDENTIAL;

static CREDENTIAL *credential_of(void *iface)
{
    return (CREDENTIAL *)((WRT_IFACE *)iface)->Owner;
}

static HRESULT get_string(CREDENTIAL *c, HSTRING *field, HSTRING *out, UINT message)
{
    if (!out) {
        VaultOriginate(E_INVALIDARG, message);
        return E_INVALIDARG;
    }
    AcquireSRWLockShared(&c->Lock);
    HRESULT hr = WindowsDuplicateString(*field, out);
    ReleaseSRWLockShared(&c->Lock);
    if (FAILED(hr))
        RoOriginateError(hr, nullptr);
    return hr;
}

/* an empty string is refused, as the null string it is. */
static HRESULT put_string(CREDENTIAL *c, HSTRING *field, HSTRING value, UINT message)
{
    if (!value) {
        VaultOriginate(E_INVALIDARG, message);
        return E_INVALIDARG;
    }
    HSTRING copy;
    HRESULT hr = WindowsDuplicateString(value, &copy);
    if (FAILED(hr))
        return hr;
    AcquireSRWLockExclusive(&c->Lock);
    HSTRING old = *field;
    *field = copy;
    ReleaseSRWLockExclusive(&c->Lock);
    WindowsDeleteString(old);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE get_resource(void *This, HSTRING *out)
{
    return get_string(credential_of(This), &credential_of(This)->Resource, out, VAULT_INVALID_RESOURCE);
}

static HRESULT STDMETHODCALLTYPE put_resource(void *This, HSTRING value)
{
    return put_string(credential_of(This), &credential_of(This)->Resource, value, VAULT_INVALID_RESOURCE);
}

static HRESULT STDMETHODCALLTYPE get_user_name(void *This, HSTRING *out)
{
    return get_string(credential_of(This), &credential_of(This)->UserName, out, VAULT_INVALID_USERNAME);
}

static HRESULT STDMETHODCALLTYPE put_user_name(void *This, HSTRING value)
{
    return put_string(credential_of(This), &credential_of(This)->UserName, value, VAULT_INVALID_USERNAME);
}

/* a credential whose password is neither given nor retrieved answers the null string. */
static HRESULT STDMETHODCALLTYPE get_password(void *This, HSTRING *out)
{
    CREDENTIAL *c = credential_of(This);
    if (!out) {
        VaultOriginate(E_INVALIDARG, VAULT_INVALID_PASSWORD);
        return E_INVALIDARG;
    }
    *out = nullptr;
    AcquireSRWLockShared(&c->Lock);
    HRESULT hr = c->PasswordLoaded ? WindowsDuplicateString(c->Password, out) : S_OK;
    ReleaseSRWLockShared(&c->Lock);
    if (FAILED(hr))
        RoOriginateError(hr, nullptr);
    return hr;
}

static HRESULT STDMETHODCALLTYPE put_password(void *This, HSTRING value)
{
    CREDENTIAL *c = credential_of(This);
    if (!value) {
        VaultOriginate(E_INVALIDARG, VAULT_INVALID_PASSWORD);
        return E_INVALIDARG;
    }
    HSTRING copy;
    HRESULT hr = WindowsDuplicateString(value, &copy);
    if (FAILED(hr)) {
        VaultOriginate(hr, VAULT_CREATE_PASSWORD);
        return hr;
    }
    AcquireSRWLockExclusive(&c->Lock);
    HSTRING old = c->Password;
    c->Password = copy;
    c->PasswordLoaded = TRUE;
    ReleaseSRWLockExclusive(&c->Lock);
    WindowsDeleteString(old);
    return S_OK;
}

/*
 * the password of a named credential comes from the web password items of the default vault. mime keeps no vault,
 * PasswordVault is not served, so no item is ever found: windows answers ERROR_NOT_FOUND from VaultGetItem then.
 */
static HRESULT STDMETHODCALLTYPE retrieve_password(void *This)
{
    CREDENTIAL *c = credential_of(This);
    AcquireSRWLockShared(&c->Lock);
    BOOL have = c->Password || c->PasswordLoaded, named = c->Resource && c->UserName;
    ReleaseSRWLockShared(&c->Lock);
    if (have)
        return S_OK;
    if (!named) {
        VaultOriginate(E_INVALIDARG, VAULT_INVALID_ARGUMENT);
        return E_INVALIDARG;
    }
    HRESULT hr = HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
    VaultOriginate(hr, VAULT_GET_FAILED);
    return hr;
}

/* the property set is made with the first call and kept. */
static HRESULT STDMETHODCALLTYPE get_properties(void *This, void **out)
{
    CREDENTIAL *c = credential_of(This);
    if (!out) {
        VaultOriginate(E_INVALIDARG, VAULT_INVALID_ARGUMENT);
        return E_INVALIDARG;
    }
    AcquireSRWLockExclusive(&c->Lock);
    HRESULT hr = S_OK;
    if (!c->Properties) {
        hr = StoreCreateSet(nullptr, FALSE, &c->Properties);
        if (FAILED(hr))
            VaultOriginate(hr, VAULT_CREATE_SET);
    }
    IInspectable *set = c->Properties;
    if (set)
        set->lpVtbl->AddRef(set);
    ReleaseSRWLockExclusive(&c->Lock);
    if (FAILED(hr))
        return hr;
    *out = nullptr;
    hr = set->lpVtbl->QueryInterface(set, &IID_IPropertySet, out);
    set->lpVtbl->Release(set);
    return hr;
}

static const void *const g_credential_vtbl[] = {WRT_SLOTS_INSPECTABLE, get_resource, put_resource, get_user_name,
                                                put_user_name,         get_password, put_password, retrieve_password,
                                                get_properties};

static void credential_destroy(WRT_OBJECT *object)
{
    CREDENTIAL *c = (CREDENTIAL *)object;
    WindowsDeleteString(c->Resource);
    WindowsDeleteString(c->UserName);
    WindowsDeleteString(c->Password);
    if (c->Properties)
        c->Properties->lpVtbl->Release(c->Properties);
    HeapFree(GetProcessHeap(), 0, c);
}

/* GetIids of windows' class lists IInspectable last, which QueryInterface answers with the first interface. */
static const WRT_CLASS g_credential_class = {L"Windows.Security.Credentials.PasswordCredential",
                                             3,
                                             {&IID_IPasswordCredential, &IID_IWeakReferenceSource, &IID_IInspectable},
                                             0,
                                             credential_destroy};

static HRESULT credential_new(CREDENTIAL **out)
{
    CREDENTIAL *c = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*c));
    *out = c;
    if (!c)
        return E_OUTOFMEMORY;
    const void *vtables[] = {g_credential_vtbl, &WrtWeakSourceVtbl, g_credential_vtbl};
    WrtAgileInit(&c->Object, &g_credential_class, vtables);
    InitializeSRWLock(&c->Lock);
    return S_OK;
}

/*
 * CPasswordCredential::Initialize: the three strings, then the property set, with the application of the browser in
 * an app container that holds its capability.
 */
static HRESULT credential_initialize(CREDENTIAL *c, HSTRING resource, HSTRING user, HSTRING password)
{
    if (!resource || !user || !password) {
        VaultOriginate(E_INVALIDARG, VAULT_INVALID_ARGUMENT);
        return E_INVALIDARG;
    }
    HRESULT hr = WindowsDuplicateString(resource, &c->Resource);
    if (SUCCEEDED(hr))
        hr = WindowsDuplicateString(user, &c->UserName);
    if (SUCCEEDED(hr))
        hr = WindowsDuplicateString(password, &c->Password);
    if (FAILED(hr))
        return hr;
    BOOL privileged = FALSE;
    DWORD error = VaultPrivilege(FALSE, &privileged);
    if (error)
        return HRESULT_FROM_WIN32(error);
    static const GUID ie_app_id = {0x4E3CB6D5, 0x2556, 0x4CD8, {0xA4, 0x8D, 0xC7, 0x55, 0xC7, 0x37, 0xCB, 0xA6}};
    hr = StoreCreateSet(privileged ? &ie_app_id : nullptr, FALSE, &c->Properties);
    if (FAILED(hr)) {
        VaultOriginate(hr, VAULT_CREATE_SET);
        return hr;
    }
    c->PasswordLoaded = TRUE;
    return S_OK;
}

/* ------------------------------------------------------------------ the factory */

static HRESULT STDMETHODCALLTYPE factory_activate(void *This, IInspectable **out)
{
    if (!out) {
        VaultOriginate(E_INVALIDARG, VAULT_INVALID_ARGUMENT);
        return E_INVALIDARG;
    }
    CREDENTIAL *c;
    HRESULT hr = credential_new(&c);
    if (FAILED(hr)) {
        RoOriginateError(hr, nullptr);
        return hr;
    }
    *out = WrtAgileIface(&c->Object);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE factory_create(void *This, HSTRING resource, HSTRING user, HSTRING password,
                                                void **out)
{
    if (!out) {
        VaultOriginate(E_INVALIDARG, VAULT_INVALID_CREDENTIAL);
        return E_INVALIDARG;
    }
    CREDENTIAL *c;
    HRESULT hr = credential_new(&c);
    if (FAILED(hr)) {
        RoOriginateError(hr, nullptr);
        return hr;
    }
    hr = credential_initialize(c, resource, user, password);
    if (FAILED(hr)) {
        VaultOriginate(hr, VAULT_CREATE_CREDENTIAL);
        WrtAgileRelease((WRT_IFACE *)WrtAgileIface(&c->Object));
        return hr;
    }
    *out = WrtAgileIface(&c->Object);
    return S_OK;
}

static const void *const g_activate_vtbl[] = {VAULT_FACTORY_SLOTS, factory_activate};
static const void *const g_create_vtbl[] = {VAULT_FACTORY_SLOTS, factory_create};

static const WRT_CLASS g_factory_class = {nullptr, 2, {&IID_IActivationFactory, &IID_ICredentialFactory}, 0,
                                          VaultFactoryDestroy};

HRESULT CredentialFactory(IActivationFactory **out)
{
    const void *vtables[] = {g_activate_vtbl, g_create_vtbl};
    return VaultFactoryNew(&g_factory_class, vtables, out);
}
