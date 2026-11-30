#pragma once
// Ring Chief talks to its website through a PRIVATE copy of winhttp.dll.
//
// Why: under Nucleus Co-op, MCC also loads Goldberg's Xbox Live emulator (xlive64.dll, via
// steam_settings/load_dlls). It patches winhttp.dll's functions in memory (Detours) and
// answers every request in the process itself, so ours got a fake "HTTP/1.1 404 OK" with no
// network traffic. A second copy of winhttp.dll under another name has its own, unpatched
// code. If the copy can't be made or loaded we fall back to the normal winhttp.dll.
//
// Include this only from .cpp files, after <winhttp.h>: it redirects the WinHttp* calls in
// that file to the private copy.

#include <windows.h>
#include <winhttp.h>

#include <string>

namespace RingChief::WinHttpPrivate {

#define RC_WINHTTP_FUNCS(X) \
    X(WinHttpCloseHandle) X(WinHttpConnect) X(WinHttpOpen) X(WinHttpOpenRequest) \
    X(WinHttpQueryDataAvailable) X(WinHttpQueryHeaders) X(WinHttpQueryOption) X(WinHttpReadData) \
    X(WinHttpReceiveResponse) X(WinHttpSendRequest) X(WinHttpSetOption) X(WinHttpSetTimeouts) \
    X(WinHttpWebSocketClose) X(WinHttpWebSocketCompleteUpgrade) X(WinHttpWebSocketReceive) \
    X(WinHttpWebSocketSend)

    struct Api {
#define RC_WINHTTP_FIELD(name) decltype(&::name) name = &::name;
        RC_WINHTTP_FUNCS(RC_WINHTTP_FIELD)
#undef RC_WINHTTP_FIELD
        bool is_private = false;   // true when the private copy loaded
        std::wstring path;         // where the private copy lives (or why it isn't used)
    };

    // Loads the private copy once (thread-safe) and returns the function table.
    const Api& Get();

}  // namespace RingChief::WinHttpPrivate

#ifndef RC_WINHTTP_PRIVATE_IMPL
#define WinHttpCloseHandle RingChief::WinHttpPrivate::Get().WinHttpCloseHandle
#define WinHttpConnect RingChief::WinHttpPrivate::Get().WinHttpConnect
#define WinHttpOpen RingChief::WinHttpPrivate::Get().WinHttpOpen
#define WinHttpOpenRequest RingChief::WinHttpPrivate::Get().WinHttpOpenRequest
#define WinHttpQueryDataAvailable RingChief::WinHttpPrivate::Get().WinHttpQueryDataAvailable
#define WinHttpQueryHeaders RingChief::WinHttpPrivate::Get().WinHttpQueryHeaders
#define WinHttpQueryOption RingChief::WinHttpPrivate::Get().WinHttpQueryOption
#define WinHttpReadData RingChief::WinHttpPrivate::Get().WinHttpReadData
#define WinHttpReceiveResponse RingChief::WinHttpPrivate::Get().WinHttpReceiveResponse
#define WinHttpSendRequest RingChief::WinHttpPrivate::Get().WinHttpSendRequest
#define WinHttpSetOption RingChief::WinHttpPrivate::Get().WinHttpSetOption
#define WinHttpSetTimeouts RingChief::WinHttpPrivate::Get().WinHttpSetTimeouts
#define WinHttpWebSocketClose RingChief::WinHttpPrivate::Get().WinHttpWebSocketClose
#define WinHttpWebSocketCompleteUpgrade RingChief::WinHttpPrivate::Get().WinHttpWebSocketCompleteUpgrade
#define WinHttpWebSocketReceive RingChief::WinHttpPrivate::Get().WinHttpWebSocketReceive
#define WinHttpWebSocketSend RingChief::WinHttpPrivate::Get().WinHttpWebSocketSend
#endif
