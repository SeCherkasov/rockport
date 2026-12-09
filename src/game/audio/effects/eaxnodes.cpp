#include "game/audio/banks/message_bank_node_lists.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void* self);
int NFS_THISCALL Guarded_83179c(void* self, void* argument);
int RegisterUnderMutex(void* fn);
void NFS_THISCALL StartupGinsu(void* self);
}  // namespace nfs::audio



// Six virtuals of the EAX sound objects, taken from the run between
// 0x004DA7F0 and 0x004F33B0. They belong together because they all speak to
// the same small library through the same six entries, and those entries are
// what has to be read first.
//
// The library keeps its objects in manager lists and guards every operation
// with one mutex. Every entry below is the same three instructions -- take the
// mutex at 0x00831029, do the work, let it go at 0x0083103A -- around one
// worker, so nothing here is a plain call and none of them may be reordered
// into each other:
//
//   0x00831667(size)              -> 0x00830FBA: allocate through slot +0x04
//                                    of the manager at 0x009C29D8
//   0x00831682(block)             -> 0x00830FD1: give it back through slot
//                                    +0x08 of the same manager
//   0x00831782(object)  thiscall  -> 0x00831182: walk the object's callback
//                                    chain, then release its block
//   0x00831A8A(list, in, out)     -> 0x00831714: zero *out and build one
//                                    object of `list` from `in`; a negative
//                                    answer is a failure
//   0x0083198B(list, req) thiscall-> 0x00831611: hand one request to the list
//   0x008311AA(object, out) thiscall: *out = object->[0x04], answer 0
//   0x0083179C(object, in) thiscall -> 0x008311C6: push `in` back at the
//                                    object
//
// Two of the seven carry our own jumps already -- 0x00831682 through
// audio/registrar.cpp and 0x00831A8A through audio/csisguards.cpp -- so they
// are reached with CodeAt and the rest with OriginalAt. (registrar.cpp calls
// 0x00831682 `RegisterUnderMutex`; the bytes say otherwise. Slot +0x04 of the
// manager takes a size and answers a block, and slot +0x08 takes that block
// back, which makes this the release side of the pair. The name is not
// changed here, only the address used.)
//
// A node of one of these lists is laid out the same way in all four builders:
// the object handle at +0x00, which 0x00831A8A fills in, and the parameters
// the list reads from +0x04 upward. That is why every call passes `node + 4`
// as the input and `node` as the output.
//
// Every one of the four builders is wrapped in an SEH frame in the original,
// the cleanup for the new-expression in the middle. It is not reproduced --
// this module is built without unwinding, and the allocator hits an int3
// rather than throwing -- the way src/game/attrib/legacy/load.cpp does not reproduce
// its own.
//
// One thing about the four builders is worth keeping as written rather than
// tidying: after the allocation fails they go on to read the node's handle
// through the null pointer. That is what the bytes do -- the failure path only
// zeroes the register the node lives in -- and it is left alone here for the
// same reason the rest is: the shape of the original is what we are keeping.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

void LockedFree(void* block) {
    ::nfs::Named<int(void*)>(&::nfs::audio::RegisterUnderMutex)(block);
}

void LockedDestroy(void* object) {
    ::nfs::Named<int NFS_THISCALL(void*)>(&::nfs::audio::Guarded_831782)(object);
}

void LockedRead(void* object, unsigned* out) {
    MessageBankNodeLists::ReadReferenceCount(object, out);
}

void LockedApply(void* object, void* input) {
    ::nfs::Named<int NFS_THISCALL(void*, void*)>(&::nfs::audio::Guarded_83179c)(object, input);
}

// The node the caller has in `slot` goes back to the library unless the
// object it holds still reports more than one user. Four of the bodies below
// open with this and 0x004F33B0 does it six times over.
void ReleaseNode(void* self, unsigned slot) {
    void* const node = At<void*>(self, slot);
    if (node != nullptr) {
        void* const object = At<void*>(node, 0x00);
        if (object != nullptr) {
            LockedDestroy(object);
        }
        LockedFree(node);
    }
    At<void*>(self, slot) = nullptr;
}

// The refcount question both dismantlers ask before letting a node go: the
// object in the slot is kept only while it reports more than one user. A slot
// with no node, and a node with no object, both read as zero and are let go.
bool StillInUse(void* self, unsigned slot) {
    void* const node = At<void*>(self, slot);
    if (node == nullptr) {
        return false;
    }
    void* const object = At<void*>(node, 0x00);
    if (object == nullptr) {
        return false;
    }
    unsigned users = 0;
    LockedRead(object, &users);
    return static_cast<int>(users) > 1;
}

// One of the four blocks of 0x004EC0B0. The level comes out of one field of
// the packed pair at the object's +0x10, masked to fifteen bits and then
// clamped to 0..0x7FFF -- a clamp the mask has already made good, and which is
// kept because the original has it.
//
// `shift` is 16 only for the third block, where MSVC wrote `sar eax,0x10`
// ahead of the mask; the shift is arithmetic there and is left arithmetic.
void RefreshSlot(void* self, unsigned slot, unsigned field, int shift) {
    if (!StillInUse(self, slot)) {
        ReleaseNode(self, slot);
    }
    if (At<void*>(self, slot) == nullptr) {
        return;
    }

    void* const packed = At<void*>(self, 0x10);
    int level = 0;
    if (packed != nullptr) {
        level = (At<int>(packed, field) >> shift) & 0x7fff;
    }
    if (level < 0) {
        level = 0;
    } else if (level > 0x7fff) {
        level = 0x7fff;
    }
    At<int>(At<void*>(self, slot), 0x08) = level;

    void* const node = At<void*>(self, slot);
    if (At<void*>(node, 0x00) != nullptr) {
        LockedApply(At<void*>(node, 0x00), Field(node, 0x04));
    }
}

}  // namespace


// 0x004DBDB0, 364 bytes, thiscall, no stack arguments (bare `ret`).
//
// The same builder for the list at 0x009147DC and a 0x5C-byte node, with two
// things ahead of it that the previous one has not.
//
// The first is a guard: nothing happens at all unless the object two hops out
// carries a non-null +0x34. The second is a flag the node's parameter is read
// from rather than a clamped volume -- 0x00904FF9 and 0x009B0894 together
// decide it, and the answer is written to the object's +0x2C before the build
// and clamped to 0..3 inside it.
//
// The node the object already holds at +0x28 is released outright here, not
// under the "still in use" test the two dismantlers below apply.

// 0x004EC0B0, 573 bytes, thiscall, no stack arguments (bare `ret`).
//
// Four slots -- +0x24, +0x28, +0x2C and +0x30 -- taken through the same three
// steps each, and the steps are why the body is this long rather than a loop:
// MSVC wrote them out four times.
//
// The first step asks the object in the slot how many users it has, through
// 0x008311AA, and gives the node back only when the answer is not above one.
// A slot with no object at all reads as zero and is given back too. The second
// step, on whatever survives, writes one level from the object's +0x10 into
// the node's +0x08; the third pushes the node's parameters back at the library
// with 0x0083179C.
//
// The four levels are four fields of one packed pair: the low half of +0x00,
// the low half of +0x04, the high half of +0x04, and the low half of +0x08.
// Each is masked to fifteen bits and then clamped to 0..0x7FFF, which the mask
// has already guaranteed; the clamp is the original's and is kept.
//
// The tail clears five words of the block at the object's +0x0C.
void NFS_THISCALL RefreshLevels_4ec0b0(void* self) {
    RefreshSlot(self, 0x24, 0x00, 0);
    RefreshSlot(self, 0x28, 0x04, 0);
    RefreshSlot(self, 0x2c, 0x04, 16);
    RefreshSlot(self, 0x30, 0x08, 0);

    void* const block = At<void*>(self, 0x0c);
    At<int>(block, 0x00) = 0;
    At<int>(block, 0x04) = 0;
    At<int>(block, 0x08) = 0;
    At<int>(block, 0x0c) = 0;
    At<int>(block, 0x10) = 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ec0b0, nfs::audio::RefreshLevels_4ec0b0);
NFS_DIAGNOSTIC_CODE(0x004ec0b0, nfs::audio::RefreshLevels_4ec0b0);
