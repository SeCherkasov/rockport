#include "game/net/rooms/request_storage.h"
#include "game/frontend/online/lobbygamesessions.h"
#include "game/net/containers/record_cell.h"
#include "game/net/sessions/channel_record_table.h"
#include "game/net/rooms/lobbycore.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep49 {
}  // namespace nfs::sweep49



// Bodies of EA library unit 01 that have no file of their own yet.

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

}  // namespace

// 0x007EC1BD / 0x007EC1C8 -- RealSystem::Mutex Lock/Unlock, thiscall, `ret`.
using Lock796220Fn = void NFS_THISCALL(void* self);
// Import slots 0x0089009C / 0x008900A0 -- stdcall, one word.
using Counter796220Fn = long NFS_STDCALL(long* counter);

// 0x00796220, 84 bytes. Under the mutex 0x009B441C and the counter
// 0x009B4438, finds the key (passed by address, the stack word itself) in
// the tree (0x00794E70, thiscall `ret 0x8`, answering the address of its
// out slot) and answers the node's value at +0x10, or null when the node
// is the head [+0x4]. Thiscall, `ret 0x4`.
using Find796220TreeFn = void** NFS_THISCALL(void* self, void** out,
                                              const int* key);

void* NFS_THISCALL FindValue_796220(void* self, int key) {
    void* const guard = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(guard);
    ::nfs::platform::InterlockedIncrement(counter);
    void* node = nullptr;
    void* const found =
        *::nfs::CodeAt<Find796220TreeFn>(0x00794e70u)(self, &node, &key);
    void* value = nullptr;
    if (found != At<void*>(self, 0x4)) {
        value = static_cast<unsigned char*>(found) + 0x10;
    }
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(guard);
    return value;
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

// 0x00796280, 87 bytes. Under the mutex 0x009B441C and the counter
// 0x009B4438, looks the name up in channel 0x17 of the owner
// [0x00794F80()+0x38] (0x00844D40, cdecl, three words) and dereferences
// the cell against the pool at +0xC (0x0083E2E0, cdecl, two words, null
// for a null cell). The answer is kept across the unlock (a plain `call`
// here) and returned; callers 0x005224A8 and 0x00535E24 test it.
// Thiscall, `ret 0x4`.

void* NFS_THISCALL FindByName_796280(void*, const char* name) {
    void* const guard = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(guard);
    ::nfs::platform::InterlockedIncrement(counter);
    ::nfs::net::RecordCell* const cell = ::nfs::net::ChannelRecordTable::FindByName(
        At<void*>(::nfs::net::LobbyCore::Global(), 0x38), 0x17,
        name);
    void* const found =
        ::nfs::net::RecordCell::Read(cell);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(guard);
    return found;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x007EC1BD / 0x007EC1C8 -- RealSystem::Mutex Lock/Unlock, thiscall
// `ret`; import slots 0x0089009C / 0x008900A0 -- stdcall, one word.
using Mutex79a1d0Fn = void NFS_THISCALL(void* self);
using Counter79a1d0Fn = long NFS_STDCALL(long* counter);

// 0x007958F0 -- thiscall `ret 0xc`, answers a word.
using Call798380Fn = unsigned NFS_THISCALL(void* self, unsigned first,
                                            unsigned second, unsigned third);

// 0x00798380, 75 bytes. 0x007958F0 with the three words under the mutex
// 0x009B441C and the counter 0x009B4438, answering its word. Thiscall,
// `ret 0xc`.
unsigned NFS_THISCALL Locked_798380(void* self, unsigned first,
                                    unsigned second, unsigned third) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    const unsigned answer = ::nfs::CodeAt<Call798380Fn>(0x007958f0u)(
        self, first, second, third);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return answer;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00798800 -- thiscall `ret 0x4`.

// 0x0079A1D0, 76 bytes. Copies the byte behind the pointer to +0x178 of
// [0x0091CF90], then under the mutex 0x009B441C and the counter 0x009B4438
// refreshes this object (0x00798800 with 0). Thiscall, `ret 0x4`.
void NFS_THISCALL SetByte_79a1d0(void* self, const unsigned char* value) {
    At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x178) = *value;
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    static_cast<::nfs::frontend::LobbyGameSessions*>(self)->PublishDetails(0u);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
// A thiscall body with no stack words and a bare `ret`.
using Plain7906b0Fn = void NFS_THISCALL(void* self);
// KERNEL32 InterlockedIncrement / InterlockedDecrement import slots.
using Interlocked7906b0Fn = long NFS_STDCALL(long* counter);

}  // namespace

// 0x0079BAC0: cdecl, no words -- the session table (made on first use).
using Table79bc10Fn = char*();

// 0x0078BE70: thiscall, `ret 0x4` -- the entry at an index, or null.
using Entry79bca0Fn = char* NFS_THISCALL(void* self, int index);
// 0x00460DD0 bStrICmp: cdecl, two words.
using CompareNoCase79bca0Fn = int(const char* left, const char* right);

// 0x0079BCA0, 175 bytes. Answers whether the session block (+0x1C of the
// session table, 0x0079BAC0) is live (first word not -1) and one of its
// +0x24 entries -- each fetched from the object under the lock 0x009B441C /
// counter 0x009B4438 (0x0078BE70) -- carries the name (+0x04, bStrICmp).
// Thiscall, `ret 0x4`.
bool NFS_THISCALL HasEntry_79bca0(void* self, const char* name) {
    char* const block = ::nfs::CodeAt<Table79bc10Fn>(0x0079bac0u)() + 0x1c;
    if (At<int>(block, 0x0) == -1 || block == nullptr) {
        return false;
    }
    auto const increment = ::nfs::platform::CaptureInterlockedIncrement();
    auto const decrement = ::nfs::platform::CaptureInterlockedDecrement();
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    for (int index = 0; index < At<int>(block, 0x24); ++index) {
        ::nfs::thread::SystemMutex::Lock(mutex);
        increment(counter);
        char* const entry =
            ::nfs::CodeAt<Entry79bca0Fn>(0x0078be70u)(self, index);
        decrement(counter);
        ::nfs::thread::SystemMutex::Unlock(mutex);
        if (entry != nullptr &&
            ::nfs::Named<CompareNoCase79bca0Fn>(&::nfs::str::CompareNoCase)(
                entry + 0x4, name) == 0) {
            return true;
        }
    }
    return false;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00796220, nfs::frontend::FindValue_796220);
NFS_DIAGNOSTIC_CODE(0x00796220, nfs::frontend::FindValue_796220);
NFS_BIND_CODE(0x00796280, nfs::frontend::FindByName_796280);
NFS_DIAGNOSTIC_CODE(0x00796280, nfs::frontend::FindByName_796280);
NFS_BIND_CODE(0x00798380, nfs::frontend::Locked_798380);
NFS_DIAGNOSTIC_CODE(0x00798380, nfs::frontend::Locked_798380);
NFS_BIND_CODE(0x0079a1d0, nfs::frontend::SetByte_79a1d0);
NFS_DIAGNOSTIC_CODE(0x0079a1d0, nfs::frontend::SetByte_79a1d0);
NFS_BIND_CODE(0x0079bca0, nfs::frontend::HasEntry_79bca0);
NFS_DIAGNOSTIC_CODE(0x0079bca0, nfs::frontend::HasEntry_79bca0);
