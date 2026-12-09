#include "game/net/rooms/lobbychat.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL FreeField_790750(void* self);
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// Band F: 0x007958F0, with 0x00793670 and 0x007936F0.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The list the object keeps at +0x10 is a ring whose sentinel is the pair of
// words at +0x10 itself: the walk stops when the cursor comes back round to
// `&self->[0x10]` (`lea edi,[ecx+0x10]` at 0x00795926). A record is
//
//   +0x00  next
//   +0x04  previous
//   +0x08  the value this body matches on, and the number the send puts out
//   +0x0C  the name, inline text
//
// and the caller at 0x00795A6E reads exactly those two fields back out of a
// record of its own before calling in.
constexpr unsigned kListAt = 0x10u;
constexpr unsigned kRecordNext = 0x00u;
constexpr unsigned kRecordPrev = 0x04u;
constexpr unsigned kRecordValue = 0x08u;
constexpr unsigned kRecordName = 0x0cu;

// The two answers that are not the send's.
constexpr int kBadArgument = -20;  // 0xFFFFFFEC at 0x00795997
constexpr int kNotFound = -15;     // 0xFFFFFFF1 at 0x00795953

// 0x00460D20 -- ours: nfs::str::Compare. cdecl, two stack words.
using CompareFn = int(const char* left, const char* right);

// 0x00790750 -- ours: nfs::net::FreeField_790750. thiscall, no stack word.
using DestroyFn = void NFS_THISCALL(void* self);

// 0x00652B00 -- a five-byte relay to 0x007C7250, and one we have replaced.
// The call site is cdecl with one stack word (`push esi; call; add esp,0x4` at
// 0x00795984), which is how the rest of the tree writes it.
using FreeFn = void* (void* block);

// The callback at +0x18, cdecl with four stack words; its last is the word
// at +0x1C.
using NotifyFn = void(const char* name, int value, int code, void* context);

// Unlink the record, destroy it and hand its block back, as the body below
// does after a send.
void DropRecord(void* cursor) {
    void* const previous = At<void*>(cursor, kRecordPrev);
    void* const next = At<void*>(cursor, kRecordNext);
    At<void*>(previous, kRecordNext) = next;
    At<void*>(next, kRecordPrev) = previous;
    ::nfs::Named<DestroyFn>(&::nfs::net::FreeField_790750)(cursor);
    ::nfs::memory::runtime::Release(cursor);
}

// The record on the ring at `list` whose value and name match, or null.
void* FindRecord(void* self, unsigned list, const char* name, int value) {
    void* const sentinel = static_cast<unsigned char*>(self) + list;
    for (void* cursor = At<void*>(self, list); cursor != sentinel;
         cursor = At<void*>(cursor, kRecordNext)) {
        if (At<int>(cursor, kRecordValue) != value) {
            continue;
        }
        const char* const held = reinterpret_cast<const char*>(
            static_cast<unsigned char*>(cursor) + kRecordName);
        if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(name, held) == 0) {
            return cursor;
        }
    }
    return nullptr;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00793670 -- thiscall (self, name, value), `ret 0x8`. A null or empty name
// does nothing. The record on the ring at +0x10 that matches both is dropped,
// and the callback at +0x18, when set, hears (name, value, 1, [+0x1C]).
void NFS_THISCALL DropListed_793670(void* self, const char* name, int value) {
    if (name == nullptr || *name == '\0') {
        return;
    }
    void* const record = FindRecord(self, kListAt, name, value);
    if (record == nullptr) {
        return;
    }
    DropRecord(record);
    NotifyFn* const notify = At<NotifyFn*>(self, 0x18);
    if (notify != nullptr) {
        notify(name, value, 1, At<void*>(self, 0x1c));
    }
}

// ---------------------------------------------------------------------------
// 0x007936F0 -- thiscall (self, name, value, flags), `ret 0xC`. The same on
// the ring at +0x08, except that the code handed to the callback comes from
// the flags: the first of 0x10000000, 0x20000000, 0x40000000, 0x40 and
// 0x04000000 that is set gives 2, 3, 4, 5 or 6, and none gives -1.
void NFS_THISCALL DropPending_7936f0(void* self, const char* name, int value,
                                     unsigned flags) {
    if (name == nullptr || *name == '\0') {
        return;
    }
    int code = -1;
    if ((flags & 0x10000000u) != 0u) {
        code = 2;
    } else if ((flags & 0x20000000u) != 0u) {
        code = 3;
    } else if ((flags & 0x40000000u) != 0u) {
        code = 4;
    } else if ((flags & 0x40u) != 0u) {
        code = 5;
    } else if ((flags & 0x04000000u) != 0u) {
        code = 6;
    }
    void* const record = FindRecord(self, 0x8u, name, value);
    if (record == nullptr) {
        return;
    }
    DropRecord(record);
    NotifyFn* const notify = At<NotifyFn*>(self, 0x18);
    if (notify != nullptr) {
        notify(name, value, code, At<void*>(self, 0x1c));
    }
}

// ---------------------------------------------------------------------------
// 0x007958F0 -- find the record a name and a value name, send its message, and
// drop the record when the send reported progress.
//
// thiscall, three stack words, `ret 0xC` on all three exits. The object comes
// in ecx and is written into the slot the opening `push ecx` opened
// (0x007958F8), which is where the inner call reads it back from
// (0x00795962); the three words are the name at [esp+0xC], the value at
// [esp+0x14] behind one more push, and the kind at [esp+0x14] on entry.
//
// Four refusals stand in the head and all four answer -20: a null name, an
// empty one (`cmp BYTE PTR [ebx],0x0` at 0x00795902), a negative kind and a
// kind above five. The bound of five is not this body's -- it is the last rung
// of the ladder inside 0x00795770, which falls through to its default at 5.
//
// The walk matches on both fields and in this order: the value first, as a
// plain word compare, and the name only when that agreed. A ring that is empty
// at the outset skips the walk entirely (0x0079592B) and lands on the same
// answer as a walk that came back round: -15.
//
// The send is made with the object, not with the record -- the record's own
// two fields are what the caller passed in, so it has nothing more to give.
// Only a strictly positive answer drops the record (`test edi,edi; jle` at
// 0x0079596F): zero and below leave the ring as it was. The drop is the
// four-store unlink, the destructor at 0x00790750 and the block back to the
// relay at 0x00652B00, in that order.
//
// The answer is the send's own, unchanged, on every path that reached it.
int NFS_THISCALL SendAndDropRecord_7958f0(void* self, const char* name,
                                          int value, int kind) {
    if (name == nullptr || *name == '\0') {
        return kBadArgument;
    }
    if (kind < 0 || kind > 5) {
        return kBadArgument;
    }

    void* const sentinel = static_cast<unsigned char*>(self) + kListAt;
    void* cursor = At<void*>(self, kListAt);

    while (cursor != sentinel) {
        if (At<int>(cursor, kRecordValue) == value) {
            const char* const held = reinterpret_cast<const char*>(
                static_cast<unsigned char*>(cursor) + kRecordName);
            if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(name, held) == 0) {
                break;
            }
        }
        cursor = At<void*>(cursor, kRecordNext);
    }

    if (cursor == sentinel) {
        return kNotFound;
    }

    const int sent =
        LobbyChat::SendNumberedMessage(static_cast<LobbyChat*>(self), name, value, kind);
    if (sent > 0) {
        void* const previous = At<void*>(cursor, kRecordPrev);
        void* const next = At<void*>(cursor, kRecordNext);
        At<void*>(previous, kRecordNext) = next;
        At<void*>(next, kRecordPrev) = previous;

        ::nfs::Named<DestroyFn>(&::nfs::net::FreeField_790750)(cursor);
        ::nfs::memory::runtime::Release(cursor);
    }
    return sent;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00793670, nfs::net::DropListed_793670);
NFS_DIAGNOSTIC_CODE(0x00793670, nfs::net::DropListed_793670);
NFS_BIND_CODE(0x007936f0, nfs::net::DropPending_7936f0);
NFS_DIAGNOSTIC_CODE(0x007936f0, nfs::net::DropPending_7936f0);
NFS_BIND_CODE(0x007958f0, nfs::net::SendAndDropRecord_7958f0);
NFS_DIAGNOSTIC_CODE(0x007958f0, nfs::net::SendAndDropRecord_7958f0);
