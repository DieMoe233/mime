/*
 * the content of a response: read from the request handle of its transfer as it is asked for, or kept in memory once
 * something wants all of it. input streams over it read on from where the content is, or from their own place in
 * the memory. every operation is over when it is handed out.
 */
#include "windows_web_http_private.h"
#include <rtl.h>

struct CONTENT {
    WRT_AGILE Object;
    CRITICAL_SECTION Lock;
    TRANSFER *Transfer;
    HEADERS *Headers;
    BYTE *Data;
    SIZE_T Size, Capacity;
    BOOL Buffered;
    HRESULT Error;
};

static const WRT_ASYNC_TYPE g_uint64_op = {
    L"Windows.Foundation.IAsyncOperationWithProgress`2<UInt64, UInt64>", &IID_IAsyncOperationWithProgress_UInt64_UInt64,
    WRT_RESULT_UINT64, TRUE};
static const WRT_ASYNC_TYPE g_buffer_op = {
    L"Windows.Foundation.IAsyncOperationWithProgress`2<Windows.Storage.Streams.IBuffer, UInt64>",
    &IID_IAsyncOperationWithProgress_Buffer_UInt64, WRT_RESULT_OBJECT, TRUE};
static const WRT_ASYNC_TYPE g_stream_op = {
    L"Windows.Foundation.IAsyncOperationWithProgress`2<Windows.Storage.Streams.IInputStream, UInt64>",
    &IID_IAsyncOperationWithProgress_InputStream_UInt64, WRT_RESULT_OBJECT, TRUE};
static const WRT_ASYNC_TYPE g_string_op = {L"Windows.Foundation.IAsyncOperationWithProgress`2<String, UInt64>",
                                           &IID_IAsyncOperationWithProgress_String_UInt64, WRT_RESULT_STRING, TRUE};
static const WRT_ASYNC_TYPE g_read_op = {
    L"Windows.Foundation.IAsyncOperationWithProgress`2<Windows.Storage.Streams.IBuffer, UInt32>",
    &IID_IAsyncOperationWithProgress_Buffer_UInt32, WRT_RESULT_OBJECT, TRUE};

void HttpTransferRelease(TRANSFER *t)
{
    if (!t || InterlockedDecrement(&t->Refs))
        return;
    if (t->Request)
        InternetCloseHandle(t->Request);
    if (t->Connection)
        InternetCloseHandle(t->Connection);
    HeapFree(GetProcessHeap(), 0, t);
}

static CONTENT *content_of(void *iface)
{
    return (CONTENT *)((WRT_IFACE *)iface)->Owner;
}

static HRESULT last_error(void)
{
    DWORD error = GetLastError();
    return error ? HRESULT_FROM_WIN32(error) : E_FAIL;
}

/* up to size bytes from the handle, fewer only at the end. under the lock. */
static HRESULT read_live(CONTENT *c, BYTE *to, DWORD size, DWORD *got)
{
    *got = 0;
    if (!c->Transfer)
        return S_OK;
    while (*got < size) {
        DWORD n = 0;
        if (!InternetReadFile(c->Transfer->Request, to + *got, size - *got, &n))
            return c->Error = last_error();
        if (!n) {
            HttpTransferRelease(c->Transfer);
            c->Transfer = nullptr;
            break;
        }
        *got += n;
    }
    return S_OK;
}

HRESULT HttpContentBuffer(CONTENT *c)
{
    EnterCriticalSection(&c->Lock);
    HRESULT hr = c->Error;
    while (SUCCEEDED(hr) && !c->Buffered) {
        if (c->Capacity - c->Size < 0x10000) {
            SIZE_T capacity = c->Capacity ? c->Capacity * 2 : 0x20000;
            BYTE *grown = c->Data ? HeapReAlloc(GetProcessHeap(), 0, c->Data, capacity)
                                  : HeapAlloc(GetProcessHeap(), 0, capacity);
            if (!grown) {
                hr = E_OUTOFMEMORY;
                break;
            }
            c->Data = grown;
            c->Capacity = capacity;
        }
        DWORD got;
        hr = read_live(c, c->Data + c->Size, 0x10000, &got);
        c->Size += got;
        if (SUCCEEDED(hr) && !c->Transfer)
            c->Buffered = TRUE;
    }
    LeaveCriticalSection(&c->Lock);
    return hr;
}

HRESULT HttpContentReadAll(CONTENT *c, BYTE **data, UINT64 *size)
{
    HRESULT hr = HttpContentBuffer(c);
    *data = c->Data;
    *size = SUCCEEDED(hr) ? c->Size : 0;
    return hr;
}

static HRESULT buffer_bytes(IUnknown *buffer, BYTE **bytes, UINT32 *capacity)
{
    IUnknown *access;
    HRESULT hr = buffer->lpVtbl->QueryInterface(buffer, &IID_IBufferByteAccess, (void **)&access);
    if (FAILED(hr))
        return hr;
    hr = ((HRESULT(STDMETHODCALLTYPE *)(void *, BYTE **))SLOT(access, 3))(access, bytes);
    access->lpVtbl->Release(access);
    if (SUCCEEDED(hr))
        hr = ((HRESULT(STDMETHODCALLTYPE *)(void *, UINT32 *))SLOT(buffer, 6))(buffer, capacity);
    return hr;
}

static HRESULT buffer_set_length(IUnknown *buffer, UINT32 length)
{
    return ((HRESULT(STDMETHODCALLTYPE *)(void *, UINT32))SLOT(buffer, 8))(buffer, length);
}

MIME_DEFINE_GUID(IID_IBufferFactory_, 0x71AF914D, 0xC10F, 0x484B, 0xBC, 0x50, 0x14, 0xBC, 0x62, 0x3B, 0x3A, 0x27);

/* a Windows.Storage.Streams.Buffer of WinTypes holding those bytes. */
static HRESULT new_buffer(const BYTE *data, UINT64 size, IUnknown **out)
{
    static const WCHAR name[] = L"Windows.Storage.Streams.Buffer";
    *out = nullptr;
    if (size > 0xFFFFFFFFu)
        return E_OUTOFMEMORY;
    HSTRING_HEADER header;
    HSTRING class_id;
    void *factory = nullptr;
    HRESULT hr = WindowsCreateStringReference(name, RTL_NUMBER_OF(name) - 1, &header, &class_id);
    if (SUCCEEDED(hr))
        hr = RoGetActivationFactory(class_id, &IID_IBufferFactory_, &factory);
    if (FAILED(hr))
        return hr;
    IUnknown *buffer = nullptr;
    hr = ((HRESULT(STDMETHODCALLTYPE *)(void *, UINT32, IUnknown **))SLOT(factory, 6))(factory, (UINT32)size, &buffer);
    HttpRelease(factory);
    BYTE *bytes;
    UINT32 capacity;
    if (SUCCEEDED(hr))
        hr = buffer_bytes(buffer, &bytes, &capacity);
    if (SUCCEEDED(hr)) {
        if (size)
            memcpy(bytes, data, (SIZE_T)size);
        hr = buffer_set_length(buffer, (UINT32)size);
    }
    if (FAILED(hr)) {
        HttpRelease(buffer);
        return hr;
    }
    *out = buffer;
    return S_OK;
}

HRESULT HttpContentBufferObject(CONTENT *c, void **out)
{
    BYTE *data;
    UINT64 size;
    HRESULT hr = HttpContentReadAll(c, &data, &size);
    return SUCCEEDED(hr) ? new_buffer(data, size, (IUnknown **)out) : hr;
}

/* the text in the charset the content type names, utf-8 when it names none, a byte order mark first. */
HRESULT HttpContentString(CONTENT *c, HSTRING *out)
{
    *out = nullptr;
    BYTE *data;
    UINT64 size;
    HRESULT hr = HttpContentReadAll(c, &data, &size);
    if (FAILED(hr))
        return hr;
    if (size > 0x7FFFFFFF)
        return E_OUTOFMEMORY;
    UINT code_page = CP_UTF8;
    BOOL utf16 = FALSE;
    WCHAR *type = HttpHeadersFind(c->Headers, L"Content-Type");
    if (type) {
        for (WCHAR *p = type; *p; p++)
            if (*p >= L'A' && *p <= L'Z')
                *p = (WCHAR)(*p + 32);
        WCHAR *charset = wcsstr(type, L"charset=");
        if (charset) {
            charset += 8;
            if (*charset == L'"')
                charset++;
            if (!wcsncmp(charset, L"utf-16", 6) || !wcsncmp(charset, L"unicode", 7))
                utf16 = TRUE;
            else if (!wcsncmp(charset, L"iso-8859-1", 10) || !wcsncmp(charset, L"windows-1252", 12) ||
                     !wcsncmp(charset, L"us-ascii", 8))
                code_page = 1252;
        }
        HeapFree(GetProcessHeap(), 0, type);
    }
    if (size >= 3 && data[0] == 0xEF && data[1] == 0xBB && data[2] == 0xBF) {
        data += 3;
        size -= 3;
        code_page = CP_UTF8;
        utf16 = FALSE;
    } else if (size >= 2 && data[0] == 0xFF && data[1] == 0xFE) {
        data += 2;
        size -= 2;
        utf16 = TRUE;
    }
    if (utf16)
        return HttpString((const WCHAR *)data, (SIZE_T)(size / 2), out);
    int length = size ? MultiByteToWideChar(code_page, 0, (const char *)data, (int)size, nullptr, 0) : 0;
    WCHAR *text = HeapAlloc(GetProcessHeap(), 0, ((SIZE_T)length + 1) * sizeof(WCHAR));
    if (!text)
        return E_OUTOFMEMORY;
    if (length)
        MultiByteToWideChar(code_page, 0, (const char *)data, (int)size, text, length);
    hr = HttpString(text, (SIZE_T)length, out);
    HeapFree(GetProcessHeap(), 0, text);
    return hr;
}

/* ------------------------------------------------------------------ input streams */

typedef struct STREAM {
    WRT_AGILE Object;
    CONTENT *Content;
    UINT64 Position;
    BOOL Closed;
} STREAM;

static STREAM *stream_of(void *iface)
{
    return (STREAM *)((WRT_IFACE *)iface)->Owner;
}

/*
 * InputStreamOptions.Partial answers with what one read of the handle gives, the others wait for the count or the
 * end. the buffer handed in is the one filled and given back.
 */
static HRESULT STDMETHODCALLTYPE stream_read(void *This, IUnknown *buffer, UINT32 count, INT32 options, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    if (!buffer)
        return E_INVALIDARG;
    STREAM *s = stream_of(This);
    if (s->Closed)
        return RO_E_CLOSED_;
    BYTE *bytes;
    UINT32 capacity;
    HRESULT hr = buffer_bytes(buffer, &bytes, &capacity);
    if (FAILED(hr))
        return hr;
    if (count > capacity)
        count = capacity;
    CONTENT *c = s->Content;
    DWORD got = 0;
    EnterCriticalSection(&c->Lock);
    if (c->Buffered) {
        UINT64 left = s->Position < c->Size ? c->Size - s->Position : 0;
        got = (DWORD)(left < count ? left : count);
        memcpy(bytes, c->Data + s->Position, got);
    } else if (options & 1) {
        if (c->Transfer && !InternetReadFile(c->Transfer->Request, bytes, count, &got))
            hr = c->Error = last_error();
        if (SUCCEEDED(hr) && !got && c->Transfer) {
            HttpTransferRelease(c->Transfer);
            c->Transfer = nullptr;
        }
    } else {
        hr = read_live(c, bytes, count, &got);
    }
    LeaveCriticalSection(&c->Lock);
    s->Position += got;
    if (SUCCEEDED(hr))
        hr = buffer_set_length(buffer, got);
    if (SUCCEEDED(hr))
        HttpAddRef(buffer);
    return WrtAsyncCompleted(&g_read_op, hr, 0, SUCCEEDED(hr) ? buffer : nullptr, out);
}

static HRESULT STDMETHODCALLTYPE stream_close(void *This)
{
    stream_of(This)->Closed = TRUE;
    return S_OK;
}

static const void *const g_stream_vtbl[] = {WRT_SLOTS_INSPECTABLE, stream_read};
static const void *const g_stream_closable_vtbl[] = {WRT_SLOTS_INSPECTABLE, stream_close};

static void stream_destroy(WRT_OBJECT *object)
{
    STREAM *s = (STREAM *)object;
    HttpRelease(HttpContentIface(s->Content));
    HeapFree(GetProcessHeap(), 0, s);
}

static const WRT_CLASS g_stream_class = {L"Windows.Storage.Streams.IInputStream", 2,
                                         {&IID_IInputStream, &IID_IClosable}, 0, stream_destroy};

HRESULT HttpContentInputStream(CONTENT *c, void **out)
{
    *out = nullptr;
    STREAM *s = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*s));
    if (!s)
        return E_OUTOFMEMORY;
    const void *vtables[] = {g_stream_vtbl, g_stream_closable_vtbl};
    WrtAgileInit(&s->Object, &g_stream_class, vtables);
    s->Content = c;
    HttpAddRef(HttpContentIface(c));
    *out = WrtAgileIface(&s->Object);
    return S_OK;
}

/* ------------------------------------------------------------------ IHttpContent */

static HRESULT STDMETHODCALLTYPE content_get_headers(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    *out = HttpHeadersIface(content_of(This)->Headers);
    HttpAddRef(*out);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE content_buffer_all(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    CONTENT *c = content_of(This);
    HRESULT hr = HttpContentBuffer(c);
    return WrtAsyncCompleted64(&g_uint64_op, hr, SUCCEEDED(hr) ? c->Size : 0, out);
}

static HRESULT STDMETHODCALLTYPE content_read_buffer(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    IUnknown *buffer = nullptr;
    HRESULT hr = HttpContentBufferObject(content_of(This), (void **)&buffer);
    return WrtAsyncCompleted(&g_buffer_op, hr, 0, buffer, out);
}

static HRESULT STDMETHODCALLTYPE content_read_stream(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    IUnknown *stream = nullptr;
    HRESULT hr = HttpContentInputStream(content_of(This), (void **)&stream);
    return WrtAsyncCompleted(&g_stream_op, hr, 0, stream, out);
}

static HRESULT STDMETHODCALLTYPE content_read_string(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    HSTRING text = nullptr;
    HRESULT hr = HttpContentString(content_of(This), &text);
    return WrtAsyncCompletedString(&g_string_op, hr, text, out);
}

/* the length the headers give, or the one of the memory once it is all there. */
static HRESULT STDMETHODCALLTYPE content_try_length(void *This, UINT64 *length, BOOLEAN *succeeded)
{
    if (!length || !succeeded)
        return E_POINTER;
    CONTENT *c = content_of(This);
    *length = 0;
    *succeeded = FALSE;
    EnterCriticalSection(&c->Lock);
    if (c->Buffered) {
        *length = c->Size;
        *succeeded = TRUE;
    }
    LeaveCriticalSection(&c->Lock);
    if (*succeeded)
        return S_OK;
    WCHAR *text = HttpHeadersFind(c->Headers, L"Content-Length");
    if (text) {
        UINT64 value = 0;
        BOOL ok = *text != 0;
        for (WCHAR *p = text; *p && ok; p++) {
            ok = *p >= L'0' && *p <= L'9';
            value = value * 10 + (UINT64)(*p - L'0');
        }
        if (ok) {
            *length = value;
            *succeeded = TRUE;
        }
        HeapFree(GetProcessHeap(), 0, text);
    }
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE content_close(void *This)
{
    CONTENT *c = content_of(This);
    EnterCriticalSection(&c->Lock);
    HttpTransferRelease(c->Transfer);
    c->Transfer = nullptr;
    LeaveCriticalSection(&c->Lock);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE content_to_string(void *This, HSTRING *out)
{
    return HttpContentString(content_of(This), out);
}

static const void *const g_content_vtbl[] = {WRT_SLOTS_INSPECTABLE, content_get_headers, content_buffer_all,
                                             content_read_buffer,   content_read_stream, content_read_string,
                                             content_try_length,    WRT_SLOT_NONE};
static const void *const g_content_closable_vtbl[] = {WRT_SLOTS_INSPECTABLE, content_close};
static const void *const g_content_string_vtbl[] = {WRT_SLOTS_INSPECTABLE, content_to_string};

static void content_destroy(WRT_OBJECT *object)
{
    CONTENT *c = (CONTENT *)object;
    HttpTransferRelease(c->Transfer);
    if (c->Headers)
        HttpRelease(HttpHeadersIface(c->Headers));
    DeleteCriticalSection(&c->Lock);
    HeapFree(GetProcessHeap(), 0, c->Data);
    HeapFree(GetProcessHeap(), 0, c);
}

static const WRT_CLASS g_content_class = {L"Windows.Web.Http.HttpStreamContent",
                                          3,
                                          {&IID_IHttpContent, &IID_IClosable, &IID_IWrtStringable},
                                          0,
                                          content_destroy};

HRESULT HttpContentNew(TRANSFER *transfer, CONTENT **out)
{
    *out = nullptr;
    CONTENT *c = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*c));
    if (!c) {
        HttpTransferRelease(transfer);
        return E_OUTOFMEMORY;
    }
    const void *vtables[] = {g_content_vtbl, g_content_closable_vtbl, g_content_string_vtbl};
    WrtAgileInit(&c->Object, &g_content_class, vtables);
    InitializeCriticalSection(&c->Lock);
    c->Transfer = transfer;
    c->Buffered = !transfer;
    HRESULT hr = HttpHeadersNew(HEADERS_CONTENT, &c->Headers);
    if (FAILED(hr)) {
        WrtAgileRelease((WRT_IFACE *)WrtAgileIface(&c->Object));
        return hr;
    }
    *out = c;
    return S_OK;
}

IInspectable *HttpContentIface(CONTENT *c)
{
    return WrtAgileIface(&c->Object);
}

CONTENT *HttpContentOf(void *iface)
{
    return iface && ((WRT_IFACE *)iface)->Vtbl == g_content_vtbl ? content_of(iface) : nullptr;
}

HEADERS *HttpContentHeaders(CONTENT *c)
{
    return c->Headers;
}
