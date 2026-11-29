#ifndef NDRGEN_WEBDIAGPS_H
#define NDRGEN_WEBDIAGPS_H

#include <mime/win32/rpcndr.h>
#include <mime/win32/rpcproxy.h>

#define NDRGEN_UNUSED __attribute__((unused))

typedef struct IHttpDiagnosticProviderStatics IHttpDiagnosticProviderStatics;
typedef struct HttpDiagnosticProviderRequestSentEventHandler HttpDiagnosticProviderRequestSentEventHandler;
typedef struct HttpDiagnosticProviderResponseReceivedEventHandler HttpDiagnosticProviderResponseReceivedEventHandler;
typedef struct HttpDiagnosticProviderRequestResponseCompletedEventHandler HttpDiagnosticProviderRequestResponseCompletedEventHandler;



#ifdef _WIN64
_Static_assert(sizeof(HRESULT) == 4, "size of HRESULT");
#else
_Static_assert(sizeof(HRESULT) == 4, "size of HRESULT");
#endif

/* ------------------------------------------------------------------ proxy file webdiagps */

static const IID IID_IHttpDiagnosticProviderStatics NDRGEN_UNUSED = {0x5b824ec1, 0x6a6c, 0x47cc, {0xaf, 0xec, 0x1e, 0x86, 0xbc, 0x26, 0x05, 0x3b}};
typedef struct IHttpDiagnosticProviderStaticsVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IHttpDiagnosticProviderStatics *This, const GUID *riid, void **object);
    ULONG (STDMETHODCALLTYPE *AddRef)(IHttpDiagnosticProviderStatics *This);
    ULONG (STDMETHODCALLTYPE *Release)(IHttpDiagnosticProviderStatics *This);
    HRESULT (STDMETHODCALLTYPE *GetIids)(IHttpDiagnosticProviderStatics *This);
    HRESULT (STDMETHODCALLTYPE *GetRuntimeClassName)(IHttpDiagnosticProviderStatics *This);
    HRESULT (STDMETHODCALLTYPE *GetTrustLevel)(IHttpDiagnosticProviderStatics *This);
    HRESULT (STDMETHODCALLTYPE *CreateFromProcessDiagnosticInfo)(IHttpDiagnosticProviderStatics *This, IProcessDiagnosticInfo *processDiagnosticInfo, IHttpDiagnosticProvider **value);
} IHttpDiagnosticProviderStaticsVtbl;
struct IHttpDiagnosticProviderStatics {
    const IHttpDiagnosticProviderStaticsVtbl *lpVtbl;
};

static const IID IID_HttpDiagnosticProviderRequestSentEventHandler NDRGEN_UNUSED = {0xf8e10321, 0x47bd, 0x526a, {0xa9, 0xb2, 0x3b, 0xf1, 0x2f, 0x72, 0x5f, 0x8b}};
typedef struct HttpDiagnosticProviderRequestSentEventHandlerVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(HttpDiagnosticProviderRequestSentEventHandler *This, const GUID *riid, void **object);
    ULONG (STDMETHODCALLTYPE *AddRef)(HttpDiagnosticProviderRequestSentEventHandler *This);
    ULONG (STDMETHODCALLTYPE *Release)(HttpDiagnosticProviderRequestSentEventHandler *This);
    HRESULT (STDMETHODCALLTYPE *Invoke)(HttpDiagnosticProviderRequestSentEventHandler *This, IHttpDiagnosticProvider *sender, IHttpDiagnosticProviderRequestSentEventArgs *args);
} HttpDiagnosticProviderRequestSentEventHandlerVtbl;
struct HttpDiagnosticProviderRequestSentEventHandler {
    const HttpDiagnosticProviderRequestSentEventHandlerVtbl *lpVtbl;
};

static const IID IID_HttpDiagnosticProviderResponseReceivedEventHandler NDRGEN_UNUSED = {0x2eef1846, 0x8176, 0x52af, {0x8d, 0x2b, 0xe0, 0xc9, 0x32, 0x51, 0x2e, 0x9f}};
typedef struct HttpDiagnosticProviderResponseReceivedEventHandlerVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(HttpDiagnosticProviderResponseReceivedEventHandler *This, const GUID *riid, void **object);
    ULONG (STDMETHODCALLTYPE *AddRef)(HttpDiagnosticProviderResponseReceivedEventHandler *This);
    ULONG (STDMETHODCALLTYPE *Release)(HttpDiagnosticProviderResponseReceivedEventHandler *This);
    HRESULT (STDMETHODCALLTYPE *Invoke)(HttpDiagnosticProviderResponseReceivedEventHandler *This, IHttpDiagnosticProvider *sender, IHttpDiagnosticProviderResponseReceivedEventArgs *args);
} HttpDiagnosticProviderResponseReceivedEventHandlerVtbl;
struct HttpDiagnosticProviderResponseReceivedEventHandler {
    const HttpDiagnosticProviderResponseReceivedEventHandlerVtbl *lpVtbl;
};

static const IID IID_HttpDiagnosticProviderRequestResponseCompletedEventHandler NDRGEN_UNUSED = {0x2281ad23, 0x9c8d, 0x5d82, {0x9b, 0x20, 0xbc, 0xf1, 0x57, 0xb0, 0x4f, 0xd9}};
typedef struct HttpDiagnosticProviderRequestResponseCompletedEventHandlerVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(HttpDiagnosticProviderRequestResponseCompletedEventHandler *This, const GUID *riid, void **object);
    ULONG (STDMETHODCALLTYPE *AddRef)(HttpDiagnosticProviderRequestResponseCompletedEventHandler *This);
    ULONG (STDMETHODCALLTYPE *Release)(HttpDiagnosticProviderRequestResponseCompletedEventHandler *This);
    HRESULT (STDMETHODCALLTYPE *Invoke)(HttpDiagnosticProviderRequestResponseCompletedEventHandler *This, IHttpDiagnosticProvider *sender, IHttpDiagnosticProviderRequestResponseCompletedEventArgs *args);
} HttpDiagnosticProviderRequestResponseCompletedEventHandlerVtbl;
struct HttpDiagnosticProviderRequestResponseCompletedEventHandler {
    const HttpDiagnosticProviderRequestResponseCompletedEventHandlerVtbl *lpVtbl;
};


static const unsigned char webdiagps_TypeFormat[] = {
#ifdef _WIN64
    0x00, 0x00, /* 0: pad */
    0x2f, 0x5a, 0x4b, 0xb0, 0x30, 0xe8, 0x0e, 0x30, 0xe6, 0x4e, 0xa0, 0xab, /* 2: interface pointer IProcessDiagnosticInfo */
    0x5b, 0x5f, 0x52, 0x31, 0xb4, 0x34,
    0x11, 0x14, 0x02, 0x00, /* 20: pointer */
    0x2f, 0x5a, 0x01, 0x15, 0x81, 0xbd, 0x56, 0xa0, 0x39, 0x4d, 0xb1, 0x74, /* 24: interface pointer IHttpDiagnosticProvider */
    0x83, 0x3b, 0x7b, 0x03, 0xb0, 0x2c,
    0x2f, 0x5a, 0xd0, 0x96, 0x51, 0x3f, 0x1f, 0x4c, 0xbe, 0x4e, 0xa5, 0x7a, /* 42: interface pointer IHttpDiagnosticProviderRequestSentEventArgs */
    0x06, 0x93, 0x07, 0x71, 0xc5, 0x0d,
    0x2f, 0x5a, 0x6c, 0x56, 0xa2, 0xa0, 0x5f, 0xab, 0x66, 0x4d, 0xbb, 0x2d, /* 60: interface pointer IHttpDiagnosticProviderResponseReceivedEventArgs */
    0x08, 0x4c, 0xf4, 0x16, 0x35, 0xd0,
    0x2f, 0x5a, 0xee, 0x98, 0x5f, 0x73, 0xf6, 0x94, 0x32, 0x45, 0xb2, 0x6e, /* 78: interface pointer IHttpDiagnosticProviderRequestResponseCompletedEventArgs */
    0x61, 0xe1, 0xb1, 0xe4, 0xef, 0xd4,
#else
    0x00, 0x00, /* 0: pad */
    0x2f, 0x5a, 0x4b, 0xb0, 0x30, 0xe8, 0x0e, 0x30, 0xe6, 0x4e, 0xa0, 0xab, /* 2: interface pointer IProcessDiagnosticInfo */
    0x5b, 0x5f, 0x52, 0x31, 0xb4, 0x34,
    0x11, 0x14, 0x02, 0x00, /* 20: pointer */
    0x2f, 0x5a, 0x01, 0x15, 0x81, 0xbd, 0x56, 0xa0, 0x39, 0x4d, 0xb1, 0x74, /* 24: interface pointer IHttpDiagnosticProvider */
    0x83, 0x3b, 0x7b, 0x03, 0xb0, 0x2c,
    0x2f, 0x5a, 0xd0, 0x96, 0x51, 0x3f, 0x1f, 0x4c, 0xbe, 0x4e, 0xa5, 0x7a, /* 42: interface pointer IHttpDiagnosticProviderRequestSentEventArgs */
    0x06, 0x93, 0x07, 0x71, 0xc5, 0x0d,
    0x2f, 0x5a, 0x6c, 0x56, 0xa2, 0xa0, 0x5f, 0xab, 0x66, 0x4d, 0xbb, 0x2d, /* 60: interface pointer IHttpDiagnosticProviderResponseReceivedEventArgs */
    0x08, 0x4c, 0xf4, 0x16, 0x35, 0xd0,
    0x2f, 0x5a, 0xee, 0x98, 0x5f, 0x73, 0xf6, 0x94, 0x32, 0x45, 0xb2, 0x6e, /* 78: interface pointer IHttpDiagnosticProviderRequestResponseCompletedEventArgs */
    0x61, 0xe1, 0xb1, 0xe4, 0xef, 0xd4,
#endif
};

static const unsigned char webdiagps_ProcFormat[] = {
#ifdef _WIN64
    0x00, 0x00, /* 0: pad */
    0x33, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x06, 0x00, 0x20, 0x00, 0x00, 0x00, /* 2: webdiagps.CreateFromProcessDiagnosticInfo */
    0x07, 0x00, 0x47, 0x03, 0x0a, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x0b, 0x00, 0x08, 0x00, 0x02, 0x00, 0x13, 0x20, 0x10, 0x00,
    0x14, 0x00, 0x70, 0x00, 0x18, 0x00, 0x08, 0x5c,
    0x33, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x20, 0x00, 0x00, 0x00, /* 46: webdiagps.Invoke */
    0x07, 0x00, 0x46, 0x03, 0x0a, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x0b, 0x00, 0x08, 0x00, 0x18, 0x00, 0x0b, 0x00, 0x10, 0x00,
    0x2a, 0x00, 0x70, 0x00, 0x18, 0x00, 0x08, 0x5c,
    0x33, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x20, 0x00, 0x00, 0x00, /* 90: webdiagps.Invoke */
    0x07, 0x00, 0x46, 0x03, 0x0a, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x0b, 0x00, 0x08, 0x00, 0x18, 0x00, 0x0b, 0x00, 0x10, 0x00,
    0x3c, 0x00, 0x70, 0x00, 0x18, 0x00, 0x08, 0x5c,
    0x33, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x20, 0x00, 0x00, 0x00, /* 134: webdiagps.Invoke */
    0x07, 0x00, 0x46, 0x03, 0x0a, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x0b, 0x00, 0x08, 0x00, 0x18, 0x00, 0x0b, 0x00, 0x10, 0x00,
    0x4e, 0x00, 0x70, 0x00, 0x18, 0x00, 0x08, 0x5c,
#else
    0x00, 0x00, /* 0: pad */
    0x33, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x06, 0x00, 0x10, 0x00, 0x00, 0x00, /* 2: webdiagps.CreateFromProcessDiagnosticInfo */
    0x07, 0x00, 0x47, 0x03, 0x08, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0b, 0x00, 0x04, 0x00, 0x02, 0x00, 0x13, 0x20, 0x08, 0x00, 0x14, 0x00,
    0x70, 0x00, 0x0c, 0x00, 0x08, 0x5c,
    0x33, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x10, 0x00, 0x00, 0x00, /* 44: webdiagps.Invoke */
    0x07, 0x00, 0x46, 0x03, 0x08, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0b, 0x00, 0x04, 0x00, 0x18, 0x00, 0x0b, 0x00, 0x08, 0x00, 0x2a, 0x00,
    0x70, 0x00, 0x0c, 0x00, 0x08, 0x5c,
    0x33, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x10, 0x00, 0x00, 0x00, /* 86: webdiagps.Invoke */
    0x07, 0x00, 0x46, 0x03, 0x08, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0b, 0x00, 0x04, 0x00, 0x18, 0x00, 0x0b, 0x00, 0x08, 0x00, 0x3c, 0x00,
    0x70, 0x00, 0x0c, 0x00, 0x08, 0x5c,
    0x33, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x10, 0x00, 0x00, 0x00, /* 128: webdiagps.Invoke */
    0x07, 0x00, 0x46, 0x03, 0x08, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0b, 0x00, 0x04, 0x00, 0x18, 0x00, 0x0b, 0x00, 0x08, 0x00, 0x4e, 0x00,
    0x70, 0x00, 0x0c, 0x00, 0x08, 0x5c,
#endif
};

#ifdef _WIN64
#else
#endif

static MIDL_STUB_DESC webdiagps_StubDesc = {
    .pfnAllocate = (void *(__RPC_API *)(size_t))CoTaskMemAlloc,
    .pfnFree = CoTaskMemFree,
    .pFormatTypes = webdiagps_TypeFormat,
    .fCheckBounds = 1,
    .Version = 0x60001,
    .MIDLVersion = 0x8000253,
    .mFlags = 1,
};

static const unsigned short IHttpDiagnosticProviderStatics_FormatStringOffsetTable[] = {
#ifdef _WIN64
    0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 2
#else
    0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 2
#endif
};

static const MIDL_STUBLESS_PROXY_INFO IHttpDiagnosticProviderStatics_ProxyInfo = { &webdiagps_StubDesc, webdiagps_ProcFormat, IHttpDiagnosticProviderStatics_FormatStringOffsetTable, 0, 0, 0 };
static const MIDL_SERVER_INFO IHttpDiagnosticProviderStatics_ServerInfo = { &webdiagps_StubDesc, 0, webdiagps_ProcFormat, IHttpDiagnosticProviderStatics_FormatStringOffsetTable, 0, 0, 0, 0 };

static struct { const MIDL_STUBLESS_PROXY_INFO *pStublessProxyInfo; const IID *piid; const void *Vtbl[7]; }
    IHttpDiagnosticProviderStatics_ProxyVtbl = { &IHttpDiagnosticProviderStatics_ProxyInfo, &IID_IHttpDiagnosticProviderStatics,
        { (const void *)IUnknown_QueryInterface_Proxy,
          (const void *)IUnknown_AddRef_Proxy,
          (const void *)IUnknown_Release_Proxy,
          (const void *)0,
          (const void *)0,
          (const void *)0,
          (const void *)(LONG_PTR)-1 } };

static const PRPC_STUB_FUNCTION IHttpDiagnosticProviderStatics_StubTable[] = {
    NdrStubForwardingFunction,
    NdrStubForwardingFunction,
    NdrStubForwardingFunction,
    (PRPC_STUB_FUNCTION)(void *)NdrStubCall2 };
static CInterfaceStubVtbl IHttpDiagnosticProviderStatics_StubVtbl = {
    { &IID_IHttpDiagnosticProviderStatics, &IHttpDiagnosticProviderStatics_ServerInfo, 7, &IHttpDiagnosticProviderStatics_StubTable[-3] },
    { CStdStubBuffer_DELEGATING_METHODS },
};

static const unsigned short HttpDiagnosticProviderRequestSentEventHandler_FormatStringOffsetTable[] = {
#ifdef _WIN64
    0xFFFF, 0xFFFF, 0xFFFF, 46
#else
    0xFFFF, 0xFFFF, 0xFFFF, 44
#endif
};

static const MIDL_STUBLESS_PROXY_INFO HttpDiagnosticProviderRequestSentEventHandler_ProxyInfo = { &webdiagps_StubDesc, webdiagps_ProcFormat, HttpDiagnosticProviderRequestSentEventHandler_FormatStringOffsetTable, 0, 0, 0 };
static const MIDL_SERVER_INFO HttpDiagnosticProviderRequestSentEventHandler_ServerInfo = { &webdiagps_StubDesc, 0, webdiagps_ProcFormat, HttpDiagnosticProviderRequestSentEventHandler_FormatStringOffsetTable, 0, 0, 0, 0 };

static struct { const MIDL_STUBLESS_PROXY_INFO *pStublessProxyInfo; const IID *piid; const void *Vtbl[4]; }
    HttpDiagnosticProviderRequestSentEventHandler_ProxyVtbl = { &HttpDiagnosticProviderRequestSentEventHandler_ProxyInfo, &IID_HttpDiagnosticProviderRequestSentEventHandler,
        { (const void *)IUnknown_QueryInterface_Proxy,
          (const void *)IUnknown_AddRef_Proxy,
          (const void *)IUnknown_Release_Proxy,
          (const void *)(LONG_PTR)-1 } };

static const PRPC_STUB_FUNCTION HttpDiagnosticProviderRequestSentEventHandler_StubTable[] = {
    (PRPC_STUB_FUNCTION)(void *)NdrStubCall2 };
static CInterfaceStubVtbl HttpDiagnosticProviderRequestSentEventHandler_StubVtbl = {
    { &IID_HttpDiagnosticProviderRequestSentEventHandler, &HttpDiagnosticProviderRequestSentEventHandler_ServerInfo, 4, &HttpDiagnosticProviderRequestSentEventHandler_StubTable[-3] },
    { CStdStubBuffer_METHODS },
};

static const unsigned short HttpDiagnosticProviderResponseReceivedEventHandler_FormatStringOffsetTable[] = {
#ifdef _WIN64
    0xFFFF, 0xFFFF, 0xFFFF, 90
#else
    0xFFFF, 0xFFFF, 0xFFFF, 86
#endif
};

static const MIDL_STUBLESS_PROXY_INFO HttpDiagnosticProviderResponseReceivedEventHandler_ProxyInfo = { &webdiagps_StubDesc, webdiagps_ProcFormat, HttpDiagnosticProviderResponseReceivedEventHandler_FormatStringOffsetTable, 0, 0, 0 };
static const MIDL_SERVER_INFO HttpDiagnosticProviderResponseReceivedEventHandler_ServerInfo = { &webdiagps_StubDesc, 0, webdiagps_ProcFormat, HttpDiagnosticProviderResponseReceivedEventHandler_FormatStringOffsetTable, 0, 0, 0, 0 };

static struct { const MIDL_STUBLESS_PROXY_INFO *pStublessProxyInfo; const IID *piid; const void *Vtbl[4]; }
    HttpDiagnosticProviderResponseReceivedEventHandler_ProxyVtbl = { &HttpDiagnosticProviderResponseReceivedEventHandler_ProxyInfo, &IID_HttpDiagnosticProviderResponseReceivedEventHandler,
        { (const void *)IUnknown_QueryInterface_Proxy,
          (const void *)IUnknown_AddRef_Proxy,
          (const void *)IUnknown_Release_Proxy,
          (const void *)(LONG_PTR)-1 } };

static const PRPC_STUB_FUNCTION HttpDiagnosticProviderResponseReceivedEventHandler_StubTable[] = {
    (PRPC_STUB_FUNCTION)(void *)NdrStubCall2 };
static CInterfaceStubVtbl HttpDiagnosticProviderResponseReceivedEventHandler_StubVtbl = {
    { &IID_HttpDiagnosticProviderResponseReceivedEventHandler, &HttpDiagnosticProviderResponseReceivedEventHandler_ServerInfo, 4, &HttpDiagnosticProviderResponseReceivedEventHandler_StubTable[-3] },
    { CStdStubBuffer_METHODS },
};

static const unsigned short HttpDiagnosticProviderRequestResponseCompletedEventHandler_FormatStringOffsetTable[] = {
#ifdef _WIN64
    0xFFFF, 0xFFFF, 0xFFFF, 134
#else
    0xFFFF, 0xFFFF, 0xFFFF, 128
#endif
};

static const MIDL_STUBLESS_PROXY_INFO HttpDiagnosticProviderRequestResponseCompletedEventHandler_ProxyInfo = { &webdiagps_StubDesc, webdiagps_ProcFormat, HttpDiagnosticProviderRequestResponseCompletedEventHandler_FormatStringOffsetTable, 0, 0, 0 };
static const MIDL_SERVER_INFO HttpDiagnosticProviderRequestResponseCompletedEventHandler_ServerInfo = { &webdiagps_StubDesc, 0, webdiagps_ProcFormat, HttpDiagnosticProviderRequestResponseCompletedEventHandler_FormatStringOffsetTable, 0, 0, 0, 0 };

static struct { const MIDL_STUBLESS_PROXY_INFO *pStublessProxyInfo; const IID *piid; const void *Vtbl[4]; }
    HttpDiagnosticProviderRequestResponseCompletedEventHandler_ProxyVtbl = { &HttpDiagnosticProviderRequestResponseCompletedEventHandler_ProxyInfo, &IID_HttpDiagnosticProviderRequestResponseCompletedEventHandler,
        { (const void *)IUnknown_QueryInterface_Proxy,
          (const void *)IUnknown_AddRef_Proxy,
          (const void *)IUnknown_Release_Proxy,
          (const void *)(LONG_PTR)-1 } };

static const PRPC_STUB_FUNCTION HttpDiagnosticProviderRequestResponseCompletedEventHandler_StubTable[] = {
    (PRPC_STUB_FUNCTION)(void *)NdrStubCall2 };
static CInterfaceStubVtbl HttpDiagnosticProviderRequestResponseCompletedEventHandler_StubVtbl = {
    { &IID_HttpDiagnosticProviderRequestResponseCompletedEventHandler, &HttpDiagnosticProviderRequestResponseCompletedEventHandler_ServerInfo, 4, &HttpDiagnosticProviderRequestResponseCompletedEventHandler_StubTable[-3] },
    { CStdStubBuffer_METHODS },
};

static const CInterfaceProxyVtbl *webdiagps_ProxyVtblList[] = {
    (const CInterfaceProxyVtbl *)&IHttpDiagnosticProviderStatics_ProxyVtbl, (const CInterfaceProxyVtbl *)&HttpDiagnosticProviderRequestSentEventHandler_ProxyVtbl, (const CInterfaceProxyVtbl *)&HttpDiagnosticProviderResponseReceivedEventHandler_ProxyVtbl, (const CInterfaceProxyVtbl *)&HttpDiagnosticProviderRequestResponseCompletedEventHandler_ProxyVtbl, 0 };
static const CInterfaceStubVtbl *webdiagps_StubVtblList[] = {
    &IHttpDiagnosticProviderStatics_StubVtbl, &HttpDiagnosticProviderRequestSentEventHandler_StubVtbl, &HttpDiagnosticProviderResponseReceivedEventHandler_StubVtbl, &HttpDiagnosticProviderRequestResponseCompletedEventHandler_StubVtbl, 0 };
static const char *webdiagps_InterfaceNamesList[] = { "IHttpDiagnosticProviderStatics", "HttpDiagnosticProviderRequestSentEventHandler", "HttpDiagnosticProviderResponseReceivedEventHandler", "HttpDiagnosticProviderRequestResponseCompletedEventHandler", 0 };
static const IID *webdiagps_BaseIIDList[] = { &IID_IInspectable, 0, 0, 0, 0 };
static const IID *webdiagps_IidList[] = { &IID_IHttpDiagnosticProviderStatics, &IID_HttpDiagnosticProviderRequestSentEventHandler, &IID_HttpDiagnosticProviderResponseReceivedEventHandler, &IID_HttpDiagnosticProviderRequestResponseCompletedEventHandler };
static int WINAPI webdiagps_IID_Lookup(const IID *iid, int *index)
{
    for (int i = 0; i < 4; i++)
        if (IsEqualGUID(iid, webdiagps_IidList[i])) {
            *index = i;
            return 1;
        }
    return 0;
}
static ProxyFileInfo webdiagps_ProxyFileInfo = {
    (const PCInterfaceProxyVtblList *)webdiagps_ProxyVtblList,
    (const PCInterfaceStubVtblList *)webdiagps_StubVtblList,
    webdiagps_InterfaceNamesList,
    (const IID **)webdiagps_BaseIIDList,
    webdiagps_IID_Lookup,
    4, 2, 0, 0, 0, 0 };
static const ProxyFileInfo *webdiagps_ProxyFileList[] = { &webdiagps_ProxyFileInfo, 0 };
static const CLSID webdiagps_ProxyClsid NDRGEN_UNUSED = {0xea92b647, 0xf9c1, 0x48ed, {0xa0, 0xff, 0x43, 0x3e, 0x54, 0xff, 0x0d, 0x73}};
static CStdPSFactoryBuffer webdiagps_PSFactory;
CSTDSTUBBUFFERRELEASE(&webdiagps_PSFactory)
CSTDSTUBBUFFER2RELEASE(&webdiagps_PSFactory)
static NDRGEN_UNUSED HRESULT webdiagps_DllGetClassObject(REFCLSID clsid, REFIID iid, void **object)
{
    return NdrDllGetClassObject(clsid, iid, object, webdiagps_ProxyFileList, &webdiagps_ProxyClsid, &webdiagps_PSFactory);
}
static NDRGEN_UNUSED HRESULT webdiagps_DllCanUnloadNow(void)
{
    return NdrDllCanUnloadNow(&webdiagps_PSFactory);
}
static NDRGEN_UNUSED HRESULT webdiagps_DllRegisterProxy(HMODULE module)
{
    return NdrDllRegisterProxy(module, webdiagps_ProxyFileList, &webdiagps_ProxyClsid);
}
static NDRGEN_UNUSED HRESULT webdiagps_DllUnregisterProxy(HMODULE module)
{
    return NdrDllUnregisterProxy(module, webdiagps_ProxyFileList, &webdiagps_ProxyClsid);
}

#endif
