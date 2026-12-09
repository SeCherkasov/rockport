#include "game/time/clock.h"
#include "platform/imports.h"
#include "game/net/serial/tapi_api.h"
#include "game/net/serial/tapi_session.h"
#include "game/net/serial/serial_transport.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// CreateTapiWorker, EA library unit 26.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The originals reach the Windows imports the way every body in the image
// does, through the slot of the import table: `call DWORD PTR ds:0x890140`.
// Reading the slot rather than naming the function keeps the address the
// original refers to and leaves the loader's own patching alone.
template <class Fn>
Fn* Import(unsigned slot) {
    return *reinterpret_cast<Fn**>(slot);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0084DF40 -- builds the worker that owns the 'TAPI' link and starts its
// thread.
//
// cdecl, `ret` with no operand, three stack arguments, and the answer is the
// worker or null. Its one caller 0x0083E650 reads it.
//
// The object is 0x1A0 bytes of process heap, cleared, and the first fourteen
// words are filled with the addresses of the worker's own entry points --
// a table MSVC built by hand rather than a vtable, which is why the first slot
// is the address of this very function.
//
// The five bytes at +0x4C are the tag: the word at 0x008C705C and the byte
// after it, read as the original reads them rather than as a string, because
// the original copies exactly five bytes and no terminator search.
//
// The two allocations show MSVC's habit of pushing an argument before the call
// that produces another: `push 0x1A0; push 0; call GetProcessHeap` leaves two
// words on the stack, and the `push eax` that follows completes the three of
// HeapAlloc. The release at the tail is the same shape around HeapFree.
//
// After CreateThread the body spins on +0x94 with Sleep(0) until the thread
// writes it. One means the thread failed to start, and the worker is released
// and null answered; anything else falls through to the tail, which opens the
// link with 0x00858540 and marks +0x94 with two.
void* TapiSession::Create(unsigned datagram, unsigned receiveCount, unsigned sendCount) {
    using HeapOfFn = void* NFS_STDCALL();
    using AllocateFn = void* NFS_STDCALL(void*, unsigned, unsigned);
    using ReleaseFn = int NFS_STDCALL(void*, unsigned, void*);
    using ThreadFn = void* NFS_STDCALL(void*, unsigned, void*, void*, unsigned,
                                       void*);
    using CloseFn = int NFS_STDCALL(void*);
    using SleepFn = void NFS_STDCALL(unsigned);

    void* worker = Import<AllocateFn>(NFS_IMPORT_AT(HeapAlloc))(
        Import<HeapOfFn>(NFS_IMPORT_AT(GetProcessHeap))(), 0u, 0x1a0u);
    if (worker == nullptr) {
        return nullptr;
    }

    {
        void* cursor = worker;
        unsigned words = 0x68u;
        __asm__ volatile("rep stosl"
                         : "+D"(cursor), "+c"(words)
                         : "a"(0u)
                         : "memory");
    }

    At<unsigned>(worker, 0x00) = reinterpret_cast<unsigned>(&TapiSession::Create);
    At<unsigned>(worker, 0x04) = reinterpret_cast<unsigned>(&TapiSession::Destroy);
    At<unsigned>(worker, 0x08) = reinterpret_cast<unsigned>(&TapiSession::ListDevices);
    At<unsigned>(worker, 0x0c) = reinterpret_cast<unsigned>(&TapiSession::UnusedOperation);
    At<unsigned>(worker, 0x10) = reinterpret_cast<unsigned>(&TapiSession::Listen);
    At<unsigned>(worker, 0x14) = reinterpret_cast<unsigned>(&TapiSession::StopTransport);
    At<unsigned>(worker, 0x18) = reinterpret_cast<unsigned>(&TapiSession::Dial);
    At<unsigned>(worker, 0x1c) = reinterpret_cast<unsigned>(&TapiSession::Disconnect);
    At<unsigned>(worker, 0x20) = reinterpret_cast<unsigned>(&TapiSession::UnusedInfo);
    At<unsigned>(worker, 0x24) = reinterpret_cast<unsigned>(&TapiSession::State);
    At<unsigned>(worker, 0x28) = reinterpret_cast<unsigned>(&::nfs::time::TickCount);
    At<unsigned>(worker, 0x2c) = reinterpret_cast<unsigned>(&TapiSession::ForwardPacket);
    At<unsigned>(worker, 0x30) = reinterpret_cast<unsigned>(&TapiSession::Peek);
    At<unsigned>(worker, 0x34) = reinterpret_cast<unsigned>(&TapiSession::Receive);

    At<unsigned>(worker, 0x4c) = Global<unsigned>(NFS_AT(rdata_008C705C));
    At<unsigned char>(worker, 0x50) = Global<unsigned char>(NFS_AT(rdata_008C705C, 0x4));

    TapiSession::From(worker).state = 0;
    void* thread = Import<ThreadFn>(NFS_IMPORT_AT(CreateThread))(nullptr, 0u,
        reinterpret_cast<void*>(&TapiSession::Run), worker, 0u,
        static_cast<unsigned char*>(worker) + 0x19c);
    Import<CloseFn>(NFS_IMPORT_AT(CloseHandle))(thread);

    while (TapiSession::From(worker).state == 0) {
        Import<SleepFn>(NFS_IMPORT_AT(Sleep))(0u);
    }

    if (TapiSession::From(worker).state == 1) {
        Import<ReleaseFn>(NFS_IMPORT_AT(HeapFree))(Import<HeapOfFn>(NFS_IMPORT_AT(GetProcessHeap))(), 0u,
                                       worker);
        return nullptr;
    }

    TapiSession::From(worker).transport = static_cast<SerialTransport*>(
        SerialTransport::Create(datagram, receiveCount, sendCount));
    TapiSession::From(worker).line = 0xffffffffu;
    TapiSession::From(worker).call = 0xffffffffu;
    TapiSession::From(worker).state = 2;
    return worker;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084df40, nfs::net::TapiSession::Create);
NFS_DIAGNOSTIC_CODE(0x0084df40, nfs::net::TapiSession::Create);
