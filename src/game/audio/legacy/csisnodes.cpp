#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void* self);
int NFS_THISCALL Guarded_83198b(void* self, void* argument);
int RegisterUnderMutex(void* fn);
}  // namespace nfs::audio



// Two more builders of the CSIS node lists, from the same run audio/eaxnodes.cpp
// and audio/shiftsounds.cpp take theirs from, and read the same way: the node
// carries the object handle at +0x00 and the parameters the list reads from
// +0x04 upward, which is why every build hands `node + 4` in and `node` out,
// and why a negative answer is retried once with a request given to the list in
// between.
//
// Both are `audio` on the substance and not on the verdict: every list, every
// request and every one of the seven library entries below belongs to the sound
// library at 0x00831xxx, and the two callers are the nitrous sound object and
// the sound-event queue.
//
// Neither reproduces its SEH frame, for the reason audio/eaxnodes.cpp gives.
//
// One thing both keep as written rather than tidied: after a failed allocation
// they go on to read the node's handle through the null pointer. That is what
// the bytes do -- the failure path only zeroes the register the node lives in
// -- and audio/eaxnodes.cpp keeps it for the same reason.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The library entries, by address. 0x00831682 is ours through
// audio/registrar.cpp, 0x00831A8A through audio/csisguards.cpp and
// 0x008311AA through audio/csisbanks.cpp, so those three are reached with
// CodeAt and the rest with OriginalAt.

void* LockedAlloc(unsigned size) {
    return ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(size);
}

void LockedFree(void* block) {
    ::nfs::Named<int(void*)>(&::nfs::audio::RegisterUnderMutex)(block);
}

void LockedDestroy(void* object) {
    ::nfs::Named<int NFS_THISCALL(void*)>(&::nfs::audio::Guarded_831782)(object);
}

int LockedBuild(void* list, void* input, void* out) {
    return ::nfs::CodeAt<int(void*, void*, void*)>(0x00831a8au)(list, input, out);
}

void LockedRequest(void* list, void* request) {
    ::nfs::Named<int NFS_THISCALL(void*, void*)>(&::nfs::audio::Guarded_83198b)(list, request);
}

void LockedRead(void* object, unsigned* out) {
    MessageBankNodeLists::ReadReferenceCount(object, out);
}

__attribute__((always_inline)) inline int Clamp(int value, int low, int high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

// The node a slot holds goes back to the library: the object first, then the
// block. The slot itself is left to the caller, because the two bodies below
// disagree about what to put there.
__attribute__((always_inline)) inline void ReleaseNode(void* node) {
    if (At<void*>(node, 0x00) != nullptr) {
        LockedDestroy(At<void*>(node, 0x00));
    }
    LockedFree(node);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x004EBD90, 784 bytes, thiscall, one stack argument (`ret 0x4`).
//
// A deferred sound-event handler. It is never called directly: 0x004F5360 hands
// its address to 0x004EB060 (`push 0x4EBD90; push esi`), which parks it in the
// record it posts through 0x00665390, so the queue is what calls it later. The
// object comes in ecx and the event record on the stack.
//
// The event's +0x10 is a small kind, one to four. Whatever it is, the first
// thing that happens is full scale being written into the array at the object's
// +0x0C at that index -- and that write is made before the range test, so a
// kind outside one..four still lands there and then leaves without doing
// anything else. That is the shape of the bytes at 0x004EBDAD..0x004EBDC1 and
// it is kept.
//
// Each of the four kinds owns one slot and one list:
//
//   1 -> +0x28, list 0x0091481C, request 0x008F0328, node 0x1C bytes, mode 0
//   2 -> +0x24, list 0x00914A7C, request 0x008F0320, node 0x24 bytes, mode 0
//   3 -> +0x2C, list 0x0091481C, request 0x008F0328, node 0x1C bytes, mode 2
//   4 -> +0x30, list 0x0091481C, request 0x008F0328, node 0x1C bytes, mode 1
//
// The first two are one-shots: a slot that already holds a node is left alone
// and nothing at all happens. The last two are refreshes: whatever is in the
// slot goes back to the library first, and afterwards the new object's +0x04 is
// read out and thrown away -- what the original wants there is the call.
//
// Only kind two carries a level, and it is the low fifteen bits of the packed
// pair's +0x00 rather than the gated low half the rest of the run uses.
//
// Nothing is answered. The disassembly leaves whatever the last call left in
// eax, and on the out-of-range path it leaves the kind less one; there is no
// direct caller to read it.
void NFS_THISCALL SFX_Common_MsgPlayMiscSound(void* self, void* event) {
    // 0x004EBDAD. Full scale into the array at +0x0C, before the range test.
    const int kind = At<int>(event, 0x10);
    At<int>(At<void*>(self, 0x0c), static_cast<unsigned>(kind) * 4u) = 0x7fff;

    // 0x004EBDBA. `dec` then an unsigned compare against three: one..four.
    if (static_cast<unsigned>(kind - 1) > 3u) {
        return;
    }

    switch (kind) {
        case 1: {
            // 0x004EBDD1
            if (At<void*>(self, 0x28) != nullptr) {
                return;
            }
            void* const node = LockedAlloc(0x1c);
            if (node != nullptr) {
                At<int>(node, 0x04) = 0;
                At<int>(node, 0x08) = 0;
                At<int>(node, 0x0c) = 0;
                At<int>(node, 0x10) = 0;
                At<int>(node, 0x14) = 0;
                At<int>(node, 0x18) = 0;

                void* const list = reinterpret_cast<void*>(NFS_AT(bss_0091481C));
                if (LockedBuild(list, Field(node, 0x04), node) < 0) {
                    LockedRequest(list, reinterpret_cast<void*>(NFS_AT(data_008F0328)));
                    LockedBuild(list, Field(node, 0x04), node);
                }
            }
            At<void*>(self, 0x28) = node;
            return;
        }

        case 2: {
            // 0x004EBE6D
            if (At<void*>(self, 0x24) != nullptr) {
                return;
            }
            void* const node = LockedAlloc(0x24);
            if (node != nullptr) {
                int level = 0;
                {
                    void* const packed = At<void*>(self, 0x10);
                    if (packed != nullptr) {
                        level = At<int>(packed, 0x00) & 0x7fff;
                    }
                }
                At<int>(node, 0x04) = 0;
                At<int>(node, 0x08) = Clamp(level, 0, 0x7fff);
                At<int>(node, 0x0c) = 0;
                At<int>(node, 0x10) = 0;
                At<int>(node, 0x14) = 0;
                At<int>(node, 0x18) = 0;
                At<int>(node, 0x1c) = 0;
                At<int>(node, 0x20) = 0;

                void* const list = reinterpret_cast<void*>(NFS_AT(bss_00914A7C));
                if (LockedBuild(list, Field(node, 0x04), node) < 0) {
                    LockedRequest(list, reinterpret_cast<void*>(NFS_AT(data_008F0320)));
                    LockedBuild(list, Field(node, 0x04), node);
                }
            }
            At<void*>(self, 0x24) = node;
            return;
        }

        case 3: {
            // 0x004EBF3D. Written out rather than shared with case four below,
            // because MSVC wrote it out: sharing them would cost one allocation,
            // two builds, one request, one destroy and one free against the
            // original's call counts, and `make calls` measures exactly that.
            {
                void* const held = At<void*>(self, 0x2c);
                if (held != nullptr) {
                    ReleaseNode(held);
                }
            }

            void* const node = LockedAlloc(0x1c);
            if (node != nullptr) {
                At<int>(node, 0x04) = 2;
                At<int>(node, 0x08) = 0;
                At<int>(node, 0x0c) = 0;
                At<int>(node, 0x10) = 0;
                At<int>(node, 0x14) = 0;
                At<int>(node, 0x18) = 0;

                void* const list = reinterpret_cast<void*>(NFS_AT(bss_0091481C));
                if (LockedBuild(list, Field(node, 0x04), node) < 0) {
                    LockedRequest(list, reinterpret_cast<void*>(NFS_AT(data_008F0328)));
                    LockedBuild(list, Field(node, 0x04), node);
                }
            }
            At<void*>(self, 0x2c) = node;

            // 0x004EBFC6. Read through the node whether or not there is one:
            // see the note at the top of the file.
            if (At<void*>(node, 0x00) != nullptr) {
                unsigned reading = 0;
                LockedRead(At<void*>(node, 0x00), &reading);
            }
            return;
        }

        case 4: {
            // 0x004EBFE6. Case three with slot +0x30 and mode one.
            {
                void* const held = At<void*>(self, 0x30);
                if (held != nullptr) {
                    ReleaseNode(held);
                }
            }

            void* const node = LockedAlloc(0x1c);
            if (node != nullptr) {
                At<int>(node, 0x04) = 1;
                At<int>(node, 0x08) = 0;
                At<int>(node, 0x0c) = 0;
                At<int>(node, 0x10) = 0;
                At<int>(node, 0x14) = 0;
                At<int>(node, 0x18) = 0;

                void* const list = reinterpret_cast<void*>(NFS_AT(bss_0091481C));
                if (LockedBuild(list, Field(node, 0x04), node) < 0) {
                    LockedRequest(list, reinterpret_cast<void*>(NFS_AT(data_008F0328)));
                    LockedBuild(list, Field(node, 0x04), node);
                }
            }
            At<void*>(self, 0x30) = node;

            // 0x004EC06F. The original shares this one call site with case
            // three -- 0x004EBFE1 jumps into it -- so one of the two LockedRead
            // calls here has no counterpart; that is the whole of this body's
            // difference from the original's call structure.
            if (At<void*>(node, 0x00) != nullptr) {
                unsigned reading = 0;
                LockedRead(At<void*>(node, 0x00), &reading);
            }
            return;
        }

        default:
            return;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ebd90, nfs::audio::SFX_Common_MsgPlayMiscSound);
NFS_DIAGNOSTIC_CODE(0x004ebd90, nfs::audio::SFX_Common_MsgPlayMiscSound);
