#include "game/net/serial/tapi_session.h"
#include "platform/imports.h"
#include "game/net/serial/tapi_api.h"
#include "game/net/serial/serial_transport.h"
#include "platform/window.h"
#include "platform/clock.h"
#include "core/hook.h"
namespace nfs::net {
namespace { template<class T> T& At(void* p,unsigned n){ return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+n); } template<class T> T& Global(unsigned n){ return *reinterpret_cast<T*>(n); } }
// 0x0084D980, 166 bytes. Thread body of the TAPI line (started by
// 0x0084DFED): make a message queue (PeekMessageA), initialize TAPI into
// +0x88 (lineInitialize through the thunk 0x008620FE, callback 0x0084D590,
// device count to +0x84) and, with devices present, mark +0x94 = 2 and pump
// messages until GetMessageA answers zero. Marks +0x94 = 1 and answers zero.
// cdecl, `ret` (the original ends with a bare `ret`).
int TapiSession::Run(void* line) {
    using PeekFn = int NFS_STDCALL(void*, void*, unsigned, unsigned,
                                   unsigned);
    using ModuleFn = void* NFS_STDCALL(const char*);
    using InitializeFn = int NFS_STDCALL(void*, void*, void*, const char*,
                                         void*);
    using GetFn = int NFS_STDCALL(void*, void*, unsigned, unsigned);
    using MessageFn = int NFS_STDCALL(void*);

    unsigned message[7];
    ::nfs::platform::window::PeekMessage(message, nullptr, 0, 0, 0);
    unsigned char* const self = static_cast<unsigned char*>(line);
    TapiApi::Initialize(
        &TapiSession::From(self).application, Global<ModuleFn*>(NFS_IMPORT_AT(GetModuleHandleA))(nullptr),
        &TapiSession::LineEvent, nullptr, &TapiSession::From(self).device_count);
    if (TapiSession::From(self).device_count != 0) {
        auto const get = ::nfs::platform::window::CaptureGetMessage();
        TapiSession::From(self).state = 2;
        if (get(message, nullptr, 0, 0) != 0) {
            auto const translate = ::nfs::platform::window::CaptureTranslateMessage();
            auto const dispatch = ::nfs::platform::window::CaptureDispatchMessage();
            do {
                translate(message);
                dispatch(message);
            } while (get(message, nullptr, 0, 0) != 0);
        }
    }
    TapiSession::From(self).state = 1;
    return 0;
}

// 0x0084DA30, 112 bytes. Shut the TAPI line down: release +0x7C
// (0x00857B80), lineShutdown the app at +0x88 (thunk 0x00862104), mark +0x94
// = 9 and post WM_QUIT (0x12) to the thread at +0x19C, then Sleep(0) until
// the thread moves +0x94 off 9; free the line from the process heap.
// Answers HeapFree's result. cdecl, `ret`.
int TapiSession::Destroy(void* line) {
    using ReleaseFn = void(void*);
    using ShutdownFn = int NFS_STDCALL(void*);
    using PostFn = int NFS_STDCALL(unsigned, unsigned, unsigned, unsigned);
    using SleepFn = void NFS_STDCALL(unsigned);
    using HeapFn = void* NFS_STDCALL();
    using FreeFn = int NFS_STDCALL(void*, unsigned, void*);

    SerialTransport::Destroy(TapiSession::From(line).transport);
    TapiApi::Shutdown(TapiSession::From(line).application);
    volatile int& state = TapiSession::From(line).state;
    state = 9;
    ::nfs::platform::window::PostThreadMessage(TapiSession::From(line).thread_id, 0x12, 0, 0);
    if (state == 9) {
        auto const sleep = ::nfs::platform::CaptureSleepMilliseconds();
        do {
            sleep(0);
        } while (state == 9);
    }
    return Global<FreeFn*>(NFS_IMPORT_AT(HeapFree))(Global<HeapFn*>(NFS_IMPORT_AT(GetProcessHeap))(), 0,
                                        line);
}

} // namespace nfs::net
NFS_BIND_CODE(0x0084d980, nfs::net::TapiSession::Run);
NFS_DIAGNOSTIC_CODE(0x0084d980, nfs::net::TapiSession::Run);
NFS_BIND_CODE(0x0084da30, nfs::net::TapiSession::Destroy);
NFS_DIAGNOSTIC_CODE(0x0084da30, nfs::net::TapiSession::Destroy);
