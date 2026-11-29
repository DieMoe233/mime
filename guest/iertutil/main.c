/*
 * iertutil.dll: the library genuine combase loads for Windows.Foundation.Uri, as the registry names it. the other
 * exports of windows' iertutil serve its browser and are not here.
 */
#include "iertutil_private.h"

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH)
        DisableThreadLibraryCalls(instance);
    return TRUE;
}

HRESULT WINAPI DllGetActivationFactory(HSTRING class_id, IActivationFactory **factory)
{
    static const WCHAR uri[] = L"Windows.Foundation.Uri";
    if (!factory)
        return E_POINTER;
    *factory = nullptr;
    UINT32 length = 0;
    const WCHAR *name = WindowsGetStringRawBuffer(class_id, &length);
    if (!name || length != wcslen(uri) || memcmp(name, uri, length * sizeof(WCHAR)))
        return CLASS_E_CLASSNOTAVAILABLE;
    return IeUriFactory(factory);
}

/* the uri objects keep no count of themselves, so the library stays. */
HRESULT WINAPI DllCanUnloadNow(void)
{
    return S_FALSE;
}

HRESULT WINAPI DllGetClassObject(REFCLSID clsid, REFIID riid, void **object)
{
    if (object)
        *object = nullptr;
    return CLASS_E_CLASSNOTAVAILABLE;
}
