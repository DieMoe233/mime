/*
 * the header collections of requests, responses and contents: names compared without case, one entry a name, a value
 * added to a name already there joined to it with ", ". each answers its own typed interface, of which the content
 * length, the content range and the appending of headers are served, and the IMap<String, String> of every header.
 */
#include "windows_web_http_private.h"
#include <rtl.h>

typedef struct ENTRY {
    WCHAR *Name, *Value;
} ENTRY;

struct HEADERS {
    WRT_AGILE Object;
    HEADERS_KIND Kind;
    SRWLOCK Lock;
    ENTRY *Entries;
    UINT32 Count, Capacity;
};

void HttpRelease(void *p)
{
    if (p)
        ((IUnknown *)p)->lpVtbl->Release(p);
}

void HttpAddRef(void *p)
{
    if (p)
        ((IUnknown *)p)->lpVtbl->AddRef(p);
}

HRESULT HttpString(const WCHAR *text, SIZE_T length, HSTRING *out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    return WindowsCreateString(text ? text : L"", (UINT32)length, out);
}

static WCHAR *copy(const WCHAR *text, SIZE_T length)
{
    WCHAR *out = HeapAlloc(GetProcessHeap(), 0, (length + 1) * sizeof(WCHAR));
    if (out) {
        memcpy(out, text, length * sizeof(WCHAR));
        out[length] = 0;
    }
    return out;
}

static HEADERS *headers_of(void *iface)
{
    return (HEADERS *)((WRT_IFACE *)iface)->Owner;
}

static INT32 find(HEADERS *h, const WCHAR *name, SIZE_T length)
{
    for (UINT32 i = 0; i < h->Count; i++)
        if (wcslen(h->Entries[i].Name) == length && !_wcsnicmp(h->Entries[i].Name, name, length))
            return (INT32)i;
    return -1;
}

static BOOL is_token(const WCHAR *name, SIZE_T length)
{
    if (!length)
        return FALSE;
    for (SIZE_T i = 0; i < length; i++) {
        WCHAR c = name[i];
        if (c <= 0x20 || c >= 0x7F || wcschr(L"()<>@,;:\\\"/[]?={}", c))
            return FALSE;
    }
    return TRUE;
}

static HRESULT put_value(HEADERS *h, const WCHAR *name, SIZE_T name_length, const WCHAR *value, SIZE_T value_length,
                         BOOL join, BOOLEAN *replaced)
{
    while (value_length && (*value == L' ' || *value == L'\t')) {
        value++;
        value_length--;
    }
    while (value_length && (value[value_length - 1] == L' ' || value[value_length - 1] == L'\t'))
        value_length--;
    INT32 at = find(h, name, name_length);
    if (replaced)
        *replaced = at >= 0;
    if (at >= 0) {
        ENTRY *e = &h->Entries[at];
        SIZE_T old = join ? wcslen(e->Value) : 0;
        BOOL separate = join && old && value_length;
        WCHAR *joined = HeapAlloc(GetProcessHeap(), 0, (old + 2 + value_length + 1) * sizeof(WCHAR));
        if (!joined)
            return E_OUTOFMEMORY;
        memcpy(joined, e->Value, old * sizeof(WCHAR));
        SIZE_T n = old;
        if (separate) {
            joined[n++] = L',';
            joined[n++] = L' ';
        }
        memcpy(joined + n, value, value_length * sizeof(WCHAR));
        joined[n + value_length] = 0;
        HeapFree(GetProcessHeap(), 0, e->Value);
        e->Value = joined;
        return S_OK;
    }
    if (h->Count == h->Capacity) {
        UINT32 capacity = h->Capacity ? h->Capacity * 2 : 8;
        ENTRY *grown = h->Entries ? HeapReAlloc(GetProcessHeap(), 0, h->Entries, capacity * sizeof(ENTRY))
                                  : HeapAlloc(GetProcessHeap(), 0, capacity * sizeof(ENTRY));
        if (!grown)
            return E_OUTOFMEMORY;
        h->Entries = grown;
        h->Capacity = capacity;
    }
    ENTRY e = {copy(name, name_length), copy(value, value_length)};
    if (!e.Name || !e.Value) {
        HeapFree(GetProcessHeap(), 0, e.Name);
        HeapFree(GetProcessHeap(), 0, e.Value);
        return E_OUTOFMEMORY;
    }
    h->Entries[h->Count++] = e;
    return S_OK;
}

HRESULT HttpHeadersAppend(HEADERS *h, const WCHAR *name, SIZE_T name_length, const WCHAR *value, SIZE_T value_length)
{
    AcquireSRWLockExclusive(&h->Lock);
    HRESULT hr = put_value(h, name, name_length, value, value_length, TRUE, nullptr);
    ReleaseSRWLockExclusive(&h->Lock);
    return hr;
}

WCHAR *HttpHeadersFind(HEADERS *h, const WCHAR *name)
{
    AcquireSRWLockShared(&h->Lock);
    INT32 at = find(h, name, wcslen(name));
    WCHAR *value = at >= 0 ? copy(h->Entries[at].Value, wcslen(h->Entries[at].Value)) : nullptr;
    ReleaseSRWLockShared(&h->Lock);
    return value;
}

WCHAR *HttpHeadersText(HEADERS *h)
{
    AcquireSRWLockShared(&h->Lock);
    SIZE_T size = 1;
    for (UINT32 i = 0; i < h->Count; i++)
        size += wcslen(h->Entries[i].Name) + wcslen(h->Entries[i].Value) + 4;
    WCHAR *text = HeapAlloc(GetProcessHeap(), 0, size * sizeof(WCHAR));
    if (text) {
        WCHAR *p = text;
        for (UINT32 i = 0; i < h->Count; i++) {
            SIZE_T n = wcslen(h->Entries[i].Name);
            memcpy(p, h->Entries[i].Name, n * sizeof(WCHAR));
            p += n;
            *p++ = L':';
            *p++ = L' ';
            n = wcslen(h->Entries[i].Value);
            memcpy(p, h->Entries[i].Value, n * sizeof(WCHAR));
            p += n;
            *p++ = L'\r';
            *p++ = L'\n';
        }
        *p = 0;
    }
    ReleaseSRWLockShared(&h->Lock);
    return text;
}

HRESULT HttpHeadersMerge(HEADERS *to, HEADERS *from)
{
    if (to == from)
        return S_OK;
    HRESULT hr = S_OK;
    AcquireSRWLockShared(&from->Lock);
    AcquireSRWLockExclusive(&to->Lock);
    for (UINT32 i = 0; i < from->Count && SUCCEEDED(hr); i++) {
        ENTRY *e = &from->Entries[i];
        if (find(to, e->Name, wcslen(e->Name)) < 0)
            hr = put_value(to, e->Name, wcslen(e->Name), e->Value, wcslen(e->Value), FALSE, nullptr);
    }
    ReleaseSRWLockExclusive(&to->Lock);
    ReleaseSRWLockShared(&from->Lock);
    return hr;
}

/* ------------------------------------------------------------------ boxed numbers */

/* a value boxed by the PropertyValue class through its Create method of that slot, as windows hands them out. */
static HRESULT box(int slot, const IID *iid, UINT64 bits, BOOL is_double, void **out)
{
    static const WCHAR name[] = L"Windows.Foundation.PropertyValue";
    *out = nullptr;
    HSTRING_HEADER header;
    HSTRING class_id;
    HRESULT hr = WindowsCreateStringReference(name, RTL_NUMBER_OF(name) - 1, &header, &class_id);
    void *statics = nullptr;
    if (SUCCEEDED(hr))
        hr = RoGetActivationFactory(class_id, &IID_IPropertyValueStatics_, &statics);
    if (FAILED(hr))
        return hr;
    IUnknown *boxed = nullptr;
    if (is_double) {
        double value;
        memcpy(&value, &bits, sizeof(value));
        hr = ((HRESULT(STDMETHODCALLTYPE *)(void *, double, IUnknown **))SLOT(statics, slot))(statics, value, &boxed);
    } else if (slot == 11) {
        hr = ((HRESULT(STDMETHODCALLTYPE *)(void *, UINT32, IUnknown **))SLOT(statics, slot))(statics, (UINT32)bits,
                                                                                               &boxed);
    } else {
        hr = ((HRESULT(STDMETHODCALLTYPE *)(void *, UINT64, IUnknown **))SLOT(statics, slot))(statics, bits, &boxed);
    }
    HttpRelease(statics);
    if (FAILED(hr))
        return hr;
    hr = boxed->lpVtbl->QueryInterface(boxed, iid, out);
    boxed->lpVtbl->Release(boxed);
    return hr;
}

HRESULT HttpBoxUInt64(UINT64 value, void **out)
{
    return box(13, &IID_IReference_UInt64, value, FALSE, out);
}

HRESULT HttpBoxUInt32(UINT32 value, void **out)
{
    return box(11, &IID_IReference_UInt32, value, FALSE, out);
}

HRESULT HttpBoxDateTime(INT64 ticks, void **out)
{
    return box(21, &IID_IReference_DateTime, (UINT64)ticks, FALSE, out);
}

HRESULT HttpBoxTimeSpan(INT64 ticks, void **out)
{
    return box(22, &IID_IReference_TimeSpan, (UINT64)ticks, FALSE, out);
}

HRESULT HttpBoxDouble(double value, void **out)
{
    UINT64 bits;
    memcpy(&bits, &value, sizeof(bits));
    return box(15, &IID_IReference_Double, bits, TRUE, out);
}

HRESULT HttpUnbox64(IUnknown *reference, INT64 *out)
{
    return ((HRESULT(STDMETHODCALLTYPE *)(void *, INT64 *))SLOT(reference, 6))(reference, out);
}

HRESULT HttpUnbox32(IUnknown *reference, UINT32 *out)
{
    return ((HRESULT(STDMETHODCALLTYPE *)(void *, UINT32 *))SLOT(reference, 6))(reference, out);
}

static BOOL parse_uint64(const WCHAR *text, SIZE_T length, UINT64 *out)
{
    if (!length)
        return FALSE;
    UINT64 value = 0;
    for (SIZE_T i = 0; i < length; i++) {
        if (text[i] < L'0' || text[i] > L'9' || value > (~0ull - 9) / 10)
            return FALSE;
        value = value * 10 + (UINT64)(text[i] - L'0');
    }
    *out = value;
    return TRUE;
}

/* ------------------------------------------------------------------ content range */

typedef struct RANGE {
    WRT_AGILE Object;
    BOOL HasFirst, HasLast, HasLength;
    UINT64 First, Last, Length;
    HSTRING Unit;
} RANGE;

static RANGE *range_of(void *iface)
{
    return (RANGE *)((WRT_IFACE *)iface)->Owner;
}

static HRESULT boxed_or_null(BOOL has, UINT64 value, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    return has ? HttpBoxUInt64(value, out) : S_OK;
}

static HRESULT STDMETHODCALLTYPE range_get_first(void *This, void **out)
{
    RANGE *r = range_of(This);
    return boxed_or_null(r->HasFirst, r->First, out);
}

static HRESULT STDMETHODCALLTYPE range_get_last(void *This, void **out)
{
    RANGE *r = range_of(This);
    return boxed_or_null(r->HasLast, r->Last, out);
}

static HRESULT STDMETHODCALLTYPE range_get_length(void *This, void **out)
{
    RANGE *r = range_of(This);
    return boxed_or_null(r->HasLength, r->Length, out);
}

static HRESULT STDMETHODCALLTYPE range_get_unit(void *This, HSTRING *out)
{
    if (!out)
        return E_POINTER;
    return WindowsDuplicateString(range_of(This)->Unit, out);
}

static HRESULT STDMETHODCALLTYPE range_put_unit(void *This, HSTRING unit)
{
    RANGE *r = range_of(This);
    HSTRING copy_unit;
    HRESULT hr = WindowsDuplicateString(unit, &copy_unit);
    if (SUCCEEDED(hr)) {
        WindowsDeleteString(r->Unit);
        r->Unit = copy_unit;
    }
    return hr;
}

static HRESULT STDMETHODCALLTYPE range_to_string(void *This, HSTRING *out)
{
    RANGE *r = range_of(This);
    WCHAR text[128];
    UINT32 unit_length;
    const WCHAR *unit = WindowsGetStringRawBuffer(r->Unit, &unit_length);
    int n = _snwprintf(text, RTL_NUMBER_OF(text), L"%.*s ", (int)(unit_length < 32 ? unit_length : 32), unit);
    if (r->HasFirst)
        n += _snwprintf(text + n, RTL_NUMBER_OF(text) - n, L"%I64u-%I64u", r->First, r->Last);
    else
        n += _snwprintf(text + n, RTL_NUMBER_OF(text) - n, L"*");
    if (r->HasLength)
        _snwprintf(text + n, RTL_NUMBER_OF(text) - n, L"/%I64u", r->Length);
    else
        _snwprintf(text + n, RTL_NUMBER_OF(text) - n, L"/*");
    return HttpString(text, wcslen(text), out);
}

static const void *const g_range_vtbl[] = {WRT_SLOTS_INSPECTABLE, range_get_first, range_get_last,
                                           range_get_length,      range_get_unit,  range_put_unit};
static const void *const g_range_string_vtbl[] = {WRT_SLOTS_INSPECTABLE, range_to_string};

static void range_destroy(WRT_OBJECT *object)
{
    RANGE *r = (RANGE *)object;
    WindowsDeleteString(r->Unit);
    HeapFree(GetProcessHeap(), 0, r);
}

static const WRT_CLASS g_range_class = {L"Windows.Web.Http.Headers.HttpContentRangeHeaderValue",
                                        2,
                                        {&IID_IHttpContentRangeHeaderValue, &IID_IWrtStringable},
                                        0,
                                        range_destroy};

/* "unit first-last/length", a "*" for the range or the length when it is not known. */
static HRESULT range_parse(const WCHAR *text, void **out)
{
    *out = nullptr;
    const WCHAR *space = wcschr(text, L' ');
    if (!space)
        return S_OK;
    RANGE *r = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*r));
    if (!r)
        return E_OUTOFMEMORY;
    const void *vtables[] = {g_range_vtbl, g_range_string_vtbl};
    WrtAgileInit(&r->Object, &g_range_class, vtables);
    HRESULT hr = HttpString(text, (SIZE_T)(space - text), &r->Unit);
    const WCHAR *p = space + 1, *slash = wcschr(p, L'/'), *dash = wcschr(p, L'-');
    if (SUCCEEDED(hr) && dash && (!slash || dash < slash)) {
        r->HasFirst = parse_uint64(p, (SIZE_T)(dash - p), &r->First);
        const WCHAR *last_end = slash ? slash : p + wcslen(p);
        r->HasLast = parse_uint64(dash + 1, (SIZE_T)(last_end - dash - 1), &r->Last);
    }
    if (SUCCEEDED(hr) && slash)
        r->HasLength = parse_uint64(slash + 1, wcslen(slash + 1), &r->Length);
    if (FAILED(hr)) {
        WrtAgileRelease((WRT_IFACE *)WrtAgileIface(&r->Object));
        return hr;
    }
    *out = WrtAgileIface(&r->Object);
    return S_OK;
}

/* ------------------------------------------------------------------ typed interfaces */

static HRESULT STDMETHODCALLTYPE headers_append(void *This, HSTRING name, HSTRING value)
{
    UINT32 n, v;
    const WCHAR *name_text = WindowsGetStringRawBuffer(name, &n), *value_text = WindowsGetStringRawBuffer(value, &v);
    if (!is_token(name_text, n))
        return E_INVALIDARG;
    return HttpHeadersAppend(headers_of(This), name_text, n, value_text, v);
}

static HRESULT STDMETHODCALLTYPE headers_try_append(void *This, HSTRING name, HSTRING value, BOOLEAN *out)
{
    if (!out)
        return E_POINTER;
    UINT32 n, v;
    const WCHAR *name_text = WindowsGetStringRawBuffer(name, &n), *value_text = WindowsGetStringRawBuffer(value, &v);
    *out = is_token(name_text, n) && SUCCEEDED(HttpHeadersAppend(headers_of(This), name_text, n, value_text, v));
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE content_get_length(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    WCHAR *text = HttpHeadersFind(headers_of(This), L"Content-Length");
    UINT64 length;
    BOOL known = text && parse_uint64(text, wcslen(text), &length);
    HeapFree(GetProcessHeap(), 0, text);
    return known ? HttpBoxUInt64(length, out) : S_OK;
}

static HRESULT STDMETHODCALLTYPE content_put_length(void *This, IUnknown *value)
{
    HEADERS *h = headers_of(This);
    AcquireSRWLockExclusive(&h->Lock);
    INT32 at = find(h, L"Content-Length", 14);
    if (at >= 0) {
        HeapFree(GetProcessHeap(), 0, h->Entries[at].Name);
        HeapFree(GetProcessHeap(), 0, h->Entries[at].Value);
        h->Entries[at] = h->Entries[--h->Count];
    }
    ReleaseSRWLockExclusive(&h->Lock);
    if (!value)
        return S_OK;
    UINT64 length;
    HRESULT hr = ((HRESULT(STDMETHODCALLTYPE *)(void *, UINT64 *))SLOT(value, 6))(value, &length);
    if (FAILED(hr))
        return hr;
    WCHAR text[24];
    _snwprintf(text, RTL_NUMBER_OF(text), L"%I64u", length);
    return HttpHeadersAppend(h, L"Content-Length", 14, text, wcslen(text));
}

static HRESULT STDMETHODCALLTYPE content_get_range(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    WCHAR *text = HttpHeadersFind(headers_of(This), L"Content-Range");
    HRESULT hr = text ? range_parse(text, out) : S_OK;
    HeapFree(GetProcessHeap(), 0, text);
    return hr;
}

#define NONE WRT_SLOT_NONE
static const void *const g_content_vtbl[] = {WRT_SLOTS_INSPECTABLE,
                                             NONE, NONE, NONE, NONE, /* disposition, encoding, language */
                                             content_get_length, content_put_length,
                                             NONE, NONE, NONE, NONE, /* location, md5 */
                                             content_get_range, NONE, NONE, NONE, /* range, type */
                                             NONE, NONE, NONE, NONE, /* expires, last modified */
                                             headers_append,     headers_try_append};
/* the request collection serves only its Append and TryAppendWithoutValidation, after 27 properties. */
static const void *const g_request_vtbl[] = {WRT_SLOTS_INSPECTABLE,
                                             NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE,
                                             NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE,
                                             NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE,
                                             headers_append, headers_try_append};
static const void *const g_response_vtbl[] = {WRT_SLOTS_INSPECTABLE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE,
                                              NONE, NONE, NONE, NONE, NONE, NONE, headers_append, headers_try_append};
#undef NONE

/* ------------------------------------------------------------------ IMap<String, String> */

static HRESULT STDMETHODCALLTYPE map_lookup(void *This, HSTRING key, HSTRING *out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    HEADERS *h = headers_of(This);
    UINT32 n;
    const WCHAR *name = WindowsGetStringRawBuffer(key, &n);
    AcquireSRWLockShared(&h->Lock);
    INT32 at = find(h, name, n);
    HRESULT hr = at >= 0 ? HttpString(h->Entries[at].Value, wcslen(h->Entries[at].Value), out) : E_BOUNDS_;
    ReleaseSRWLockShared(&h->Lock);
    return hr;
}

static HRESULT STDMETHODCALLTYPE map_get_size(void *This, UINT32 *out)
{
    if (!out)
        return E_POINTER;
    HEADERS *h = headers_of(This);
    AcquireSRWLockShared(&h->Lock);
    *out = h->Count;
    ReleaseSRWLockShared(&h->Lock);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE map_has_key(void *This, HSTRING key, BOOLEAN *out)
{
    if (!out)
        return E_POINTER;
    HEADERS *h = headers_of(This);
    UINT32 n;
    const WCHAR *name = WindowsGetStringRawBuffer(key, &n);
    AcquireSRWLockShared(&h->Lock);
    *out = find(h, name, n) >= 0;
    ReleaseSRWLockShared(&h->Lock);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE map_insert(void *This, HSTRING key, HSTRING value, BOOLEAN *replaced)
{
    if (!replaced)
        return E_POINTER;
    HEADERS *h = headers_of(This);
    UINT32 n, v;
    const WCHAR *name = WindowsGetStringRawBuffer(key, &n), *text = WindowsGetStringRawBuffer(value, &v);
    if (!is_token(name, n))
        return E_INVALIDARG;
    AcquireSRWLockExclusive(&h->Lock);
    HRESULT hr = put_value(h, name, n, text, v, FALSE, replaced);
    ReleaseSRWLockExclusive(&h->Lock);
    return hr;
}

static HRESULT STDMETHODCALLTYPE map_remove(void *This, HSTRING key)
{
    HEADERS *h = headers_of(This);
    UINT32 n;
    const WCHAR *name = WindowsGetStringRawBuffer(key, &n);
    AcquireSRWLockExclusive(&h->Lock);
    INT32 at = find(h, name, n);
    if (at >= 0) {
        HeapFree(GetProcessHeap(), 0, h->Entries[at].Name);
        HeapFree(GetProcessHeap(), 0, h->Entries[at].Value);
        memmove(h->Entries + at, h->Entries + at + 1, (h->Count - (UINT32)at - 1) * sizeof(ENTRY));
        h->Count--;
    }
    ReleaseSRWLockExclusive(&h->Lock);
    return at >= 0 ? S_OK : E_BOUNDS_;
}

static void clear_entries(HEADERS *h)
{
    for (UINT32 i = 0; i < h->Count; i++) {
        HeapFree(GetProcessHeap(), 0, h->Entries[i].Name);
        HeapFree(GetProcessHeap(), 0, h->Entries[i].Value);
    }
    h->Count = 0;
}

static HRESULT STDMETHODCALLTYPE map_clear(void *This)
{
    HEADERS *h = headers_of(This);
    AcquireSRWLockExclusive(&h->Lock);
    clear_entries(h);
    ReleaseSRWLockExclusive(&h->Lock);
    return S_OK;
}

static HRESULT view_new(HEADERS *h, void **out);

static HRESULT STDMETHODCALLTYPE map_get_view(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    return view_new(headers_of(This), out);
}

/* a view too small to split gives no halves, as the collections of windows do. */
static HRESULT STDMETHODCALLTYPE map_split(void *This, void **first, void **second)
{
    if (!first || !second)
        return E_POINTER;
    *first = *second = nullptr;
    return S_OK;
}

static const void *const g_map_vtbl[] = {WRT_SLOTS_INSPECTABLE, map_lookup, map_get_size, map_has_key,
                                         map_get_view,          map_insert, map_remove,   map_clear};
static const void *const g_map_view_vtbl[] = {WRT_SLOTS_INSPECTABLE, map_lookup, map_get_size, map_has_key, map_split};

/* ------------------------------------------------------------------ iteration */

typedef struct PAIR {
    WRT_AGILE Object;
    HSTRING Key, Value;
} PAIR;

static PAIR *pair_of(void *iface)
{
    return (PAIR *)((WRT_IFACE *)iface)->Owner;
}

static HRESULT STDMETHODCALLTYPE pair_get_key(void *This, HSTRING *out)
{
    if (!out)
        return E_POINTER;
    return WindowsDuplicateString(pair_of(This)->Key, out);
}

static HRESULT STDMETHODCALLTYPE pair_get_value(void *This, HSTRING *out)
{
    if (!out)
        return E_POINTER;
    return WindowsDuplicateString(pair_of(This)->Value, out);
}

static const void *const g_pair_vtbl[] = {WRT_SLOTS_INSPECTABLE, pair_get_key, pair_get_value};

static void pair_destroy(WRT_OBJECT *object)
{
    PAIR *p = (PAIR *)object;
    WindowsDeleteString(p->Key);
    WindowsDeleteString(p->Value);
    HeapFree(GetProcessHeap(), 0, p);
}

static const WRT_CLASS g_pair_class = {L"Windows.Foundation.Collections.IKeyValuePair`2<String, String>",
                                       1,
                                       {&IID_IKeyValuePair_String_String},
                                       0,
                                       pair_destroy};

typedef struct ITERATOR {
    WRT_AGILE Object;
    IUnknown **Pairs;
    UINT32 Count, Index;
} ITERATOR;

static ITERATOR *iterator_of(void *iface)
{
    return (ITERATOR *)((WRT_IFACE *)iface)->Owner;
}

static HRESULT STDMETHODCALLTYPE iterator_get_current(void *This, IUnknown **out)
{
    if (!out)
        return E_POINTER;
    ITERATOR *it = iterator_of(This);
    *out = it->Index < it->Count ? it->Pairs[it->Index] : nullptr;
    HttpAddRef(*out);
    return *out ? S_OK : E_BOUNDS_;
}

static HRESULT STDMETHODCALLTYPE iterator_has_current(void *This, BOOLEAN *out)
{
    if (!out)
        return E_POINTER;
    ITERATOR *it = iterator_of(This);
    *out = it->Index < it->Count;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE iterator_move_next(void *This, BOOLEAN *out)
{
    if (!out)
        return E_POINTER;
    ITERATOR *it = iterator_of(This);
    if (it->Index < it->Count)
        it->Index++;
    *out = it->Index < it->Count;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE iterator_get_many(void *This, UINT32 capacity, IUnknown **items, UINT32 *actual)
{
    if (!actual || (capacity && !items))
        return E_POINTER;
    ITERATOR *it = iterator_of(This);
    UINT32 n = 0;
    while (n < capacity && it->Index < it->Count) {
        items[n] = it->Pairs[it->Index++];
        HttpAddRef(items[n++]);
    }
    *actual = n;
    return S_OK;
}

static const void *const g_iterator_vtbl[] = {WRT_SLOTS_INSPECTABLE, iterator_get_current, iterator_has_current,
                                              iterator_move_next, iterator_get_many};

static void iterator_destroy(WRT_OBJECT *object)
{
    ITERATOR *it = (ITERATOR *)object;
    for (UINT32 i = 0; i < it->Count; i++)
        HttpRelease(it->Pairs[i]);
    HeapFree(GetProcessHeap(), 0, it->Pairs);
    HeapFree(GetProcessHeap(), 0, it);
}

static const WRT_CLASS g_iterator_class = {
    L"Windows.Foundation.Collections.IIterator`1<Windows.Foundation.Collections.IKeyValuePair`2<String, String>>",
    1,
    {&IID_IIterator_Pair_String_String},
    0,
    iterator_destroy};

static HRESULT STDMETHODCALLTYPE map_first(void *This, void **out)
{
    if (!out)
        return E_POINTER;
    *out = nullptr;
    HEADERS *h = headers_of(This);
    ITERATOR *it = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*it));
    if (!it)
        return E_OUTOFMEMORY;
    const void *vtables[] = {g_iterator_vtbl};
    WrtAgileInit(&it->Object, &g_iterator_class, vtables);
    HRESULT hr = S_OK;
    AcquireSRWLockShared(&h->Lock);
    it->Pairs = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (h->Count ? h->Count : 1) * sizeof(IUnknown *));
    if (!it->Pairs)
        hr = E_OUTOFMEMORY;
    for (UINT32 i = 0; SUCCEEDED(hr) && i < h->Count; i++) {
        PAIR *p = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*p));
        if (!p) {
            hr = E_OUTOFMEMORY;
            break;
        }
        const void *pair_vtables[] = {g_pair_vtbl};
        WrtAgileInit(&p->Object, &g_pair_class, pair_vtables);
        it->Pairs[it->Count++] = (IUnknown *)WrtAgileIface(&p->Object);
        hr = HttpString(h->Entries[i].Name, wcslen(h->Entries[i].Name), &p->Key);
        if (SUCCEEDED(hr))
            hr = HttpString(h->Entries[i].Value, wcslen(h->Entries[i].Value), &p->Value);
    }
    ReleaseSRWLockShared(&h->Lock);
    if (FAILED(hr)) {
        WrtAgileRelease((WRT_IFACE *)WrtAgileIface(&it->Object));
        return hr;
    }
    *out = WrtAgileIface(&it->Object);
    return S_OK;
}

static const void *const g_iterable_vtbl[] = {WRT_SLOTS_INSPECTABLE, map_first};

static HRESULT STDMETHODCALLTYPE headers_to_string(void *This, HSTRING *out)
{
    WCHAR *text = HttpHeadersText(headers_of(This));
    if (!text)
        return E_OUTOFMEMORY;
    HRESULT hr = HttpString(text, wcslen(text), out);
    HeapFree(GetProcessHeap(), 0, text);
    return hr;
}

static const void *const g_stringable_vtbl[] = {WRT_SLOTS_INSPECTABLE, headers_to_string};

/* ------------------------------------------------------------------ the collections */

static void headers_destroy(WRT_OBJECT *object)
{
    HEADERS *h = (HEADERS *)object;
    clear_entries(h);
    HeapFree(GetProcessHeap(), 0, h->Entries);
    HeapFree(GetProcessHeap(), 0, h);
}

static const WRT_CLASS g_classes[] = {
    {L"Windows.Web.Http.Headers.HttpRequestHeaderCollection",
     4,
     {&IID_IHttpRequestHeaderCollection, &IID_IMap_String_String, &IID_IIterable_Pair_String_String,
      &IID_IWrtStringable},
     0,
     headers_destroy},
    {L"Windows.Web.Http.Headers.HttpResponseHeaderCollection",
     4,
     {&IID_IHttpResponseHeaderCollection, &IID_IMap_String_String, &IID_IIterable_Pair_String_String,
      &IID_IWrtStringable},
     0,
     headers_destroy},
    {L"Windows.Web.Http.Headers.HttpContentHeaderCollection",
     4,
     {&IID_IHttpContentHeaderCollection, &IID_IMap_String_String, &IID_IIterable_Pair_String_String,
      &IID_IWrtStringable},
     0,
     headers_destroy},
};

static const WRT_CLASS g_view_class = {L"Windows.Foundation.Collections.IMapView`2<String, String>",
                                       2,
                                       {&IID_IMapView_String_String, &IID_IIterable_Pair_String_String},
                                       0,
                                       headers_destroy};

/* a copy of the headers as they are now. */
static HRESULT view_new(HEADERS *h, void **out)
{
    *out = nullptr;
    HEADERS *v = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*v));
    if (!v)
        return E_OUTOFMEMORY;
    const void *vtables[] = {g_map_view_vtbl, g_iterable_vtbl};
    WrtAgileInit(&v->Object, &g_view_class, vtables);
    InitializeSRWLock(&v->Lock);
    v->Kind = h->Kind;
    HRESULT hr = S_OK;
    AcquireSRWLockShared(&h->Lock);
    for (UINT32 i = 0; i < h->Count && SUCCEEDED(hr); i++)
        hr = put_value(v, h->Entries[i].Name, wcslen(h->Entries[i].Name), h->Entries[i].Value,
                       wcslen(h->Entries[i].Value), FALSE, nullptr);
    ReleaseSRWLockShared(&h->Lock);
    if (FAILED(hr)) {
        WrtAgileRelease((WRT_IFACE *)WrtAgileIface(&v->Object));
        return hr;
    }
    *out = WrtAgileIface(&v->Object);
    return S_OK;
}

HRESULT HttpHeadersNew(HEADERS_KIND kind, HEADERS **out)
{
    *out = nullptr;
    HEADERS *h = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*h));
    if (!h)
        return E_OUTOFMEMORY;
    const void *typed = kind == HEADERS_REQUEST    ? g_request_vtbl
                        : kind == HEADERS_RESPONSE ? g_response_vtbl
                                                   : g_content_vtbl;
    const void *vtables[] = {typed, g_map_vtbl, g_iterable_vtbl, g_stringable_vtbl};
    WrtAgileInit(&h->Object, &g_classes[kind], vtables);
    InitializeSRWLock(&h->Lock);
    h->Kind = kind;
    *out = h;
    return S_OK;
}

IInspectable *HttpHeadersIface(HEADERS *h)
{
    return WrtAgileIface(&h->Object);
}

HEADERS *HttpHeadersOf(void *iface)
{
    if (!iface)
        return nullptr;
    const void *vtbl = ((WRT_IFACE *)iface)->Vtbl;
    return vtbl == g_request_vtbl || vtbl == g_response_vtbl || vtbl == g_content_vtbl ? headers_of(iface) : nullptr;
}
