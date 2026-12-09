#include "game/net/rooms/request_storage.h"
#include "game/frontend/packages/fepackage.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/rooms/lobbycore.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/lobbygamesessions.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void SetField24_515b90(void* object, unsigned value);
}  // namespace nfs::frontend



// Bodies of EA library unit 02 that have no file of their own yet.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A thiscall body with no stack words and a bare `ret`.
using Plain7906b0Fn = void NFS_THISCALL(void* self);
// KERNEL32 InterlockedIncrement / InterlockedDecrement import slots.
using Interlocked7906b0Fn = long NFS_STDCALL(long* counter);

}  // namespace

// 0x0083E3E0: cdecl, four words -- stores a word into a handle.
using Store79c7d0Fn = void(void* handle, int slot, unsigned value,
                           void* callback);

// 0x0079C7D0, 109 bytes. Under the lock 0x009B441C / counter 0x009B4438,
// when the table holds a handle (+0x0C) and the value is not negative,
// keeps the value with bit 31 set for a flag of 1 at +0xF0 and stores it
// into the handle's slot 0 with the callback 0x0079BB20 (0x0083E3E0).
// Thiscall, `ret 0x8`.
void NFS_THISCALL SetValue_79c7d0(void* self, int value,
                                  unsigned char flag) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    void* const handle = At<void*>(self, 0x0c);
    if (handle != nullptr && value >= 0) {
        const unsigned word = static_cast<unsigned>(value) |
                              (flag == 1u ? 0x80000000u : 0u);
        At<unsigned>(self, 0xf0) = word;
        ::nfs::CodeAt<Store79c7d0Fn>(0x0083e3e0u)(
            handle, 0, word, CodeAddress<void*>(0x0079bb20u));
    }
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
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

// 0x0079DEC0, 114 bytes. Resets the request slots: under the mutex
// 0x009B441C and the counter 0x009B4438, the three words at +0x100..+0x108
// become -1 and the bytes +0x10C/+0x10D zero, then the object of 0x0079CA30
// is handed a submission (0x0079B0E0, thiscall, `ret 0x10`): the block at
// +0x2C, [0x0091CF90]+0x134, the callback 0x0079D140 and self -- last push
// first. Unlock is a tail `jmp`; callers 0x0051340C and 0x0055CE99 do not
// read eax. Thiscall, `ret`.
using Reset79dec0SubmitFn = int NFS_THISCALL(void* self, void* block,
                                             void* settings, unsigned done,
                                             void* context);

void NFS_THISCALL Reset_79dec0(void* self) {
    auto* const obj = static_cast<LobbyGameSessions*>(self);
    void* const guard = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(guard);
    ::nfs::platform::InterlockedIncrement(counter);
    obj->field_100 = -1;
    obj->field_104 = -1;
    obj->field_108 = -1;
    obj->field_10c = 0;
    obj->field_10d = 0;
    unsigned char* const settings =
        static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134;
    ::nfs::CodeAt<Reset79dec0SubmitFn>(0x0079b0e0u)(
        ::nfs::net::RosterOwnerPrefix::Instance(),
        static_cast<unsigned char*>(self) + 0x2c, settings,
        CodeAddress(0x0079d140u),
        self);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(guard);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
// 0x007EC1BD / 0x007EC1C8 -- RealSystem::Mutex Lock/Unlock, thiscall, `ret`.
using MutexFn79df40 = void NFS_THISCALL(void* self);
// Import slots 0x0089009C / 0x008900A0 -- InterlockedIncrement/Decrement.
using InterlockedFn79df40 = long NFS_STDCALL(long* counter);
// 0x00794F80 / 0x0079CA30 -- cdecl, no arguments, answer an object.
// 0x0079CF20 / 0x0079DF40 -- thiscall, two stack words, `ret 0x8`.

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

// 0x0079DF40, 128 bytes. Under the lock at 0x009B441C posts the request
// (0x0079CF20), drains the slot at +0x10 through the singleton's table
// (0x00844B00 with index 0x18), clears the 0x35 words from +0x1C and marks
// +0x1C with -1. Answers what the post answered. thiscall, `ret 0x8`.
int NFS_THISCALL Reset_79df40(void* self, void* first, void* second) {
    Take79df40();
    const int answer = LobbyGameSessions::PostTaggedRequestEntry(
        static_cast<LobbyGameSessions*>(self),
        reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second));
    void* const container = At<void*>(self, 0x10);
    if (container != nullptr) {
        void* const owner = ::nfs::net::LobbyCore::Global();
        ::nfs::net::SessionChannelSlots::Drain(
            At<void*>(owner, 0x38), 0x18, container);
        At<void*>(self, 0x10) = nullptr;
    }
    unsigned char* const block = static_cast<unsigned char*>(self) + 0x1c;
    ::nfs::FillWords(block, 0u, 0x35u);
    At<int>(block, 0x0) = -1;
    Drop79df40();
    return answer;
}

}  // namespace nfs::frontend


namespace nfs::frontend {
namespace {
// 0x005251A0 FEngFindImage -- cdecl, two stack words.
// 0x00515B90 FEngSetTextureHash -- cdecl, two stack words.
using SetTexture7a3440Fn = void(void* image, unsigned hash);
// 0x00524920 FEngSetScript -- cdecl, four stack words.
}  // namespace

// 0x007A3440, 161 bytes. Front-end widget refresh. With the byte +0x4 of
// the object at +0x4 clear the package +0x14 plays 0x0016A259 on
// 0x0BC7B91F. Otherwise the images 0xCE18427D and 0x5B8F2A45 take the
// texture +0x10, and 0x0BC7B91F plays 0x5A8E4EBE (clearing +0xC) when +0xC
// is 2, else 0x6EBBFB68. thiscall, bare `ret`.
void NFS_THISCALL Refresh_7a3440(void* self) {
    void* const package = At<void*>(self, 0x14);
    if (At<unsigned char>(At<void*>(self, 0x4), 0x4) == 0) {
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            static_cast<const char*>(package), 0x0bc7b91fu, 0x0016a259u, 1);
        return;
    }
    void* const first =
        FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(package), 0xce18427du, FEObjectKind::Image);
    ::nfs::Named<SetTexture7a3440Fn>(&::nfs::frontend::SetField24_515b90)(first,
                                                  At<unsigned>(self, 0x10));
    void* const second = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(At<void*>(self, 0x14)), 0x5b8f2a45u, FEObjectKind::Image);
    ::nfs::Named<SetTexture7a3440Fn>(&::nfs::frontend::SetField24_515b90)(second,
                                                  At<unsigned>(self, 0x10));
    if (At<int>(self, 0xc) == 2) {
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
            static_cast<const char*>(At<void*>(self, 0x14)), 0x0bc7b91fu, 0x5a8e4ebeu, 1);
        At<int>(self, 0xc) = 0;
        return;
    }
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x14)), 0x0bc7b91fu, 0x6ebbfb68u, 1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0079c7d0, nfs::frontend::SetValue_79c7d0);
NFS_DIAGNOSTIC_CODE(0x0079c7d0, nfs::frontend::SetValue_79c7d0);
NFS_BIND_CODE(0x0079dec0, nfs::frontend::Reset_79dec0);
NFS_DIAGNOSTIC_CODE(0x0079dec0, nfs::frontend::Reset_79dec0);
NFS_BIND_CODE(0x0079df40, nfs::frontend::Reset_79df40);
NFS_DIAGNOSTIC_CODE(0x0079df40, nfs::frontend::Reset_79df40);
NFS_BIND_CODE(0x007a3440, nfs::frontend::Refresh_7a3440);
NFS_DIAGNOSTIC_CODE(0x007a3440, nfs::frontend::Refresh_7a3440);
