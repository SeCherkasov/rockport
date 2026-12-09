#include "game/net/sessions/online_manager_storage.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/net/sessions/state_publication.h"
#include "game/net/sessions/session_peer_table.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/transport/session_packet_dispatcher.h"
#include "game/memory/runtime_memory.h"
#include "game/net/quantizers/int_quantizer_descriptor.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include <cstdarg>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
unsigned PickUnusedSlot_7924d0();
void PublishFlag_7a0890();
void Start_79f690();
void* NFS_THISCALL Entry_78c380(void* self, int index);
}  // namespace nfs::net
namespace nfs::straight {
void ResetSlotsAndCount_78ef00();
void ResetSlots_78ee80();
}  // namespace nfs::straight
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// Init, Join, Leave, SetModeById, EA library unit 02.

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

// 0x007EC1BD / 0x007EC1C8 -- RealSystem::Mutex Lock/Unlock, thiscall, `ret`.
using MutexFn79df40 = void NFS_THISCALL(void* self);
// Import slots 0x0089009C / 0x008900A0 -- InterlockedIncrement/Decrement.
using InterlockedFn79df40 = long NFS_STDCALL(long* counter);
// 0x00794F80 / 0x0079CA30 -- cdecl, no arguments, answer an object.
using SingletonFn79df40 = void*();
// 0x00652B00 -- relay to the heap free, cdecl, one stack word.

constexpr auto kGuard79df40 = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter79df40 = NFS_DATA_LOCATION(lobbyRequestCounter);

void Take79df40(unsigned guard = NFS_LOCATION_ADDRESS(kGuard79df40),
                unsigned counter = NFS_LOCATION_ADDRESS(kCounter79df40)) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(guard));
    ::nfs::platform::InterlockedIncrement(
        reinterpret_cast<long*>(counter));
}

void Drop79df40(unsigned guard = NFS_LOCATION_ADDRESS(kGuard79df40),
                unsigned counter = NFS_LOCATION_ADDRESS(kCounter79df40)) {
    ::nfs::platform::InterlockedDecrement(
        reinterpret_cast<long*>(counter));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(guard));
}

}  // namespace

namespace {// 0x007A00F0 / 0x0078EF00 / 0x0078EE80 / 0x007A0890 / 0x0079F690 -- cdecl,
// no arguments.
using Void7a0f50Fn = void();
// 0x0078C240 -- thiscall, no stack words; answers the entry count.
using Count7a10e0Fn = int NFS_THISCALL(void* self);
// 0x0078C380 -- thiscall, one stack word, `ret 0x4`.
using Entry7a10e0Fn = void* NFS_THISCALL(void* self, int index);
// 0x00652AD0 / 0x00652B10 -- relays to the heap, cdecl, one stack word.
// 0x0078B190 -- `ret 0x8`; the original sets ecx to 0x009B42A4.
using Close7a10e0Fn = void NFS_THISCALL(void* self, void* keys, int count);

// Stores the handler and a null context at +0x4/+0x8 of 0x0079F090's
// object, under the 0x009B42B8 lock only when its first word is set.
void SetHandler7a10e0(unsigned handler) {
    void* const self = ::nfs::net::ReportingRuntime::Global();
    bool locked = false;
    if (At<void*>(self, 0x0) != nullptr) {
        Take79df40(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
        locked = true;
    }
    At<unsigned>(self, 0x4) = handler;
    At<unsigned>(self, 0x8) = 0u;
    if (locked) {
        Drop79df40(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    }
}
}  // namespace

// 0x007A10E0, 225 bytes. With a positive count at 0x009B4220: drops the
// handler of 0x0079F090's object, publishes kind 9 (0x007A0890), resets the
// slots (0x0078EF00), sets 0x00905DFC to -1 and zeroes 0x009B4228; gathers
// the keys (+0x9C) of every entry in state 3 (+0x88) into a heap array of
// the entry count (0x0078C240, 0x0078C380, 0x00652AD0), closes them
// (0x0078B190 on 0x009B42A4), frees the array and zeroes the count.
// cdecl, bare `ret`.
void Leave_7a10e0() {
    if (Global<int>(NFS_AT(networkSessionPumpState)) <= 0) {
        return;
    }
    SetHandler7a10e0(0u);
    ::nfs::Named<Void7a0f50Fn>(&::nfs::net::PublishFlag_7a0890)();
    ::nfs::Named<Void7a0f50Fn>(&::nfs::straight::ResetSlotsAndCount_78ef00)();
    Global<int>(NFS_AT(data_00905DFC)) = -1;
    Global<int>(NFS_AT(bss_009B4228)) = 0;
    void* const table = ::nfs::net::ReportingRuntime::Global();
    const int total = ::nfs::CodeAt<Count7a10e0Fn>(0x0078c240u)(table);
    unsigned* const keys = static_cast<unsigned*>(
        ::nfs::memory::runtime::Allocate(
            static_cast<unsigned>(total) * 4u));
    int kept = 0;
    for (int index = 0; index < total; ++index) {
        void* const owner = ::nfs::net::ReportingRuntime::Global();
        void* const entry =
            ::nfs::Named<Entry7a10e0Fn>(&::nfs::net::Entry_78c380)(owner, index);
        if (At<int>(entry, 0x88) == 3) {
            keys[kept] = At<unsigned>(entry, 0x9c);
            ++kept;
        }
    }
    ::nfs::CodeAt<Close7a10e0Fn>(0x0078b190u)(
        reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()), keys, kept);
    ::nfs::memory::runtime::Release(keys);
    Global<int>(NFS_AT(networkSessionPumpState)) = 0;
}

}  // namespace nfs::net

namespace nfs::net {
// 0x0078EFD0 -- cdecl `ret`, one word.
using Release7a11d0Fn = void(int id);
// 0x00735C10 -- SetEntryMode, thiscall `ret 0x8`.
// The flag goes on as the whole stack word, as the original pushes it.
using Mode7a11d0Fn = void NFS_THISCALL(void* self, int index, unsigned on);
// 0x007A0910 -- PublishWord, cdecl `ret`, three words.
using Publish7a11d0Fn = void(int except, unsigned value, unsigned bit);

// 0x007A11D0, 81 bytes. Finds the 0x1C-byte entry of 0x009B4250 (up to
// 0x009B42A4, signed compare) whose +0x4 is the id; for it releases the id
// (0x0078EFD0), sets the mode of its index +0x0 in the table 0x009B0FA0
// (0x00735C10) and publishes the index with the flag (0x007A0910). Callers
// drop the answer. Cdecl, `ret`.
void SessionPacketDispatcher::SetPeerMode(int id, unsigned on) {
    const unsigned char* entry =
        ::nfs::OpaqueAt<const unsigned char>(::nfs::net::SessionPeerTableAddress());
    const unsigned char* const end = entry + ::nfs::net::kSessionPeerTableSize;
    for (;; entry += 0x1C) {
        if (entry >= end) {
            return;
        }
        if (*reinterpret_cast<const int*>(entry + 0x4) == id) {
            break;
        }
    }
    const int index = *reinterpret_cast<const int*>(entry);
    ::nfs::CodeAt<Release7a11d0Fn>(0x0078efd0u)(id);
    ::nfs::CodeAt<Mode7a11d0Fn>(0x00735c10u)(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), index, on);
    ::nfs::CodeAt<Publish7a11d0Fn>(0x007a0910u)(id, index, on);
}

}  // namespace nfs::net

namespace nfs::net {
namespace {// 0x007924D0 -- cdecl, no arguments.
using Pick7a1310Fn = unsigned();
}  // namespace

// 0x007A1310, 103 bytes. Resets the slots (0x0078EE80), installs the
// handler 0x007A12C0, picks an unused slot into 0x00905DFC (0x007924D0) and
// publishes a count of 1 (0x007A0060). cdecl, bare `ret`.
void Join_7a1310() {
    ::nfs::Named<Void7a0f50Fn>(&::nfs::straight::ResetSlots_78ee80)();
    SetHandler7a10e0(CodeAddress(0x007a12c0u));
    NFS_OBJ(data_00905DFC) =
        ::nfs::Named<Pick7a1310Fn>(&::nfs::net::PickUnusedSlot_7924d0)();
    PublishSessionCount(1);
}

}  // namespace nfs::net

namespace nfs::net {
// 0x007A15D0, 106 bytes. Describes the three quantizers 0x009B45A8
// (0x008B7150, 0..15), 0x009B42D8 and 0x009B4440 (0x008B7138, 0..3 and
// 0..15). With 0x009B416C set joins (tail jump to 0x007A1310); otherwise
// starts (0x0079F690), keeps entry 0 of 0x0079F090's object at 0x009B4218
// and sets the phase 0x009B41FC to 2. cdecl, bare `ret`.
void Init_7a15d0() {
    reinterpret_cast<::nfs::net::IntQuantizerDescriptor144*>(
        reinterpret_cast<void*>(NFS_AT(bss_009B45A8)))->Describe(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B7150)), 0, 0xf);
    reinterpret_cast<::nfs::net::IntQuantizerDescriptor144*>(
        reinterpret_cast<void*>(NFS_AT(bss_009B42D8)))->Describe(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B7138)), 0, 3);
    reinterpret_cast<::nfs::net::IntQuantizerDescriptor144*>(
        reinterpret_cast<void*>(NFS_AT(bss_009B4440)))->Describe(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B7138)), 0, 0xf);
    if (Global<int>(NFS_AT(networkServerMode)) != 0) {
        ::nfs::Named<Void7a0f50Fn>(&::nfs::net::Join_7a1310)();
        return;
    }
    ::nfs::Named<Void7a0f50Fn>(&::nfs::net::Start_79f690)();
    void* const owner = ::nfs::net::ReportingRuntime::Global();
    NFS_OBJ(bss_009B4218) =
        ::nfs::Named<Entry7a10e0Fn>(&::nfs::net::Entry_78c380)(owner, 0);
    Global<int>(NFS_AT(bss_009B41FC)) = 2;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a10e0, nfs::net::Leave_7a10e0);
NFS_DIAGNOSTIC_CODE(0x007a10e0, nfs::net::Leave_7a10e0);
NFS_BIND_CODE(0x007a11d0, nfs::net::SessionPacketDispatcher::SetPeerMode);
NFS_DIAGNOSTIC_CODE(0x007a11d0, nfs::net::SessionPacketDispatcher::SetPeerMode);
NFS_BIND_CODE(0x007a1310, nfs::net::Join_7a1310);
NFS_DIAGNOSTIC_CODE(0x007a1310, nfs::net::Join_7a1310);
NFS_BIND_CODE(0x007a15d0, nfs::net::Init_7a15d0);
NFS_DIAGNOSTIC_CODE(0x007a15d0, nfs::net::Init_7a15d0);
