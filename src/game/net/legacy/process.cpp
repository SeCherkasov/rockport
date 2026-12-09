#include "game/net/rooms/request_storage.h"
#include "game/net/rooms/lobby_channel_subscription.h"
#include "game/net/sessions/session_peer_table.h"
#include "game/net/transport/session_packet_dispatcher.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/net/rooms/lobbycore.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::file {
}  // namespace nfs::file
namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
int NFS_THISCALL QueueSelect_79bd50(void* lobby);
void NFS_THISCALL Detach_79b780(void* self);
void NFS_THISCALL SuspendPeerSession_790c80(void* self);
}  // namespace nfs::net
namespace nfs::sweep04 {
void NFS_THISCALL ResetTableUsingSingleton_795060(void* self);
}  // namespace nfs::sweep04
namespace nfs::sweep13 {
void NFS_THISCALL RemoveTaggedNode_79c410(void* self);
void* GetSingleton_799f50();
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13
namespace nfs::sweep49 {
void Release_8443d0(void* table);
}  // namespace nfs::sweep49



namespace nfs::net {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0079C3D0, 58 bytes. Under the lock at 0x009B441C and with the counter
// at 0x009B4438 raised (InterlockedIncrement 0x0089009C, lowered again by
// InterlockedDecrement 0x008900A0), runs 0x0079BD50 on the object and
// answers what it answered. thiscall, ret.
using Lock79c3d0Fn = void NFS_THISCALL(void* self);
using Interlocked79c3d0Fn = long NFS_STDCALL(long* value);
using Process79c3d0Fn = int NFS_THISCALL(void* self);

int NFS_THISCALL Process_79c3d0(void* self) {
    void* const lock = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(lock);
    ::nfs::platform::InterlockedIncrement(counter);
    const int result = ::nfs::Named<Process79c3d0Fn>(&::nfs::net::QueueSelect_79bd50)(self);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(lock);
    return result;
}
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0079D750, 223 bytes. Shuts the lobby side once: under the mutex at
// 0x009B441C and the counter 0x009B4438 (imports 0x0089009C/0x008900A0),
// and only while the byte at +0x71 is clear, it releases +0x38
// (0x008412E0) and +0x3C (0x008443D0, then cleared), resets the object of
// 0x0079CA30 (0x0079C410), drains the record of 0x0079A6D0 through
// 0x00844B00 when both the owner's +0x38 and the record's first word are
// set, clears the record, resets two more singletons (0x0079B780,
// 0x00795060) and, unless bit 6 of [[0x0091CF90]+0x12C] is set, the one of
// 0x0078C730 (0x00790C80); then raises +0x71. The unlock is a tail `jmp`
// and no caller (0x0055D81F, 0x0058E18B) reads eax. Thiscall, `ret`.
using Shut79d750MutexFn = void NFS_THISCALL(void* self);
using Shut79d750CounterFn = long NFS_STDCALL(long* counter);
using Shut79d750OneFn = void(void* object);
using Shut79d750GetFn = void*();
using Shut79d750PlainFn = void NFS_THISCALL(void* self);

void NFS_THISCALL Shut_79d750(void* self) {
    void* const guard = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(guard);
    ::nfs::platform::InterlockedIncrement(counter);
    if (At<unsigned char>(self, 0x71) == 0) {
        if (void* const first = At<void*>(self, 0x38)) {
            ::nfs::CodeAt<Shut79d750OneFn>(0x008412e0u)(first);
        }
        if (void* const second = At<void*>(self, 0x3c)) {
            ::nfs::Named<Shut79d750OneFn>(&::nfs::sweep49::Release_8443d0)(second);
            At<void*>(self, 0x3c) = nullptr;
        }
        ::nfs::Named<Shut79d750PlainFn>(&::nfs::sweep13::RemoveTaggedNode_79c410)(
            ::nfs::net::RosterOwnerPrefix::Instance());
        ::nfs::net::LobbyChannelSubscription::Close(
            ::nfs::net::LobbyChannelSubscription::Global());
        ::nfs::Named<Shut79d750PlainFn>(&::nfs::net::Detach_79b780)(
            ::nfs::Named<Shut79d750GetFn>(&::nfs::sweep13::GetSingleton_79bac0)());
        ::nfs::Named<Shut79d750PlainFn>(&::nfs::sweep04::ResetTableUsingSingleton_795060)(
            ::nfs::Named<Shut79d750GetFn>(&::nfs::sweep13::GetSingleton_799f50)());
        void* const settings = NFS_OBJ(bss_0091CF90, .field_00);
        if (((At<unsigned>(settings, 0x12c) >> 6) & 1u) == 0) {
            ::nfs::Named<Shut79d750PlainFn>(&::nfs::net::SuspendPeerSession_790c80)(
                ::nfs::Named<Shut79d750GetFn>(&::nfs::frontend::SingletonAt9b4c08)());
        }
        At<unsigned char>(self, 0x71) = 1;
    }
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(guard);
}
namespace {

// 0x007EC1BD / 0x007EC1C8 -- RealSystem::Mutex Lock/Unlock, thiscall, `ret`.
using MutexFn79df40 = void NFS_THISCALL(void* self);
// 0x00652B00 -- relay to the heap free, cdecl, one stack word.
using FreeFn79df40 = void* (void* block);
// 0x007ECD1A -- cdecl, one stack word.
// 0x007ECC6D / 0x007ECCD3 / 0x007EC268 -- cdecl, one stack word.
// 0x007EC413 -- cdecl, two stack words, answers in al.
// 0x007A00F0 / 0x0078EF00 / 0x0078EE80 / 0x007A0890 / 0x0079F690 -- cdecl,
// no arguments.
// 0x0083CE70 -- cdecl; pushed one word it never reads.
// 0x0056E300 -- thiscall, one stack word, `ret 0x4`.

}  // namespace

// 0x007A13C0, 49 bytes. Walks the three 0x1C-byte records from 0x009B4250
// to 0x009B42A4 and, for each one whose id at +4 is set (not -1) and whose
// state at +0x10 is not 6, calls 0x007A11D0 (cdecl, two words) with the id
// and 1. The original also tests the record pointer for null. cdecl, ret.

void StopAll_7a13c0() {
    unsigned char* record = ::nfs::OpaqueAt(::nfs::net::SessionPeerTableAddress());
    const auto* const end = ::nfs::Opaque(record + ::nfs::net::kSessionPeerTableSize);
    do {
        if (At<int>(record, 0x4) != -1 && record != nullptr &&
            At<int>(record, 0x10) != 6) {
            SessionPacketDispatcher::SetPeerMode(At<int>(record, 0x4), 1u);
        }
        record += 0x1c;
    } while (record < end);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079c3d0, nfs::net::Process_79c3d0);
NFS_DIAGNOSTIC_CODE(0x0079c3d0, nfs::net::Process_79c3d0);
NFS_BIND_CODE(0x0079d750, nfs::net::Shut_79d750);
NFS_DIAGNOSTIC_CODE(0x0079d750, nfs::net::Shut_79d750);
NFS_BIND_CODE(0x007a13c0, nfs::net::StopAll_7a13c0);
NFS_DIAGNOSTIC_CODE(0x007a13c0, nfs::net::StopAll_7a13c0);
