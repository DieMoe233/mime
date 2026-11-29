#ifndef MIME_WINDOWS_WEB_HTTP_PRIVATE_H
#define MIME_WINDOWS_WEB_HTTP_PRIVATE_H

#include <winrt/winrt.h>
#include <mime/win32/roapi.h>
#include <mime/win32/wininet.h>

MIME_DEFINE_GUID(IID_IHttpBaseProtocolFilter, 0x71C89B09, 0xE131, 0x4B54, 0xA5, 0x3C, 0xEB, 0x43, 0xFF, 0x37, 0xE9,
                 0xBB);
MIME_DEFINE_GUID(IID_IHttpBaseProtocolFilter2, 0x2EC30013, 0x9427, 0x4900, 0xA0, 0x17, 0xFA, 0x7D, 0xA3, 0xB5, 0xC9,
                 0xAE);
MIME_DEFINE_GUID(IID_IHttpBaseProtocolFilter3, 0xD43F4D4C, 0xBD42, 0x43AE, 0x87, 0x17, 0xAD, 0x2C, 0x8F, 0x4B, 0x29,
                 0x37);
MIME_DEFINE_GUID(IID_IHttpBaseProtocolFilter4, 0x9FE36CCF, 0x2983, 0x4893, 0x94, 0x1F, 0xEB, 0x51, 0x8C, 0xA8, 0xCE,
                 0xF9);
MIME_DEFINE_GUID(IID_IHttpBaseProtocolFilter5, 0x416E4993, 0x31E3, 0x4816, 0xBF, 0x09, 0xE0, 0x18, 0xEE, 0x8D, 0xC1,
                 0xF5);
MIME_DEFINE_GUID(IID_IHttpFilter, 0xA4CB6DD5, 0x0902, 0x439E, 0xBF, 0xD7, 0xE1, 0x25, 0x52, 0xB1, 0x65, 0xCE);
MIME_DEFINE_GUID(IID_IHttpCacheControl, 0xC77E1CB4, 0x3CEA, 0x4EB5, 0xAC, 0x85, 0x04, 0xE1, 0x86, 0xE6, 0x3A, 0xB7);
MIME_DEFINE_GUID(IID_IHttpClient, 0x7FDA1151, 0x3574, 0x4880, 0xA8, 0xBA, 0xE6, 0xB1, 0xE0, 0x06, 0x1F, 0x3D);
MIME_DEFINE_GUID(IID_IHttpClientFactory, 0xC30C4ECA, 0xE3FA, 0x4F99, 0xAF, 0xB4, 0x63, 0xCC, 0x65, 0x00, 0x94, 0x62);
MIME_DEFINE_GUID(IID_IHttpMethod, 0x728D4022, 0x700D, 0x4FE0, 0xAF, 0xA5, 0x40, 0x29, 0x9C, 0x58, 0xDB, 0xFD);
MIME_DEFINE_GUID(IID_IHttpMethodFactory, 0x3C51D10D, 0x36D7, 0x40F8, 0xA8, 0x6D, 0xE7, 0x59, 0xCA, 0xF2, 0xF8, 0x3F);
MIME_DEFINE_GUID(IID_IHttpMethodStatics, 0x64D171F0, 0xD99A, 0x4153, 0x8D, 0xC6, 0xD6, 0x8C, 0xC4, 0xCC, 0xE3, 0x17);
MIME_DEFINE_GUID(IID_IHttpRequestMessage, 0xF5762B3C, 0x74D4, 0x4811, 0xB5, 0xDC, 0x9F, 0x8B, 0x4E, 0x2F, 0x9A, 0xBF);
MIME_DEFINE_GUID(IID_IHttpRequestMessageFactory, 0x5BAC994E, 0x3886, 0x412E, 0xAE, 0xC3, 0x52, 0xEC, 0x7F, 0x25, 0x61,
                 0x6F);
MIME_DEFINE_GUID(IID_IHttpResponseMessage, 0xFEE200FB, 0x8664, 0x44E0, 0x95, 0xD9, 0x42, 0x69, 0x61, 0x99, 0xBF, 0xFC);
MIME_DEFINE_GUID(IID_IHttpResponseMessageFactory, 0x52A8AF99, 0xF095, 0x43DA, 0xB6, 0x0F, 0x7C, 0xFC, 0x2B, 0xC7, 0xEA,
                 0x2F);
MIME_DEFINE_GUID(IID_IHttpContent, 0x6B14A441, 0xFBA7, 0x4BD2, 0xAF, 0x0A, 0x83, 0x9D, 0xE7, 0xC2, 0x95, 0xDA);
MIME_DEFINE_GUID(IID_IHttpContentHeaderCollection, 0x40612A44, 0x47AE, 0x4B7E, 0x91, 0x24, 0x69, 0x62, 0x8B, 0x64, 0xAA,
                 0x18);
MIME_DEFINE_GUID(IID_IHttpRequestHeaderCollection, 0xAF40329B, 0xB544, 0x469B, 0x86, 0xB9, 0xAC, 0x3D, 0x46, 0x6F, 0xEA,
                 0x36);
MIME_DEFINE_GUID(IID_IHttpResponseHeaderCollection, 0x7A990969, 0xFA3F, 0x41ED, 0xAA, 0xC6, 0xBF, 0x95, 0x79, 0x75,
                 0xC1, 0x6B);
MIME_DEFINE_GUID(IID_IHttpContentRangeHeaderValue, 0x04D967D3, 0xA4F6, 0x495C, 0x95, 0x30, 0x85, 0x79, 0xFC, 0xBA, 0x8A,
                 0xA9);
MIME_DEFINE_GUID(IID_IInputStream, 0x905A0FE2, 0xBC53, 0x11DF, 0x8C, 0x49, 0x00, 0x1E, 0x4F, 0xC6, 0x86, 0xDA);
MIME_DEFINE_GUID(IID_IBuffer, 0x905A0FE0, 0xBC53, 0x11DF, 0x8C, 0x49, 0x00, 0x1E, 0x4F, 0xC6, 0x86, 0xDA);
MIME_DEFINE_GUID(IID_IBufferByteAccess, 0x905A0FEF, 0xBC53, 0x11DF, 0x8C, 0x49, 0x00, 0x1E, 0x4F, 0xC6, 0x86, 0xDA);
MIME_DEFINE_GUID(IID_IWrtStringable, 0x96369F54, 0x8EB6, 0x48F0, 0xAB, 0xCE, 0xC1, 0xB2, 0x11, 0xE6, 0x27, 0xC3);
MIME_DEFINE_GUID(IID_IReference_UInt64, 0x6755E376, 0x53BB, 0x568B, 0xA1, 0x1D, 0x17, 0x23, 0x98, 0x68, 0x30, 0x9E);
MIME_DEFINE_GUID(IID_IPropertyValueStatics_, 0x629BDBC8, 0xD932, 0x4FF4, 0x96, 0xB9, 0x8D, 0x96, 0xC5, 0xC1, 0xE8,
                 0x58);
MIME_DEFINE_GUID(IID_IAsyncOperationWithProgress_Response, 0x5D144364, 0x77D7, 0x5ECA, 0x8B, 0x09, 0x93, 0x6A, 0x69,
                 0x44, 0x66, 0x52);
MIME_DEFINE_GUID(IID_IAsyncOperationWithProgress_InputStream_UInt64, 0x455AA601, 0xF13E, 0x5DEE, 0xB9, 0xCB, 0x16, 0xB5,
                 0x31, 0x99, 0x63, 0x27);
MIME_DEFINE_GUID(IID_IAsyncOperationWithProgress_Buffer_UInt64, 0xAD960E7F, 0xD73B, 0x56E4, 0xA5, 0x8C, 0x6E, 0xC7,
                 0x67, 0x8C, 0xFD, 0x88);
MIME_DEFINE_GUID(IID_IAsyncOperationWithProgress_String_UInt64, 0xC8BBCB29, 0x6B64, 0x5CE2, 0xA8, 0x31, 0x03, 0x8F,
                 0x6E, 0x02, 0x19, 0x9E);
MIME_DEFINE_GUID(IID_IAsyncOperationWithProgress_UInt64_UInt64, 0x8F1DB6E3, 0x6556, 0x5516, 0x82, 0x5C, 0x10, 0x21,
                 0xEE, 0x27, 0xCD, 0x0C);
MIME_DEFINE_GUID(IID_IAsyncOperationWithProgress_Buffer_UInt32, 0xD26B2819, 0x897F, 0x5C7D, 0x84, 0xD6, 0x56, 0xD7,
                 0x96, 0x56, 0x14, 0x31);
MIME_DEFINE_GUID(IID_IMap_String_String, 0xF6D1F700, 0x49C2, 0x52AE, 0x81, 0x54, 0x82, 0x6F, 0x99, 0x08, 0x77, 0x3C);
MIME_DEFINE_GUID(IID_IIterable_Pair_String_String, 0xE9BDAAF0, 0xCBF6, 0x5C72, 0xBE, 0x90, 0x29, 0xCB, 0xF3, 0xA1, 0x31,
                 0x9B);
MIME_DEFINE_GUID(IID_IIterator_Pair_String_String, 0x05EB86F1, 0x7140, 0x5517, 0xB8, 0x8D, 0xCB, 0xAE, 0xBE, 0x57, 0xE6,
                 0xB1);
MIME_DEFINE_GUID(IID_IKeyValuePair_String_String, 0x60310303, 0x49C5, 0x52E6, 0xAB, 0xC6, 0xA9, 0xB3, 0x6E, 0xCC, 0xC7,
                 0x16);
MIME_DEFINE_GUID(IID_IAsyncOperationWithProgress_Buffer_HttpProgress, 0x88D9BB75, 0xAFB4, 0x5F32, 0x9D, 0x7E, 0xD3,
                 0xBF, 0x37, 0x85, 0x35, 0x4C);
MIME_DEFINE_GUID(IID_IAsyncOperationWithProgress_InputStream_HttpProgress, 0x0B97C784, 0xDF17, 0x571F, 0x83, 0x37, 0x44,
                 0x7D, 0xFF, 0x06, 0x8A, 0x9C);
MIME_DEFINE_GUID(IID_IAsyncOperationWithProgress_String_HttpProgress, 0x91ECBE45, 0xE889, 0x5518, 0xBD, 0x8D, 0xC5,
                 0xBD, 0xE1, 0x63, 0x10, 0x9B);

#define E_BOUNDS_ ((HRESULT)0x8000000BL)
/* HTTP_E_STATUS_UNEXPECTED, and the base the status codes of 3xx to 5xx are added to. */
#define HTTP_E_STATUS_UNEXPECTED ((HRESULT)0x80190001L)
#define HTTP_E_STATUS_BASE 0x80190000u

#define SLOT(p, i) ((*(void ***)(p))[i])

void HttpRelease(void *p);
void HttpAddRef(void *p);
HRESULT HttpString(const WCHAR *text, SIZE_T length, HSTRING *out);

/* ------------------------------------------------------------------ headers.c */

typedef enum HEADERS_KIND { HEADERS_REQUEST, HEADERS_RESPONSE, HEADERS_CONTENT } HEADERS_KIND;
typedef struct HEADERS HEADERS;

HRESULT HttpHeadersNew(HEADERS_KIND kind, HEADERS **out);
/* the default interface of the collection, which holds its reference. */
IInspectable *HttpHeadersIface(HEADERS *h);
HEADERS *HttpHeadersOf(void *iface);
/* a value added to a name already there joins its values with ", ". */
HRESULT HttpHeadersAppend(HEADERS *h, const WCHAR *name, SIZE_T name_length, const WCHAR *value, SIZE_T value_length);
/* the value of a name, a heap string, nullptr when the name is not there. */
WCHAR *HttpHeadersFind(HEADERS *h, const WCHAR *name);
/* every header as "name: value" lines ending in CRLF, a heap string. */
WCHAR *HttpHeadersText(HEADERS *h);
/* the names of one collection that another does not have yet. */
HRESULT HttpHeadersMerge(HEADERS *to, HEADERS *from);
HRESULT HttpBoxUInt64(UINT64 value, void **out);

/* ------------------------------------------------------------------ message.c */

typedef struct REQUEST REQUEST;
typedef struct RESPONSE RESPONSE;
typedef struct CONTENT CONTENT;

HRESULT HttpMethodFactory(IActivationFactory **out);
HRESULT HttpRequestFactory(IActivationFactory **out);
HRESULT HttpResponseFactory(IActivationFactory **out);
HRESULT HttpMethodNew(const WCHAR *name, void **out);
HRESULT HttpRequestNew(IUnknown *method, IUnknown *uri, REQUEST **out);
IInspectable *HttpRequestIface(REQUEST *r);
/* our request behind an IHttpRequestMessage, nullptr for another. */
REQUEST *HttpRequestOf(void *iface);
/* what a send needs of a request, each referenced or a heap string. */
HRESULT HttpRequestParts(REQUEST *r, HSTRING *method, HSTRING *url, HEADERS **headers, IUnknown **content);
HRESULT HttpResponseNew(UINT32 status, RESPONSE **out);
IInspectable *HttpResponseIface(RESPONSE *r);
RESPONSE *HttpResponseOf(void *iface);
/* the parts a send fills in; the content and the request are taken over. */
void HttpResponseFill(RESPONSE *r, const WCHAR *reason, INT32 version, IInspectable *request, IInspectable *content);
HEADERS *HttpResponseHeaders(RESPONSE *r);
HEADERS *HttpRequestHeaders(REQUEST *r);
/* S_OK for a status of 2xx, else the HTTP_E_STATUS windows fails with. */
HRESULT HttpStatusError(UINT32 status);
UINT32 HttpResponseStatus(RESPONSE *r);
/* the content of a response, referenced, nullptr when there is none. */
IInspectable *HttpResponseContent(RESPONSE *r);

/* ------------------------------------------------------------------ content.c */

typedef struct TRANSFER {
    volatile LONG Refs;
    HINTERNET Connection, Request;
} TRANSFER;

void HttpTransferRelease(TRANSFER *t);
/* the content of a response read from a transfer, which it takes over. */
HRESULT HttpContentNew(TRANSFER *transfer, CONTENT **out);
IInspectable *HttpContentIface(CONTENT *c);
CONTENT *HttpContentOf(void *iface);
HEADERS *HttpContentHeaders(CONTENT *c);
/* the whole content read into memory, once. */
HRESULT HttpContentBuffer(CONTENT *c);
HRESULT HttpContentReadAll(CONTENT *c, BYTE **data, UINT64 *size);
HRESULT HttpContentInputStream(CONTENT *c, void **out);
HRESULT HttpContentBufferObject(CONTENT *c, void **out);
HRESULT HttpContentString(CONTENT *c, HSTRING *out);

/* ------------------------------------------------------------------ filter.c */

typedef struct FILTER FILTER;

HRESULT HttpFilterFactory(IActivationFactory **out);
HRESULT HttpFilterNew(FILTER **out);
IInspectable *HttpFilterIface(FILTER *f);
/* our filter behind an interface of it, nullptr for another. */
FILTER *HttpFilterOf(void *iface);
/* the request sent, the response once its headers are in. */
HRESULT HttpFilterSend(FILTER *f, REQUEST *request, RESPONSE **out);

extern const WRT_ASYNC_TYPE HttpResponseOperation;

/* ------------------------------------------------------------------ client.c */

HRESULT HttpClientFactory(IActivationFactory **out);

#endif
