#include "game/net/rooms/request_storage.h"
#include "game/string/string.h"
#include "platform/imports.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/memory/runtime_memory.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Compare(const char* left, const char* right); }
namespace nfs::net {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Retain the original IAT route and signed 32-bit interlocked operand.
using CounterFn = long NFS_STDCALL(long*);

void CountThroughSlot(unsigned slot) {
    (*Global<CounterFn*>(slot))(reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
}

inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

inline void ZeroWords(void* place, unsigned count) {
    void* to = place;
    unsigned n = count;
    unsigned value = 0;
    __asm__ __volatile__("rep stosl"
                         : "+D"(to), "+c"(n), "+a"(value)
                         :
                         : "memory");
}

// 0x00460D20 -- bStrCmp, cdecl, two stack words.
using CompareFn = int(const char* left, const char* right);
// 0x00460C70 -- bStrCpy, cdecl, two stack words.
// 0x0045D3A0 -- thiscall, one stack word, `ret 0x4`.
using CountFn = int NFS_THISCALL(void* self, int which);
// 0x00652AF0 -- cdecl, two stack words, bare `ret`.
using AllocateFn = void*(unsigned size, unsigned alignment);
// 0x00793340 -- thiscall, seven stack words, `ret 0x1C`.

constexpr auto kGuard = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter = NFS_DATA_LOCATION(lobbyRequestCounter);
constexpr unsigned kRecord = 0x250u;

void TakeRequestLock() {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
}

void DropRequestLock() {
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(NFS_LOCATION_ADDRESS(kCounter)));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kGuard)));
}

const char* OurName() {
    return ::nfs::frontend::SelectedIdentityStorage(
        static_cast<unsigned char*>(*reinterpret_cast<void**>(NFS_AT(bss_0091CF90))) +
        0x134);
}

// The record goes to the head of the ring.
void PutAtHead(void* head, void* record) {
    void* const first = At<void*>(head, 0x00);
    At<void*>(head, 0x00) = record;
    At<void*>(first, 0x04) = record;
    At<void*>(record, 0x04) = head;
    At<void*>(record, 0x00) = first;
}

} // namespace

struct PersonaRecordCache::Pruning {
    const void* table;
    void* node;

    bool ContainsName() const {
        int index = 0;
        const char* record = static_cast<const char*>(table) + 0x218;
        // Compare may change the borrowed table; never retain its count.
        while (index < At<int>(table, 0x20c)) {
            if (nfs::str::Compare(static_cast<const char*>(node) + 0x10,
                                  record) == 0) {
                return true;
            }
            ++index;
            record += 0x8c;
        }
        return false;
    }

    void UnlinkAndRelease() {
        void* const previous = At<void*>(node, 4);
        void* const next = At<void*>(node, 0);
        At<void*>(previous, 0) = next;
        At<void*>(next, 4) = previous;
        ::nfs::memory::runtime::Release(node);
        node = previous;
    }

    void Advance() {
        // After release, reread the predecessor's link rather than saved next.
        node = At<void*>(node, 0);
    }
};

// 791EA0: keep only cache names present in the borrowed reply's rows.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PersonaRecordCache::PruneUnlisted(Storage* self,
                                                  const void* table) {
    Pruning state{table, At<void*>(self, 0)};
    while (state.node != self) {
        if (!state.ContainsName()) {
            state.UnlinkAndRelease();
        }
        state.Advance();
    }
}

// 791F10: retain normal-return lock/refcount ordering and the partial reset.
// This operation deliberately adds no cleanup path if a provider raises.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PersonaRecordCache::Reset(Storage* self) {
    void* const lock = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    ::nfs::thread::SystemMutex::Lock(lock);
    CountThroughSlot(NFS_IMPORT_AT(InterlockedIncrement));

    PersonaRecord::ResetReply(&self->member_08);
    self->field_22c = 0;

    CountThroughSlot(NFS_IMPORT_AT(InterlockedDecrement));
    ::nfs::thread::SystemMutex::Unlock(lock);
}

// The head is the established cache receiver; its 0x250-byte nodes retain
// raw borrowed storage, distinct from the owner's embedded reply layout.
struct PersonaRecordCache::Request {
    void* self;
    const char* name;
    void* record;

    bool FindExisting() {
        record = At<void*>(self, 0x00);
        while (record != self) {
            if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                    &At<char>(record, 0x10), name) == 0) {
                return true;
            }
            record = At<void*>(record, 0x00);
        }
        return false;
    }

    bool PrepareRecord() {
        if (::nfs::CodeAt<CountFn>(0x0045d3a0u)(self, 0) == 0x20) {
            // The ring is full: the record at its tail is the one to reuse.
            record = At<void*>(self, 0x04);
            void* const after = At<void*>(record, 0x00);
            void* const before = At<void*>(record, 0x04);
            At<void*>(before, 0x00) = after;
            At<void*>(after, 0x04) = before;

            void* const head = At<void*>(self, 0x00);
            At<void*>(self, 0x00) = record;
            At<void*>(head, 0x04) = record;
            At<void*>(record, 0x00) = head;
            At<void*>(record, 0x04) = self;

            ZeroWords(&At<char>(record, 8), 0x91u);
            At<int>(record, 0x24c) = 0;
            ::nfs::str::Copy(&At<char>(record, 0x10), name);
        } else {
            record = ::nfs::CodeAt<AllocateFn>(0x00652af0u)(kRecord, 8u);
            if (record != nullptr) {
                At<int>(record, 0x24c) = 0;
                ZeroWords(&At<char>(record, 8), 0x91u);
            }
            if (record == nullptr) {
                return false;
            }
            ::nfs::str::Copy(&At<char>(record, 0x10), name);
            PutAtHead(self, record);
        }
        return true;
    }

    int Post(char* message, void* first, void* second) {
        ZeroWords(message, 0x10u);
        ::nfs::net::PutEscapedParameter(
            message, 0x40, Text(NFS_AT(rdata_008B6D40)), name);

        const int posted = ::nfs::net::PendingRequestList::AllocateAndLink(
            ::nfs::net::LobbyCore::Global(), 0x6f6e6c6eu, message,
            reinterpret_cast<unsigned>(&PersonaRecordCache::HandleMemberReply),
            self, reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second), 0);
        At<int>(record, 0x24c) = posted;
        return posted;
    }

    void ClearFailedReply() {
        ZeroWords(&At<char>(record, 8), 0x91u);
        At<int>(record, 0x24c) = 0;
    }
};

// The lock/refcount is released on the original normal returns only.
__attribute__((force_align_arg_pointer))
int NFS_THISCALL PersonaRecordCache::FindOrRequest(
    Storage* self, const char* name, void* first, void* second) {
    TakeRequestLock();

    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(name, OurName()) == 0) {
        DropRequestLock();
        return 0;
    }

    Request request{self, name};
    if (request.FindExisting()) {
        const int held = At<int>(request.record, 0x24c);
        DropRequestLock();
        return held;
    }
    if (!request.PrepareRecord()) {
        DropRequestLock();
        return -1;
    }

    char message[0x40];
    const int posted = request.Post(message, first, second);
    if (posted == -1) {
        request.ClearFailedReply();
        DropRequestLock();
        return -1;
    }

    DropRequestLock();
    return posted;
}

} // namespace nfs::net

NFS_BIND_CODE(0x00791ea0, nfs::net::PersonaRecordCache::PruneUnlisted);
NFS_DIAGNOSTIC_CODE(0x00791ea0, nfs::net::PersonaRecordCache::PruneUnlisted);
NFS_BIND_CODE(0x00791f10, nfs::net::PersonaRecordCache::Reset);
NFS_DIAGNOSTIC_CODE(0x00791f10, nfs::net::PersonaRecordCache::Reset);

NFS_BIND_CODE(0x007992f0, nfs::net::PersonaRecordCache::FindOrRequest);
NFS_DIAGNOSTIC_CODE(0x007992f0, nfs::net::PersonaRecordCache::FindOrRequest);
