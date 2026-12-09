#include "game/net/serial/serial_transport.h"
#include "platform/imports.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/win32/strmtrap.h"

namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x008581E0, 140 bytes. Stop a serial port's reader thread: nothing to do
// in state 1 (+0xD0). From state 4 ask it to pause (6) and Sleep(0) until it
// leaves 6; then ask it to quit (8) and Sleep(0) until it reports 1. With a
// handle at +0x80, SetCommMask(h, 2), PurgeComm(h, 0xF), CloseHandle(h) and
// forget it (-1). Answers zero. cdecl, `ret`.
int SerialTransport::Stop(void* port) {
    using SleepFn = void NFS_STDCALL(unsigned);
    using MaskFn = int NFS_STDCALL(void*, unsigned);
    using CloseFn = int NFS_STDCALL(void*);

    volatile int& state = At<volatile int>(port, 0xd0);
    if (state == 1) {
        return 0;
    }
    auto const sleep = ::nfs::platform::CaptureSleepMilliseconds();
    if (state == 4) {
        state = 6;
        do {
            sleep(0);
        } while (state == 6);
    }
    state = 8;
    do {
        sleep(0);
    } while (state != 1);
    if (At<int>(port, 0x80) != -1) {
        Global<MaskFn*>(NFS_IMPORT_AT(SetCommMask))(SerialTransport::From(port).port, 2);
        Global<MaskFn*>(NFS_IMPORT_AT(PurgeComm))(SerialTransport::From(port).port, 0xf);
        ::nfs::platform::CloseHandle(SerialTransport::From(port).port);
        At<int>(port, 0x80) = -1;
    }
    return 0;
}

// 0x00858470, 128 bytes. Peek the next received frame of a serial port:
// -7 when the ring is empty (+0xE4 equal to +0xE0). Sleep(0) while the
// reader holds +0x193C, then copy min(length, `capacity`) bytes of the
// frame at +0xE8 + +0xE4 (payload at +0x10, `rep movs` words then bytes)
// into `out`, store the frame's +0x4 word through `tag` when given, and
// answer the frame's full length. cdecl, `ret`.
int SerialTransport::Peek(void* port, void* out, int capacity, unsigned* tag) {
    using SleepFn = void NFS_STDCALL(unsigned);

    if (At<unsigned>(port, 0xe4) == At<unsigned>(port, 0xe0)) {
        return -7;
    }
    volatile int& busy = At<volatile int>(port, 0x193c);
    if (busy != 0) {
        auto const sleep = ::nfs::platform::CaptureSleepMilliseconds();
        do {
            sleep(0);
        } while (busy != 0);
    }
    unsigned char* const frame =
        SerialTransport::From(port).receive_ring + At<unsigned>(port, 0xe4);
    int length = At<int>(frame, 0);
    if (length >= capacity) {
        length = capacity;
    }
    ::nfs::CopyBlock(out, frame + 0x10, static_cast<unsigned>(length));
    if (tag != nullptr) {
        *tag = At<unsigned>(frame, 4);
    }
    return At<int>(frame, 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008581e0, nfs::net::SerialTransport::Stop);
NFS_DIAGNOSTIC_CODE(0x008581e0, nfs::net::SerialTransport::Stop);
NFS_BIND_CODE(0x00858470, nfs::net::SerialTransport::Peek);
NFS_DIAGNOSTIC_CODE(0x00858470, nfs::net::SerialTransport::Peek);
