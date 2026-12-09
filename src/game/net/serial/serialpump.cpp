#include "game/net/serial/tapi_api.h"
#include "platform/imports.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/serial/tapi_session.h"
#include "game/net/serial/serial_transport.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "platform/files.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// The pump of the serial transport ("SERIAL", 0x00858540 starts it): the
// frame reader 0x00857050 (net/serialframes.cpp), the ring writer
// 0x008575B0 and the hand-over 0x008572D0 (audio/recordrewrite.cpp, where
// they were first taken) all belong to the same object, whose state word
// sits at +0xD0 and whose lock is the critical section at +0x1924.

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

// 0x00857050 takes the transport in ebx and one stack word (the message);
// 0x008572D0 the record in eax (zero here) and the transport in ebx. Neither
// answer is read here.
// Kernel imports, read from their slots: WaitForSingleObject 0x008902D0,
// Sleep 0x008900DC, WaitForMultipleObjects 0x00890130, GetTickCount
// 0x008900A4, Enter/LeaveCriticalSection 0x008901B8/0x008901BC, WriteFile
// 0x00890228.
using Wait857810Fn = unsigned NFS_STDCALL(void* handle, unsigned ms);
using Sleep857810Fn = void NFS_STDCALL(unsigned ms);
using WaitAny857810Fn = unsigned NFS_STDCALL(unsigned count,
                                             void* const* handles,
                                             int all, unsigned ms);
using Tick857810Fn = unsigned NFS_STDCALL();
using Lock857810Fn = void NFS_STDCALL(void* section);
using Write857810Fn = int NFS_STDCALL(void* file, const void* data,
                                      unsigned bytes, unsigned* written,
                                      void* overlapped);
// 0x008575B0: the transport in eax, regparm, nothing else.
using Advance857810Fn = void NFS_REGPARM3(void* transport);
// 0x00857410, 0x008574F0, 0x00857560: the transport in ecx, bare `ret`.
using Step857810Fn = int NFS_THISCALL (void* transport);
// 0x00857490, 0x00857680, 0x00857720: the message in eax and the transport
// in ecx, bare `ret`; none reads edx before writing it.
using Handle857810Fn = void NFS_REGPARM3(void* message, unsigned unused_edx,
                                         void* transport);
// 0x007D6CB0, the frame check: the cookie in ecx.
// The callback at +0x1944: cdecl, two words.
using Notify857810Fn = void(void* transport, unsigned value);

// 0x00857810, 876 bytes. The pump loop of the transport `self`, until its
// state (+0xD0) is 9; leaves it 1 and answers 0. Cdecl, bare `ret`. The
// message it reads frames into is the 0x810-byte local at E-0x814 (word 0
// the status, +0x8 the kind, +0xC the payload word), below the /GS cookie.
//
// States 8 (reset to 1), 0, 1 and 5 only sleep 50 ms. State 7 flushes the
// pending half of the double buffer at +0x910 (0x800 bytes each, +0x1918
// the half, +0x1914 the length) with WriteFile to +0x80 once the write
// event +0xBC is signalled, then sleeps 25 ms. Any other state waits up to
// 100 ms on the read event +0xA8 (and the write event while a write is
// pending) unless already signalled, reads a frame, and under the lock:
// hands the ring over, times out a connect (state 4, 45000 ms) into 6,
// advances the ring, keeps the link alive after 1000 ms (0x008574F0 in state
// 2, 0x00857560 in state 4 with the ring drained), dispatches the frame
// (states 4 and 2), or accepts it (state 3, kind 1, a nonzero payload).
// Out of the lock, a pending notification (+0x1940) goes to +0x1944.
int SerialTransport::Run(void* self) {
    const unsigned cookie = runtime::StackCookie::Capture();
    alignas(4) unsigned char message[0x810];

    while (SerialTransport::From(self).state != 9) {
        const int state = SerialTransport::From(self).state;
        if (state == 8) {
            // 0x0085784B.
            SerialTransport::From(self).state = 1;
        } else if (state == 1 || state == 0 || state == 7 || state == 5) {
            // 0x00857AE6..0x00857B77.
            if (state == 7 && SerialTransport::From(self).pending_bytes > 0) {
                void* const lock = static_cast<unsigned char*>(self) + 0x1924;
                ::nfs::platform::EnterCriticalSection(lock);
                if (SerialTransport::From(self).pending_bytes != 0 &&
                    ::nfs::platform::WaitForObject(
                        At<void*>(self, 0xbc), 0u) != 0x102u) {
                    ::nfs::platform::files::Write(
                        SerialTransport::From(self).port,
                        static_cast<unsigned char*>(self) + 0x910 +
                            (SerialTransport::From(self).write_half << 11),
                        At<unsigned>(self, 0x1914),
                        reinterpret_cast<unsigned*>(
                            static_cast<unsigned char*>(self) + 0xc8),
                        static_cast<unsigned char*>(self) + 0xac);
                    SerialTransport::From(self).write_half ^= 1u;
                    SerialTransport::From(self).pending_bytes = 0;
                }
                ::nfs::platform::LeaveCriticalSection(lock);
                ::nfs::platform::SleepMilliseconds(0x19u);
                continue;
            }
        } else {
            // 0x008578AC..0x0085790E: wait for the port.
            if (::nfs::platform::WaitForObject(At<void*>(self, 0xa8),
                                                  0u) == 0x102u) {
                void* handles[2];
                handles[0] = At<void*>(self, 0xa8);
                unsigned count = 1;
                if (SerialTransport::From(self).pending_bytes > 0 &&
                    ::nfs::platform::WaitForObject(
                        At<void*>(self, 0xbc), 0u) == 0x102u) {
                    handles[1] = At<void*>(self, 0xbc);
                    count = 2;
                }
                Global<WaitAny857810Fn*>(NFS_IMPORT_AT(WaitForMultipleObjects))(count, handles, 0,
                                                      0x64u);
            }

            // 0x0085790E..0x0085793C.
            At<int>(message, 0x0) = -1;
            SerialTransport::ReadFrame(self, message);
            unsigned now = ::nfs::platform::MillisecondTicks();
            void* const lock = static_cast<unsigned char*>(self) + 0x1924;
            ::nfs::platform::EnterCriticalSection(lock);
            SerialTransport::WriteFrame(nullptr, static_cast<unsigned char*>(self));

            // 0x00857941..0x00857971.
            const int now_state = SerialTransport::From(self).state;
            if (now_state == 4) {
                if (now - SerialTransport::From(self).last_receive_time > 0xafc8u) {
                    SerialTransport::From(self).state = 6;
                    SerialTransport::SendClose(self);
                }
            } else if (now_state == 6) {
                SerialTransport::SendClose(self);
            }

            // 0x00857976..0x008579E9.
            if (SerialTransport::From(self).state == 4 &&
                SerialTransport::From(self).send_cursor != SerialTransport::From(self).send_tail) {
                SerialTransport::AdvanceSendRing(self);
                now = ::nfs::platform::MillisecondTicks();
            }
            if (SerialTransport::From(self).state == 2 &&
                now - SerialTransport::From(self).last_send_time > 0x3e8u) {
                SerialTransport::SendOpen(self);
                now = ::nfs::platform::MillisecondTicks();
            }
            if (SerialTransport::From(self).state == 4 &&
                SerialTransport::From(self).send_cursor == SerialTransport::From(self).send_tail &&
                now - SerialTransport::From(self).last_send_time > 0x3e8u) {
                SerialTransport::SendMark(self);
                ::nfs::platform::MillisecondTicks();
            }

            // 0x008579EB..0x00857A64: dispatch.
            int status = At<int>(message, 0x0);
            int kind;
            const int dispatch_state = SerialTransport::From(self).state;
            if (status >= 0 && (dispatch_state == 4 || dispatch_state == 2)) {
                kind = At<int>(message, 0x8);
                if (kind == 4) {
                    SerialTransport::RetireAcknowledged(message, 0u,
                                                               self);
                } else {
                    if (kind == 1 || kind == 2 || kind == 3) {
                        SerialTransport::Answer(
                            message, 0u, self);
                    } else {
                        SerialTransport::RetireAcknowledged(
                            message, 0u, self);
                        SerialTransport::Accept(message, static_cast<unsigned char*>(self));
                    }
                    kind = At<int>(message, 0x8);
                }
                status = -1;
                At<int>(message, 0x0) = -1;
                SerialTransport::From(self).last_receive_time =
                    ::nfs::platform::MillisecondTicks();
            } else {
                kind = At<int>(message, 0x8);
            }

            // 0x00857A68..0x00857AAB: accept.
            if (SerialTransport::From(self).state == 3 && status == 0 &&
                At<unsigned>(message, 0xc) != 0 && kind == 1) {
                SerialTransport::From(self).connection_key = At<unsigned>(message, 0xc);
                SerialTransport::From(self).state = 4;
                SerialTransport::Answer(message, 0u, self);
                At<int>(message, 0x0) = -1;
                SerialTransport::From(self).last_receive_time =
                    ::nfs::platform::MillisecondTicks();
            }

            // 0x00857AB1..0x00857AE1.
            ::nfs::platform::LeaveCriticalSection(lock);
            const unsigned pending = SerialTransport::From(self).pending_notification;
            if (pending != 0) {
                Notify857810Fn* const notify =
                    At<Notify857810Fn*>(self, 0x1944);
                if (notify != nullptr) {
                    notify(self, pending);
                }
                SerialTransport::From(self).pending_notification = 0;
            }
            continue;
        }
        // 0x00857855.
        ::nfs::platform::SleepMilliseconds(0x32u);
    }

    // 0x00857869..0x00857888.
    SerialTransport::From(self).state = 1;
    runtime::StackCookie::Check(cookie);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00857810, nfs::net::SerialTransport::Run);
NFS_DIAGNOSTIC_CODE(0x00857810, nfs::net::SerialTransport::Run);
