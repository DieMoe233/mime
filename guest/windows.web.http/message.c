/* HttpMethod, HttpRequestMessage and HttpResponseMessage, and their factories. */
#include "windows_web_http_private.h"
#include <rtl.h>

static void factory_destroy(WRT_OBJECT *object)
{
    HeapFree(GetProcessHeap(), 0, object);
}

static HRESULT factory_new(const WRT_CLASS *class, const void *const *vtables, IActivationFactory **out)
{
    WRT_AGILE *f = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*f));
    if (!f)
        return E_OUTOFMEMORY;
    WrtAgileInit(f, class, vtables);
    *out = (IActivationFactory *)WrtAgileIface(f);
    return S_OK;
}

/* replaces a referenced pointer under the lock of its object. */
static void swap(SRWLOCK *lock, IUnknown **slot, IUnknown *value)
{
    HttpAddRef(value);
    AcquireSRWLockExclusive(lock);
    IUnknown *old = *slot;
    *slot = value;
    ReleaseSRWLockExclusive(lock);
    HttpRelease(old);
}

static HRESULT read_slot(SRWLOCK *lock, IUnknown *const *slot, void **out)
{
    if (!out)
        return E_POINTER;
    AcquireSRWLockShared(lock);
    *out = *slot;
    HttpAddRef(*out);
    ReleaseSRWLockShared(lock);
    return S_OK;
}

/* ------------------------------------------------------------------ HttpMethod */

typedef struct METHOD {
    WRT_AGILE Object;
    HSTRING Name;
} METHOD;

static HRESULT STDMETHODCALLTYPE method_get(void *This, HSTRING *out)
{
    if (!out)
        return E_POINTER;
    return WindowsDuplicateString(((METHOD *)((WRT_IFACE *)This)->Owner)->Name, out);
}

static const void *const g_method_vtbl[] = {WRT_SLOTS_INSPECTABLE, method_get};
static const void *const g_method_string_vtbl[] = {WRT_SLOTS_INSPECTABLE, method_get};

static void method_destroy(WRT_OBJECT *object)
{
    METHOD *m = (METHOD *)object;
    WindowsDeleteString(m->Name);
    HeapFree(GetProcessHeap(), 0, m);
}

static const WRT_CLASS g_method_class = {L"Windows.Web.Http.HttpMethod", 2, {&IID_IHttpMethod, &IID_IWrtStringable},
                                         0, method_destroy};

static BOOL is_token(const WCHAR *text, UINT32 length)
{
    if (!length)
        return FALSE;
    for (UINT32 i = 0; i < length; i++)
        if (text[i] <= 0x20 || text[i] >= 0x7F || wcschr(L"()<>@,;:\\\"/[]?={}", text[i]))
            return FALSE;
    return TRUE;
}

HRESULT HttpMethodNew(const WCHAR *name, void **out)
{
    *out = nullptr;
    METHOD *m = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*m));
    if (!m)
        return E_OUTOFMEMORY;
    HRESULT hr = HttpString(name, wcslen(name), &m->Name);
    if (FAILED(hr)) {
        HeapFree(GetProcessHeap(), 0, m);
        return hr;
    }
    const void *vtables[] = {g_method_vtbl, g_method_string_vtbl};
    WrtAgileInit(&m->Object, &g_method_class, vtables);
    *out = WrtAgileIface(&m->Object);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE method_activate(void *This, IInspectable **out)
{
    if (out)
        *out = nullptr;
    return E_NOTIMPL;
}

static HRESULT STDMETHODCALLTYPE method_create(void *This, HSTRING name, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    UINT32 length;
    const WCHAR *text = WindowsGetStringRawBuffer(name, &length);
    if (!is_token(text, length))
        return E_INVALIDARG;
    WCHAR *copy = HeapAlloc(GetProcessHeap(), 0, (length + 1) * sizeof(WCHAR));
    if (!copy)
        return E_OUTOFMEMORY;
    memcpy(copy, text, length * sizeof(WCHAR));
    copy[length] = 0;
    HRESULT hr = HttpMethodNew(copy, out);
    HeapFree(GetProcessHeap(), 0, copy);
    return hr;
}

static HRESULT STDMETHODCALLTYPE method_delete(void *This, void **out) { return HttpMethodNew(L"DELETE", out); }
static HRESULT STDMETHODCALLTYPE method_get_get(void *This, void **out) { return HttpMethodNew(L"GET", out); }
static HRESULT STDMETHODCALLTYPE method_head(void *This, void **out) { return HttpMethodNew(L"HEAD", out); }
static HRESULT STDMETHODCALLTYPE method_options(void *This, void **out) { return HttpMethodNew(L"OPTIONS", out); }
static HRESULT STDMETHODCALLTYPE method_patch(void *This, void **out) { return HttpMethodNew(L"PATCH", out); }
static HRESULT STDMETHODCALLTYPE method_post(void *This, void **out) { return HttpMethodNew(L"POST", out); }
static HRESULT STDMETHODCALLTYPE method_put(void *This, void **out) { return HttpMethodNew(L"PUT", out); }

static const void *const g_method_activate_vtbl[] = {WRT_SLOTS_INSPECTABLE, method_activate};
static const void *const g_method_factory_vtbl[] = {WRT_SLOTS_INSPECTABLE, method_create};
static const void *const g_method_statics_vtbl[] = {WRT_SLOTS_INSPECTABLE, method_delete, method_get_get,
                                                    method_head,           method_options, method_patch,
                                                    method_post,           method_put};
static const WRT_CLASS g_method_factory = {
    nullptr, 3, {&IID_IActivationFactory, &IID_IHttpMethodFactory, &IID_IHttpMethodStatics}, 0, factory_destroy};

HRESULT HttpMethodFactory(IActivationFactory **out)
{
    static const void *const vtables[] = {g_method_activate_vtbl, g_method_factory_vtbl, g_method_statics_vtbl};
    return factory_new(&g_method_factory, vtables, out);
}

/* ------------------------------------------------------------------ HttpRequestMessage */

struct REQUEST {
    WRT_AGILE Object;
    SRWLOCK Lock;
    IUnknown *Method, *Uri, *Content, *Properties, *Transport;
    HEADERS *Headers;
    HSTRING Annotation;
};

/* ------------------------------------------------------------------ HttpTransportInformation */

typedef struct TRANSPORT {
    WRT_AGILE Object;
    INT32 Severity;
    IUnknown *Errors;
} TRANSPORT;

static TRANSPORT *transport_of(void *iface)
{
    return (TRANSPORT *)((WRT_IFACE *)iface)->Owner;
}

/* the certificate of the server is a class of certenroll, which mime has not: there is none to give. */
static HRESULT STDMETHODCALLTYPE transport_certificate(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE transport_severity(void *This, INT32 *out)
{
    if (!out)
        return E_POINTER;
    *out = transport_of(This)->Severity;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE transport_errors(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    *out = transport_of(This)->Errors;
    HttpAddRef(*out);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE transport_intermediates(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    return HttpEnumVectorNew(&HttpNoCertificates, TRUE, nullptr, 0, out);
}

static HRESULT STDMETHODCALLTYPE transport_to_string(void *This, HSTRING *out)
{
    return HttpString(L"Windows.Web.Http.HttpTransportInformation", 41, out);
}

static const void *const g_transport_vtbl[] = {WRT_SLOTS_INSPECTABLE, transport_certificate, transport_severity,
                                               transport_errors, transport_intermediates};
static const void *const g_transport_string_vtbl[] = {WRT_SLOTS_INSPECTABLE, transport_to_string};

static void transport_destroy(WRT_OBJECT *object)
{
    TRANSPORT *t = (TRANSPORT *)object;
    HttpRelease(t->Errors);
    HeapFree(GetProcessHeap(), 0, t);
}

static const WRT_CLASS g_transport_class = {L"Windows.Web.Http.HttpTransportInformation",
                                            2,
                                            {&IID_IHttpTransportInformation, &IID_IWrtStringable},
                                            0,
                                            transport_destroy};

/*
 * a connection that is not secure has no transport information to tell. a secure one that wininet let through
 * had either no error or errors the filter said to ignore, which show in the flags of the handle.
 */
void HttpTransportFill(REQUEST *r, HINTERNET request)
{
    DWORD flags = 0, size = sizeof(flags);
    InternetQueryOptionW(request, INTERNET_OPTION_SECURITY_FLAGS, &flags, &size);
    if (!(flags & SECURITY_FLAG_SECURE))
        return;
    INT32 errors[4];
    UINT32 count = 0;
    if (flags & SECURITY_FLAG_IGNORE_UNKNOWN_CA)
        errors[count++] = 1;
    if (flags & SECURITY_FLAG_IGNORE_CERT_DATE_INVALID)
        errors[count++] = 3;
    if (flags & SECURITY_FLAG_IGNORE_WRONG_USAGE)
        errors[count++] = 6;
    if (flags & SECURITY_FLAG_IGNORE_CERT_CN_INVALID)
        errors[count++] = 7;
    TRANSPORT *t = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*t));
    if (!t)
        return;
    const void *vtables[] = {g_transport_vtbl, g_transport_string_vtbl};
    WrtAgileInit(&t->Object, &g_transport_class, vtables);
    /* HttpServerCertificateErrorSeverity: None, Ignorable. */
    t->Severity = count ? 1 : 0;
    if (FAILED(HttpEnumVectorNew(&HttpChainValidationResults, TRUE, errors, count, (void **)&t->Errors))) {
        WrtAgileRelease((WRT_IFACE *)WrtAgileIface(&t->Object));
        return;
    }
    IUnknown *old;
    AcquireSRWLockExclusive(&r->Lock);
    old = r->Transport;
    r->Transport = (IUnknown *)WrtAgileIface(&t->Object);
    ReleaseSRWLockExclusive(&r->Lock);
    HttpRelease(old);
}

static REQUEST *request_of(void *iface)
{
    return (REQUEST *)((WRT_IFACE *)iface)->Owner;
}

typedef HRESULT(STDMETHODCALLTYPE *GET_STRING)(void *, HSTRING *);

static HRESULT STDMETHODCALLTYPE request_get_content(void *This, void **out)
{
    REQUEST *r = request_of(This);
    return read_slot(&r->Lock, &r->Content, out);
}

static HRESULT STDMETHODCALLTYPE request_put_content(void *This, IUnknown *value)
{
    REQUEST *r = request_of(This);
    swap(&r->Lock, &r->Content, value);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE request_get_headers(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    *out = HttpHeadersIface(request_of(This)->Headers);
    HttpAddRef(*out);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE request_get_method(void *This, void **out)
{
    REQUEST *r = request_of(This);
    return read_slot(&r->Lock, &r->Method, out);
}

static HRESULT STDMETHODCALLTYPE request_put_method(void *This, IUnknown *value)
{
    if (!value)
        return E_INVALIDARG;
    REQUEST *r = request_of(This);
    swap(&r->Lock, &r->Method, value);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE request_get_uri(void *This, void **out)
{
    REQUEST *r = request_of(This);
    return read_slot(&r->Lock, &r->Uri, out);
}

static HRESULT STDMETHODCALLTYPE request_put_uri(void *This, IUnknown *value)
{
    REQUEST *r = request_of(This);
    swap(&r->Lock, &r->Uri, value);
    return S_OK;
}

/* a PropertySet of WinTypes, made when it is first asked for. */
static HRESULT STDMETHODCALLTYPE request_get_properties(void *This, void **out)
{
    static const WCHAR name[] = L"Windows.Foundation.Collections.PropertySet";
    if (!out)
        return E_POINTER;
    *out = nullptr;
    REQUEST *r = request_of(This);
    AcquireSRWLockShared(&r->Lock);
    BOOL have = r->Properties != nullptr;
    ReleaseSRWLockShared(&r->Lock);
    if (!have) {
        HSTRING_HEADER header;
        HSTRING class_id;
        IInspectable *set = nullptr;
        IUnknown *map = nullptr;
        HRESULT hr = WindowsCreateStringReference(name, RTL_NUMBER_OF(name) - 1, &header, &class_id);
        if (SUCCEEDED(hr))
            hr = RoActivateInstance(class_id, &set);
        if (SUCCEEDED(hr))
            hr = set->lpVtbl->QueryInterface(set, &IID_IMap_String_Object, (void **)&map);
        HttpRelease(set);
        if (FAILED(hr))
            return hr;
        AcquireSRWLockExclusive(&r->Lock);
        if (!r->Properties) {
            r->Properties = map;
            map = nullptr;
        }
        ReleaseSRWLockExclusive(&r->Lock);
        HttpRelease(map);
    }
    return read_slot(&r->Lock, &r->Properties, out);
}

static HRESULT STDMETHODCALLTYPE request_get_transport(void *This, void **out)
{
    REQUEST *r = request_of(This);
    return read_slot(&r->Lock, &r->Transport, out);
}

static HRESULT STDMETHODCALLTYPE request_get_annotation(void *This, HSTRING *out)
{
    if (!out)
        return E_POINTER;
    REQUEST *r = request_of(This);
    AcquireSRWLockShared(&r->Lock);
    HRESULT hr = WindowsDuplicateString(r->Annotation, out);
    ReleaseSRWLockShared(&r->Lock);
    return hr;
}

static HRESULT STDMETHODCALLTYPE request_put_annotation(void *This, HSTRING value)
{
    REQUEST *r = request_of(This);
    HSTRING copy;
    HRESULT hr = WindowsDuplicateString(value, &copy);
    if (FAILED(hr))
        return hr;
    AcquireSRWLockExclusive(&r->Lock);
    HSTRING old = r->Annotation;
    r->Annotation = copy;
    ReleaseSRWLockExclusive(&r->Lock);
    WindowsDeleteString(old);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE request_close(void *This)
{
    REQUEST *r = request_of(This);
    swap(&r->Lock, &r->Content, nullptr);
    return S_OK;
}

HRESULT HttpRequestParts(REQUEST *r, HSTRING *method, HSTRING *url, HEADERS **headers, IUnknown **content)
{
    *method = *url = nullptr;
    AcquireSRWLockShared(&r->Lock);
    IUnknown *m = r->Method, *u = r->Uri;
    *content = r->Content;
    HttpAddRef(m);
    HttpAddRef(u);
    HttpAddRef(*content);
    ReleaseSRWLockShared(&r->Lock);
    *headers = r->Headers;
    HRESULT hr = m && u ? S_OK : E_ILLEGAL_METHOD_CALL;
    if (SUCCEEDED(hr))
        hr = ((GET_STRING)SLOT(m, 6))(m, method);
    /* the absolute form, slot 6 of IUriRuntimeClass. */
    if (SUCCEEDED(hr))
        hr = ((GET_STRING)SLOT(u, 6))(u, url);
    HttpRelease(m);
    HttpRelease(u);
    if (FAILED(hr)) {
        WindowsDeleteString(*method);
        WindowsDeleteString(*url);
        *method = *url = nullptr;
        HttpRelease(*content);
        *content = nullptr;
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE request_to_string(void *This, HSTRING *out)
{
    HSTRING method, url;
    HEADERS *headers;
    IUnknown *content;
    HRESULT hr = HttpRequestParts(request_of(This), &method, &url, &headers, &content);
    if (FAILED(hr))
        return HttpString(L"", 0, out);
    HttpRelease(content);
    UINT32 m, u;
    const WCHAR *method_text = WindowsGetStringRawBuffer(method, &m), *url_text = WindowsGetStringRawBuffer(url, &u);
    SIZE_T size = m + u + 2;
    WCHAR *text = HeapAlloc(GetProcessHeap(), 0, size * sizeof(WCHAR));
    if (text) {
        _snwprintf(text, size, L"%.*s %.*s", (int)m, method_text, (int)u, url_text);
        hr = HttpString(text, wcslen(text), out);
        HeapFree(GetProcessHeap(), 0, text);
    } else {
        hr = E_OUTOFMEMORY;
    }
    WindowsDeleteString(method);
    WindowsDeleteString(url);
    return hr;
}

static const void *const g_request_vtbl[] = {
    WRT_SLOTS_INSPECTABLE,  request_get_content, request_put_content, request_get_headers,  request_get_method,
    request_put_method,     request_get_properties, request_get_uri,  request_put_uri,      request_get_transport};
static const void *const g_request2_vtbl[] = {WRT_SLOTS_INSPECTABLE, request_get_annotation, request_put_annotation};
static const void *const g_request_closable_vtbl[] = {WRT_SLOTS_INSPECTABLE, request_close};
static const void *const g_request_string_vtbl[] = {WRT_SLOTS_INSPECTABLE, request_to_string};

static void request_destroy(WRT_OBJECT *object)
{
    REQUEST *r = (REQUEST *)object;
    HttpRelease(r->Method);
    HttpRelease(r->Uri);
    HttpRelease(r->Content);
    HttpRelease(r->Properties);
    HttpRelease(r->Transport);
    WindowsDeleteString(r->Annotation);
    if (r->Headers)
        HttpRelease(HttpHeadersIface(r->Headers));
    HeapFree(GetProcessHeap(), 0, r);
}

static const WRT_CLASS g_request_class = {
    L"Windows.Web.Http.HttpRequestMessage",
    4,
    {&IID_IHttpRequestMessage, &IID_IHttpRequestMessage2, &IID_IClosable, &IID_IWrtStringable},
    0,
    request_destroy};

HRESULT HttpRequestNew(IUnknown *method, IUnknown *uri, REQUEST **out)
{
    *out = nullptr;
    REQUEST *r = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*r));
    if (!r)
        return E_OUTOFMEMORY;
    const void *vtables[] = {g_request_vtbl, g_request2_vtbl, g_request_closable_vtbl, g_request_string_vtbl};
    WrtAgileInit(&r->Object, &g_request_class, vtables);
    InitializeSRWLock(&r->Lock);
    HRESULT hr = HttpHeadersNew(HEADERS_REQUEST, &r->Headers);
    if (SUCCEEDED(hr) && !method)
        hr = HttpMethodNew(L"GET", (void **)&r->Method);
    else
        HttpAddRef(r->Method = method);
    HttpAddRef(r->Uri = uri);
    if (FAILED(hr)) {
        WrtAgileRelease((WRT_IFACE *)WrtAgileIface(&r->Object));
        return hr;
    }
    *out = r;
    return S_OK;
}

HEADERS *HttpRequestHeaders(REQUEST *r)
{
    return r->Headers;
}

IInspectable *HttpRequestIface(REQUEST *r)
{
    return WrtAgileIface(&r->Object);
}

REQUEST *HttpRequestOf(void *iface)
{
    return iface && ((WRT_IFACE *)iface)->Vtbl == g_request_vtbl ? request_of(iface) : nullptr;
}

static HRESULT STDMETHODCALLTYPE request_activate(void *This, IInspectable **out)
{
    if (!out)
        return E_POINTER;
    REQUEST *r;
    HRESULT hr = HttpRequestNew(nullptr, nullptr, &r);
    *out = SUCCEEDED(hr) ? HttpRequestIface(r) : nullptr;
    return hr;
}

static HRESULT STDMETHODCALLTYPE request_create(void *This, IUnknown *method, IUnknown *uri, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    if (!method || !uri)
        return E_INVALIDARG;
    REQUEST *r;
    HRESULT hr = HttpRequestNew(method, uri, &r);
    if (SUCCEEDED(hr))
        *out = HttpRequestIface(r);
    return hr;
}

static const void *const g_request_activate_vtbl[] = {WRT_SLOTS_INSPECTABLE, request_activate};
static const void *const g_request_factory_vtbl[] = {WRT_SLOTS_INSPECTABLE, request_create};
static const WRT_CLASS g_request_factory = {nullptr, 2, {&IID_IActivationFactory, &IID_IHttpRequestMessageFactory},
                                            0, factory_destroy};

HRESULT HttpRequestFactory(IActivationFactory **out)
{
    static const void *const vtables[] = {g_request_activate_vtbl, g_request_factory_vtbl};
    return factory_new(&g_request_factory, vtables, out);
}

/* ------------------------------------------------------------------ HttpResponseMessage */

struct RESPONSE {
    WRT_AGILE Object;
    SRWLOCK Lock;
    UINT32 Status;
    HSTRING Reason;
    INT32 Version, Source;
    IUnknown *Request, *Content;
    HEADERS *Headers;
};

static RESPONSE *response_of(void *iface)
{
    return (RESPONSE *)((WRT_IFACE *)iface)->Owner;
}

static HRESULT STDMETHODCALLTYPE response_get_content(void *This, void **out)
{
    RESPONSE *r = response_of(This);
    return read_slot(&r->Lock, &r->Content, out);
}

static HRESULT STDMETHODCALLTYPE response_put_content(void *This, IUnknown *value)
{
    RESPONSE *r = response_of(This);
    swap(&r->Lock, &r->Content, value);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE response_get_headers(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    *out = HttpHeadersIface(response_of(This)->Headers);
    HttpAddRef(*out);
    return S_OK;
}

static BOOL success(UINT32 status)
{
    return status >= 200 && status <= 299;
}

static HRESULT STDMETHODCALLTYPE response_is_success(void *This, BOOLEAN *out)
{
    if (!out)
        return E_POINTER;
    *out = success(response_of(This)->Status);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE response_get_reason(void *This, HSTRING *out)
{
    if (!out)
        return E_POINTER;
    RESPONSE *r = response_of(This);
    AcquireSRWLockShared(&r->Lock);
    HRESULT hr = WindowsDuplicateString(r->Reason, out);
    ReleaseSRWLockShared(&r->Lock);
    return hr;
}

static HRESULT STDMETHODCALLTYPE response_put_reason(void *This, HSTRING value)
{
    RESPONSE *r = response_of(This);
    HSTRING copy;
    HRESULT hr = WindowsDuplicateString(value, &copy);
    if (FAILED(hr))
        return hr;
    AcquireSRWLockExclusive(&r->Lock);
    HSTRING old = r->Reason;
    r->Reason = copy;
    ReleaseSRWLockExclusive(&r->Lock);
    WindowsDeleteString(old);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE response_get_request(void *This, void **out)
{
    RESPONSE *r = response_of(This);
    return read_slot(&r->Lock, &r->Request, out);
}

static HRESULT STDMETHODCALLTYPE response_put_request(void *This, IUnknown *value)
{
    RESPONSE *r = response_of(This);
    swap(&r->Lock, &r->Request, value);
    return S_OK;
}

static HRESULT get_int(INT32 *field, INT32 *out)
{
    if (!out)
        return E_POINTER;
    *out = *field;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE response_get_source(void *This, INT32 *out)
{
    return get_int(&response_of(This)->Source, out);
}

static HRESULT STDMETHODCALLTYPE response_put_source(void *This, INT32 value)
{
    response_of(This)->Source = value;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE response_get_status(void *This, INT32 *out)
{
    return get_int((INT32 *)&response_of(This)->Status, out);
}

static HRESULT STDMETHODCALLTYPE response_put_status(void *This, INT32 value)
{
    if (value < 0 || value > 999)
        return E_INVALIDARG;
    response_of(This)->Status = (UINT32)value;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE response_get_version(void *This, INT32 *out)
{
    return get_int(&response_of(This)->Version, out);
}

static HRESULT STDMETHODCALLTYPE response_put_version(void *This, INT32 value)
{
    response_of(This)->Version = value;
    return S_OK;
}

/* the status codes windows names have an HTTP_E_STATUS of their own, any other the unexpected one. */
HRESULT HttpStatusError(UINT32 status)
{
    if (success(status))
        return S_OK;
    return status >= 300 && status <= 505 ? (HRESULT)(HTTP_E_STATUS_BASE + status) : HTTP_E_STATUS_UNEXPECTED;
}

static HRESULT STDMETHODCALLTYPE response_ensure_success(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    HRESULT hr = HttpStatusError(response_of(This)->Status);
    if (FAILED(hr))
        return hr;
    *out = This;
    HttpAddRef(This);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE response_close(void *This)
{
    RESPONSE *r = response_of(This);
    swap(&r->Lock, &r->Content, nullptr);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE response_to_string(void *This, HSTRING *out)
{
    RESPONSE *r = response_of(This);
    WCHAR text[160];
    UINT32 n;
    AcquireSRWLockShared(&r->Lock);
    const WCHAR *reason = WindowsGetStringRawBuffer(r->Reason, &n);
    _snwprintf(text, RTL_NUMBER_OF(text), L"StatusCode: %u, ReasonPhrase: '%.*s'", r->Status, (int)(n < 100 ? n : 100),
               reason);
    ReleaseSRWLockShared(&r->Lock);
    return HttpString(text, wcslen(text), out);
}

static const void *const g_response_vtbl[] = {
    WRT_SLOTS_INSPECTABLE, response_get_content, response_put_content, response_get_headers, response_is_success,
    response_get_reason,   response_put_reason,  response_get_request, response_put_request, response_get_source,
    response_put_source,   response_get_status,  response_put_status,  response_get_version, response_put_version,
    response_ensure_success};
static const void *const g_response_closable_vtbl[] = {WRT_SLOTS_INSPECTABLE, response_close};
static const void *const g_response_string_vtbl[] = {WRT_SLOTS_INSPECTABLE, response_to_string};

static void response_destroy(WRT_OBJECT *object)
{
    RESPONSE *r = (RESPONSE *)object;
    WindowsDeleteString(r->Reason);
    HttpRelease(r->Request);
    HttpRelease(r->Content);
    if (r->Headers)
        HttpRelease(HttpHeadersIface(r->Headers));
    HeapFree(GetProcessHeap(), 0, r);
}

static const WRT_CLASS g_response_class = {L"Windows.Web.Http.HttpResponseMessage",
                                           3,
                                           {&IID_IHttpResponseMessage, &IID_IClosable, &IID_IWrtStringable},
                                           0,
                                           response_destroy};

HRESULT HttpResponseNew(UINT32 status, RESPONSE **out)
{
    *out = nullptr;
    RESPONSE *r = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*r));
    if (!r)
        return E_OUTOFMEMORY;
    const void *vtables[] = {g_response_vtbl, g_response_closable_vtbl, g_response_string_vtbl};
    WrtAgileInit(&r->Object, &g_response_class, vtables);
    InitializeSRWLock(&r->Lock);
    r->Status = status;
    /* HttpVersion.Http11 and HttpResponseMessageSource.None. */
    r->Version = 2;
    HRESULT hr = HttpHeadersNew(HEADERS_RESPONSE, &r->Headers);
    if (FAILED(hr)) {
        WrtAgileRelease((WRT_IFACE *)WrtAgileIface(&r->Object));
        return hr;
    }
    *out = r;
    return S_OK;
}

void HttpResponseFill(RESPONSE *r, const WCHAR *reason, INT32 version, IInspectable *request, IInspectable *content)
{
    HttpString(reason, wcslen(reason), &r->Reason);
    r->Version = version;
    /* HttpResponseMessageSource.Network */
    r->Source = 2;
    r->Request = (IUnknown *)request;
    r->Content = (IUnknown *)content;
}

IInspectable *HttpResponseIface(RESPONSE *r)
{
    return WrtAgileIface(&r->Object);
}

RESPONSE *HttpResponseOf(void *iface)
{
    return iface && ((WRT_IFACE *)iface)->Vtbl == g_response_vtbl ? response_of(iface) : nullptr;
}

HEADERS *HttpResponseHeaders(RESPONSE *r)
{
    return r->Headers;
}

UINT32 HttpResponseStatus(RESPONSE *r)
{
    return r->Status;
}

IInspectable *HttpResponseContent(RESPONSE *r)
{
    IUnknown *content;
    read_slot(&r->Lock, &r->Content, (void **)&content);
    return (IInspectable *)content;
}

static HRESULT STDMETHODCALLTYPE response_activate(void *This, IInspectable **out)
{
    if (!out)
        return E_POINTER;
    RESPONSE *r;
    HRESULT hr = HttpResponseNew(200, &r);
    *out = SUCCEEDED(hr) ? HttpResponseIface(r) : nullptr;
    return hr;
}

static HRESULT STDMETHODCALLTYPE response_create(void *This, INT32 status, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    if (status < 0 || status > 999)
        return E_INVALIDARG;
    RESPONSE *r;
    HRESULT hr = HttpResponseNew((UINT32)status, &r);
    if (SUCCEEDED(hr))
        *out = HttpResponseIface(r);
    return hr;
}

static const void *const g_response_activate_vtbl[] = {WRT_SLOTS_INSPECTABLE, response_activate};
static const void *const g_response_factory_vtbl[] = {WRT_SLOTS_INSPECTABLE, response_create};
static const WRT_CLASS g_response_factory = {
    nullptr, 2, {&IID_IActivationFactory, &IID_IHttpResponseMessageFactory}, 0, factory_destroy};

HRESULT HttpResponseFactory(IActivationFactory **out)
{
    static const void *const vtables[] = {g_response_activate_vtbl, g_response_factory_vtbl};
    return factory_new(&g_response_factory, vtables, out);
}
