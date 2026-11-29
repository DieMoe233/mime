/*
 * HttpClient: requests sent through its filter, the default request headers added to each. with our own filter the
 * client reads the whole content before the operation is over unless only the headers are asked for, as
 * HttpCompletionOption says; another filter's operation is handed back as it is.
 */
#include "windows_web_http_private.h"
#include <rtl.h>

typedef struct CLIENT {
    WRT_AGILE Object;
    IUnknown *Filter;
    HEADERS *Defaults;
} CLIENT;

static const WRT_ASYNC_TYPE g_buffer_op = {
    L"Windows.Foundation.IAsyncOperationWithProgress`2<Windows.Storage.Streams.IBuffer, Windows.Web.Http.HttpProgress>",
    &IID_IAsyncOperationWithProgress_Buffer_HttpProgress, WRT_RESULT_OBJECT, TRUE};
static const WRT_ASYNC_TYPE g_stream_op = {L"Windows.Foundation.IAsyncOperationWithProgress`2<Windows.Storage.Streams."
                                           L"IInputStream, Windows.Web.Http.HttpProgress>",
                                           &IID_IAsyncOperationWithProgress_InputStream_HttpProgress, WRT_RESULT_OBJECT,
                                           TRUE};
static const WRT_ASYNC_TYPE g_string_op = {
    L"Windows.Foundation.IAsyncOperationWithProgress`2<String, Windows.Web.Http.HttpProgress>",
    &IID_IAsyncOperationWithProgress_String_HttpProgress, WRT_RESULT_STRING, TRUE};

/* HttpCompletionOption */
enum { CONTENT_READ, HEADERS_READ };

static CLIENT *client_of(void *iface)
{
    return (CLIENT *)((WRT_IFACE *)iface)->Owner;
}

/* the response of a request through our filter, its content in memory unless only the headers are wanted. */
static HRESULT send(CLIENT *c, REQUEST *request, INT32 option, RESPONSE **out)
{
    *out = nullptr;
    FILTER *f = HttpFilterOf(c->Filter);
    if (!f)
        return E_NOTIMPL;
    HRESULT hr = HttpHeadersMerge(HttpRequestHeaders(request), c->Defaults);
    if (SUCCEEDED(hr))
        hr = HttpFilterSend(f, request, out);
    if (SUCCEEDED(hr) && option == CONTENT_READ) {
        IInspectable *content = HttpResponseContent(*out);
        CONTENT *ours = HttpContentOf(content);
        if (ours)
            hr = HttpContentBuffer(ours);
        HttpRelease(content);
        if (FAILED(hr)) {
            HttpRelease(HttpResponseIface(*out));
            *out = nullptr;
        }
    }
    return hr;
}

static HRESULT send_request(CLIENT *c, IUnknown *message, INT32 option, void **out)
{
    REQUEST *request = HttpRequestOf(message);
    if (!request)
        return E_INVALIDARG;
    if (!HttpFilterOf(c->Filter)) {
        HRESULT hr = HttpHeadersMerge(HttpRequestHeaders(request), c->Defaults);
        if (FAILED(hr))
            return hr;
        return ((HRESULT(STDMETHODCALLTYPE *)(void *, IUnknown *, void **))SLOT(c->Filter, 6))(c->Filter, message,
                                                                                               out);
    }
    RESPONSE *response = nullptr;
    HRESULT hr = send(c, request, option, &response);
    return WrtAsyncCompleted(&HttpResponseOperation, hr, 0,
                             response ? (IUnknown *)HttpResponseIface(response) : nullptr, out);
}

/* a request of that method for the uri, with a content when one is given, sent. */
static HRESULT send_new(CLIENT *c, const WCHAR *method_name, IUnknown *uri, IUnknown *body, INT32 option,
                        RESPONSE **out)
{
    *out = nullptr;
    if (!uri)
        return E_INVALIDARG;
    IUnknown *method;
    HRESULT hr = HttpMethodNew(method_name, (void **)&method);
    if (FAILED(hr))
        return hr;
    REQUEST *request;
    hr = HttpRequestNew(method, uri, &request);
    HttpRelease(method);
    if (FAILED(hr))
        return hr;
    if (body)
        hr = ((HRESULT(STDMETHODCALLTYPE *)(void *, IUnknown *))SLOT(HttpRequestIface(request), 7))(
            HttpRequestIface(request), body);
    if (SUCCEEDED(hr))
        hr = send(c, request, option, out);
    HttpRelease(HttpRequestIface(request));
    return hr;
}

static HRESULT complete_response(HRESULT hr, RESPONSE *response, void **out)
{
    return WrtAsyncCompleted(&HttpResponseOperation, hr, 0,
                             response ? (IUnknown *)HttpResponseIface(response) : nullptr, out);
}

/* the content of a successful response, referenced; a response of another status fails. */
static HRESULT success_content(RESPONSE *response, CONTENT **out)
{
    *out = nullptr;
    HRESULT hr = HttpStatusError(HttpResponseStatus(response));
    if (FAILED(hr))
        return hr;
    IInspectable *content = HttpResponseContent(response);
    *out = HttpContentOf(content);
    if (!*out) {
        HttpRelease(content);
        return E_UNEXPECTED;
    }
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE client_delete(void *This, IUnknown *uri, void **out)
{
    if (!out)
        return E_POINTER;
    RESPONSE *response;
    HRESULT hr = send_new(client_of(This), L"DELETE", uri, nullptr, CONTENT_READ, &response);
    return complete_response(hr, response, out);
}

static HRESULT STDMETHODCALLTYPE client_get(void *This, IUnknown *uri, void **out)
{
    if (!out)
        return E_POINTER;
    RESPONSE *response;
    HRESULT hr = send_new(client_of(This), L"GET", uri, nullptr, CONTENT_READ, &response);
    return complete_response(hr, response, out);
}

static HRESULT STDMETHODCALLTYPE client_get_with_option(void *This, IUnknown *uri, INT32 option, void **out)
{
    if (!out)
        return E_POINTER;
    RESPONSE *response;
    HRESULT hr = send_new(client_of(This), L"GET", uri, nullptr, option, &response);
    return complete_response(hr, response, out);
}

static HRESULT STDMETHODCALLTYPE client_get_buffer(void *This, IUnknown *uri, void **out)
{
    if (!out)
        return E_POINTER;
    RESPONSE *response;
    CONTENT *content = nullptr;
    IUnknown *buffer = nullptr;
    HRESULT hr = send_new(client_of(This), L"GET", uri, nullptr, CONTENT_READ, &response);
    if (SUCCEEDED(hr)) {
        hr = success_content(response, &content);
        if (SUCCEEDED(hr))
            hr = HttpContentBufferObject(content, (void **)&buffer);
        if (content)
            HttpRelease(HttpContentIface(content));
        HttpRelease(HttpResponseIface(response));
    }
    return WrtAsyncCompleted(&g_buffer_op, hr, 0, buffer, out);
}

static HRESULT STDMETHODCALLTYPE client_get_stream(void *This, IUnknown *uri, void **out)
{
    if (!out)
        return E_POINTER;
    RESPONSE *response;
    CONTENT *content = nullptr;
    IUnknown *stream = nullptr;
    HRESULT hr = send_new(client_of(This), L"GET", uri, nullptr, HEADERS_READ, &response);
    if (SUCCEEDED(hr)) {
        hr = success_content(response, &content);
        if (SUCCEEDED(hr))
            hr = HttpContentInputStream(content, (void **)&stream);
        if (content)
            HttpRelease(HttpContentIface(content));
        HttpRelease(HttpResponseIface(response));
    }
    return WrtAsyncCompleted(&g_stream_op, hr, 0, stream, out);
}

static HRESULT STDMETHODCALLTYPE client_get_string(void *This, IUnknown *uri, void **out)
{
    if (!out)
        return E_POINTER;
    RESPONSE *response;
    CONTENT *content = nullptr;
    HSTRING text = nullptr;
    HRESULT hr = send_new(client_of(This), L"GET", uri, nullptr, CONTENT_READ, &response);
    if (SUCCEEDED(hr)) {
        hr = success_content(response, &content);
        if (SUCCEEDED(hr))
            hr = HttpContentString(content, &text);
        if (content)
            HttpRelease(HttpContentIface(content));
        HttpRelease(HttpResponseIface(response));
    }
    return WrtAsyncCompletedString(&g_string_op, hr, text, out);
}

static HRESULT STDMETHODCALLTYPE client_post(void *This, IUnknown *uri, IUnknown *body, void **out)
{
    if (!out)
        return E_POINTER;
    RESPONSE *response;
    HRESULT hr = send_new(client_of(This), L"POST", uri, body, CONTENT_READ, &response);
    return complete_response(hr, response, out);
}

static HRESULT STDMETHODCALLTYPE client_put(void *This, IUnknown *uri, IUnknown *body, void **out)
{
    if (!out)
        return E_POINTER;
    RESPONSE *response;
    HRESULT hr = send_new(client_of(This), L"PUT", uri, body, CONTENT_READ, &response);
    return complete_response(hr, response, out);
}

static HRESULT STDMETHODCALLTYPE client_send(void *This, IUnknown *message, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    return send_request(client_of(This), message, CONTENT_READ, out);
}

static HRESULT STDMETHODCALLTYPE client_send_with_option(void *This, IUnknown *message, INT32 option, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    if (option != CONTENT_READ && option != HEADERS_READ)
        return E_INVALIDARG;
    return send_request(client_of(This), message, option, out);
}

static HRESULT STDMETHODCALLTYPE client_get_defaults(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    *out = HttpHeadersIface(client_of(This)->Defaults);
    HttpAddRef(*out);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE client_close(void *This)
{
    IUnknown *filter = client_of(This)->Filter, *closable = nullptr;
    if (SUCCEEDED(filter->lpVtbl->QueryInterface(filter, &IID_IClosable, (void **)&closable))) {
        ((HRESULT(STDMETHODCALLTYPE *)(void *))SLOT(closable, 6))(closable);
        closable->lpVtbl->Release(closable);
    }
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE client_to_string(void *This, HSTRING *out)
{
    return HttpString(L"Windows.Web.Http.HttpClient", 27, out);
}

static const void *const g_client_vtbl[] = {
    WRT_SLOTS_INSPECTABLE, client_delete, client_get,  client_get_with_option, client_get_buffer,
    client_get_stream,     client_get_string, client_post, client_put,       client_send,
    client_send_with_option, client_get_defaults};
static const void *const g_closable_vtbl[] = {WRT_SLOTS_INSPECTABLE, client_close};
static const void *const g_string_vtbl[] = {WRT_SLOTS_INSPECTABLE, client_to_string};

static void client_destroy(WRT_OBJECT *object)
{
    CLIENT *c = (CLIENT *)object;
    HttpRelease(c->Filter);
    if (c->Defaults)
        HttpRelease(HttpHeadersIface(c->Defaults));
    HeapFree(GetProcessHeap(), 0, c);
}

static const WRT_CLASS g_client_class = {L"Windows.Web.Http.HttpClient",
                                         3,
                                         {&IID_IHttpClient, &IID_IClosable, &IID_IWrtStringable},
                                         0,
                                         client_destroy};

/* a client over the IHttpFilter of that filter, which it references. */
static HRESULT client_new(IUnknown *filter, void **out)
{
    *out = nullptr;
    IUnknown *http_filter;
    HRESULT hr = filter->lpVtbl->QueryInterface(filter, &IID_IHttpFilter, (void **)&http_filter);
    if (FAILED(hr))
        return hr;
    CLIENT *c = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*c));
    if (!c) {
        http_filter->lpVtbl->Release(http_filter);
        return E_OUTOFMEMORY;
    }
    const void *vtables[] = {g_client_vtbl, g_closable_vtbl, g_string_vtbl};
    WrtAgileInit(&c->Object, &g_client_class, vtables);
    c->Filter = http_filter;
    hr = HttpHeadersNew(HEADERS_REQUEST, &c->Defaults);
    if (FAILED(hr)) {
        WrtAgileRelease((WRT_IFACE *)WrtAgileIface(&c->Object));
        return hr;
    }
    *out = WrtAgileIface(&c->Object);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE client_activate(void *This, IInspectable **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    FILTER *f;
    HRESULT hr = HttpFilterNew(&f);
    if (FAILED(hr))
        return hr;
    IInspectable *filter = HttpFilterIface(f);
    hr = client_new((IUnknown *)filter, (void **)out);
    HttpRelease(filter);
    return hr;
}

static HRESULT STDMETHODCALLTYPE client_create(void *This, IUnknown *filter, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    if (!filter)
        return E_INVALIDARG;
    return client_new(filter, out);
}

static const void *const g_activate_vtbl[] = {WRT_SLOTS_INSPECTABLE, client_activate};
static const void *const g_factory_vtbl[] = {WRT_SLOTS_INSPECTABLE, client_create};

static void factory_destroy(WRT_OBJECT *object)
{
    HeapFree(GetProcessHeap(), 0, object);
}

static const WRT_CLASS g_client_factory = {nullptr, 2, {&IID_IActivationFactory, &IID_IHttpClientFactory}, 0,
                                           factory_destroy};

HRESULT HttpClientFactory(IActivationFactory **out)
{
    WRT_AGILE *f = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*f));
    if (!f)
        return E_OUTOFMEMORY;
    const void *vtables[] = {g_activate_vtbl, g_factory_vtbl};
    WrtAgileInit(f, &g_client_factory, vtables);
    *out = (IActivationFactory *)WrtAgileIface(f);
    return S_OK;
}
