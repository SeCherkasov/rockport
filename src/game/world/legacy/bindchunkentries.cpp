#include "game/world/parameters/parameter_map_registry_storage.h"
#include "core/field.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep03 {
}  // namespace nfs::sweep03



// 0x0075E910. Read the entries out of a chunk tagged 0x8003B600 and hand each
// of the objects that have been waiting for a name over to the entry that
// carries it. Slot 20 of the table at 0x008F7DD8; cdecl, one stack argument,
// bare `ret`. The answer is one when the chunk was ours and nought when it was
// not. 0x0075EBB0, the handler for the same tag, is in namedhooklist.cpp.
//
// The waiting ring stores links at +0x04 inside each accessor. Compare hooks
// directly against the sentinel before recovering an accessor from its link.
// The original 0x0075EA24 compares after subtracting 4 from both addresses.
//
// An entry is 0x28 bytes from 0x00652AD0 with its own circle at +0x20, and
// 0x0074B420 (ValidateAndBindFields) fills it from the cursor. The
// name the entry answers to is behind its +0x08: one more dereference, and an
// entry whose +0x08 is empty is taken to answer to a hash of nought rather
// than being skipped.
//
// Two things about the original are reproduced rather than repaired. A block
// the allocator refused is not a reason to stop: the entry stays null, goes to
// 0x0074B420 as null and is hung on the circle as null all the same. And a
// sub-record whose tag is not 0x8003B601 never moves the cursor, so the walk
// comes back to the same word for ever.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00652AD0, cdecl with one stack argument.

// 0x0074B420, thiscall with one stack argument, `ret 0x4`; ours, in
// src/game/world/legacy/validateandbindfields.cpp. The argument is the cursor itself, by
// address: the callee moves it past the sub-record it read.
using ParseFn = void NFS_THISCALL(void* entry, void** cursor);

// Slots +0x08 and +0x14 of the waiting object's own table. Both calls are
// `mov eax,[edi]; mov ecx,edi; call [eax+N]` -- two dereferences, so this is a
// real vtable and the object goes in `ecx`.
using SlotFn = void NFS_THISCALL(void* self);

constexpr unsigned kChunkTag = 0x8003b600u;
constexpr unsigned kRecordTag = 0x8003b601u;

// The object four bytes behind a link, and nothing behind nothing.
void* ObjectOf(void* link) {
    if (link == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(link) - 4;
}

void Unlink(void* link) {
    void* const next = At<void*>(link, 0x00);
    void* const previous = At<void*>(link, 0x04);
    At<void*>(previous, 0x00) = next;
    At<void*>(next, 0x04) = previous;
}

void PushBack(void* head, void* link) {
    void* const back = At<void*>(head, 0x04);
    At<void*>(back, 0x00) = link;
    At<void*>(head, 0x04) = link;
    At<void*>(link, 0x04) = back;
    At<void*>(link, 0x00) = head;
}

void PushFront(void* head, void* link) {
    void* const front = At<void*>(head, 0x00);
    At<void*>(head, 0x00) = link;
    At<void*>(front, 0x04) = link;
    At<void*>(link, 0x04) = head;
    At<void*>(link, 0x00) = front;
}

}  // namespace

int LoaderParameterMaps(void* chunk) {
    if (At<unsigned>(chunk, 0x00) != kChunkTag) {
        return 0;
    }

    unsigned char* const end = static_cast<unsigned char*>(chunk) + 8 +
                               At<unsigned>(chunk, 0x04);
    void* cursor = static_cast<unsigned char*>(chunk) + 8;

    while (static_cast<unsigned char*>(cursor) < end) {
        if (At<unsigned>(cursor, 0x00) != kRecordTag) {
            // The cursor is not moved here and the walk comes back to this
            // same word: the original hangs. The barrier is what keeps GCC
            // from taking the loop for one that has to end.
            __asm__ volatile("" ::: "memory");
            continue;
        }

        void* entry = nullptr;
        void* const block = ::nfs::memory::runtime::Allocate(0x28u);
        if (block != nullptr) {
            At<void*>(block, 0x08) = nullptr;
            At<void*>(block, 0x0c) = nullptr;
            At<void*>(block, 0x10) = nullptr;
            At<void*>(block, 0x14) = nullptr;
            At<void*>(block, 0x18) = nullptr;
            At<void*>(block, 0x1c) = nullptr;
            void* const circle = &At<unsigned char>(block, 0x20);
            At<void*>(circle, 0x00) = circle;
            At<void*>(circle, 0x04) = circle;
            entry = block;
        }
        // The refused block is carried on as a null, and the barrier is what
        // stops the compiler from folding away what the original then does
        // with it -- the branch above is the proof of the null it would use.
        entry = ::nfs::Opaque(entry);

        ::nfs::CodeAt<ParseFn>(0x0074b420u)(entry, &cursor);
        PushBack(EnsureLoadedParameterMaps(), entry);
    }

    auto* const waitingHead = EnsureWaitingParameterAccessors();
    void* waitingLink = waitingHead->next;

    for (;;) {
        EnsureWaitingParameterAccessors();
        if (waitingLink == waitingHead) {
            return 1;
        }

        void* const waiting = ObjectOf(waitingLink);
        void* const link = &At<unsigned char>(waiting, 0x04);
        void* const following = At<void*>(link, 0x00);
        const unsigned wanted = At<unsigned>(waiting, 0x10);
        if (wanted == 0u) {
            waitingLink = following;
            continue;
        }

        Unlink(link);

        void* const entries = EnsureLoadedParameterMaps();
        void* found = nullptr;
        for (void* entry = At<void*>(entries, 0x00); entry != entries;
             entry = At<void*>(entry, 0x00)) {
            void* const held = At<void*>(entry, 0x08);
            const unsigned name =
                (held != nullptr) ? At<unsigned>(held, 0x00) : 0u;
            if (name == wanted) {
                found = entry;
                break;
            }
        }

        if (found == nullptr) {
            PushFront(EnsureWaitingParameterAccessors(), link);
            waitingLink = following;
            continue;
        }

        At<SlotFn*>(At<void*>(waiting, 0x00), 0x08)(waiting);
        if (At<void*>(waiting, 0x0c) != nullptr) {
            Unlink(link);
        }

        // The table is read again before +0x0C is written, the way the
        // original reads it at 0x0075EB6B, and +0x0C is read back after the
        // call: the callee is free to have moved the object elsewhere.
        SlotFn* const settle = At<SlotFn*>(At<void*>(waiting, 0x00), 0x14);
        At<void*>(waiting, 0x0c) = found;
        settle(waiting);

        PushBack(&At<unsigned char>(At<void*>(waiting, 0x0c), 0x20), link);
        waitingLink = following;
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0075e910, nfs::world::LoaderParameterMaps);
NFS_DIAGNOSTIC_CODE(0x0075e910, nfs::world::LoaderParameterMaps);
