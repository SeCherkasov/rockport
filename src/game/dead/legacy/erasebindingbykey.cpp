#include "game/memory/pools/fast_memory.h"
#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/channels/channel_interfaces.h"
#include "game/array/element_lifetime.h"
#include "game/car/physics/articulation_binding.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/dead/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


namespace nfs::memory {

struct FastMem;
void NFS_THISCALL FastMemFree(FastMem* self, void* block, unsigned size,
                              const char* tag);

}  // namespace nfs::memory

namespace nfs::anim {

// anim/registry.cpp
bool NFS_THISCALL Matches_48e610(void* self, void* owner, const char* name);

}  // namespace nfs::anim

namespace nfs::sweep21 {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The two string moves MSVC emitted as instructions. Written as instructions
// here because at -O3 a loop of either shape turns into a call to memcpy or
// memset, and the original makes no call there.
inline void CopyWords(void* destination, const void* source, unsigned count) {
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(count)
                     :
                     : "memory", "cc");
}

inline void ZeroWords(void* destination, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(0u)
                     : "memory", "cc");
}

inline void ZeroBytes(void* destination, unsigned count) {
    __asm__ volatile("rep stosb"
                     : "+D"(destination), "+c"(count)
                     : "a"(0u)
                     : "memory", "cc");
}

// gFastMem, reached the way the original reaches it: as a literal.
inline ::nfs::memory::FastMem* FastMemPool() {
    return reinterpret_cast<::nfs::memory::FastMem*>(NFS_AT(fastMemoryPool));
}

// ---------------------------------------------------------------------------
// The intrusive list at 0x0091132C / 0x00911330.
//
// The head word holds a pointer to a link, and the node that owns the link
// begins four bytes before it. The walk ends at the sentinel, which is the
// head word itself seen as a link -- that is, four bytes before 0x0091132C.
// The original computes that end as `mov eax,0x91132c; sub eax,4` and keeps
// the base in the code; the empty asm below keeps it there for us too, so that
// `make consts` sees the address the original names and not the folded one.

inline unsigned char* SentinelEnd() {
    unsigned char* base = reinterpret_cast<unsigned char*>(NFS_AT(bss_0091132C));
    __asm__("" : "+r"(base));
    return base - 4;
}

inline void* FirstNode() {
    void* const head = Global<void*>(NFS_AT(bss_0091132C));
    if (head == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(head) - 4;
}

inline void* NextNode(void* node) {
    void* const next = At<void*>(node, 0x4);
    if (next == nullptr) {
        return nullptr;
    }
    return static_cast<unsigned char*>(next) - 4;
}

// prev->next = next; next->prev = prev, where the link of a node is at +4 and
// carries its next at +0 and its prev at +4 of itself.
inline void UnlinkNode(void* node) {
    void* const next = At<void*>(node, 0x4);
    void* const previous = At<void*>(node, 0x8);
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0048CB30 -- 92 bytes. Erase the one node whose key at +0x3C matches.

// ---------------------------------------------------------------------------
// 0x0048E4A0 -- 72 bytes.
//
// Answer the payload of an entry when its kind is one of three, and nothing
// otherwise. The scratch word the reader fills is the argument slot in the
// original; it is a local here and is not read back either way.

// ---------------------------------------------------------------------------
// 0x0048E4F0 -- 83 bytes.
//
// The vector deleting destructor of a twenty-byte element: the count sits in
// the word before the array, and the free is the one named by the word at
// 0x008EE4D4. The element destructor is handed over as the address the
// original pushes.

// ---------------------------------------------------------------------------
// 0x0048E740 -- 67 bytes. The first entry that matches owner and name.

void* NFS_THISCALL FindMatchingEntry(void* self, void* owner,
                                     const char* name) {
    const int count = At<int>(self, 0x0);
    for (int index = 0; index < count; ++index) {
        void* const entry =
            At<void*>(self, 0x4u + static_cast<unsigned>(index) * 4u);
        if (::nfs::anim::Matches_48e610(entry, owner, name)) {
            return At<void*>(self, 0x4u + static_cast<unsigned>(index) * 4u);
        }
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// 0x0048F110 -- 367 bytes.
//
// Accumulate weighted contributions into a destination array, with a byte per
// target at 0x00911890 saying whether the target has been written yet: the
// first contribution stores, every later one adds. The flag array is cleared
// with the two string stores the original uses -- words and then the odd
// bytes -- and the pair loop is one loop here rather than the four-at-a-time
// the compiler wrote.

// ---------------------------------------------------------------------------
// 0x0049FAD0 -- 532 bytes.
//
// Walk the object's records and build a pose: every record names a parent, and
// a non-negative one means the entry is the function at 0x008EE51C applied to
// the parent's entry and the source, while a negative one means the source is
// copied across whole. A mask, when there is one, says which entries to touch.
//
// The original is this loop four times over: MSVC hoisted both the mask test
// and a comparison of the two array pointers out of it and wrote out every
// combination. The comparison decides nothing -- the four bodies are the same
// work -- so one loop stands for all four.

using PoseFn = void(void*, const void*, const void*);

}  // namespace nfs::sweep21

NFS_BIND_CODE(0x0048e740, nfs::sweep21::FindMatchingEntry);
NFS_DIAGNOSTIC_CODE(0x0048e740, nfs::sweep21::FindMatchingEntry);
