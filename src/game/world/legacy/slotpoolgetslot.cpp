#include "core/hook.h"
#include "core/original.h"

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

inline unsigned char* Bytes(void* p) { return static_cast<unsigned char*>(p); }

}  // namespace

namespace nfs::world {

// 0x0045F210 -- address of an element by index across a chain of blocks.
// thiscall, one stack argument, `ret 0x4`.
//
// Each block holds its own count at `+0x24`, the next block at `+0x8` and its
// elements from `+0x30`; the index is spent block by block until it falls
// inside one.
//
// The stride is the trap. The original computes the offset with `mov
// ecx,[ecx+0x28]` at 0x0045F23B -- `ecx`, which still holds the object it was
// called on, not `eax`, which has walked to the block that answered. The
// stride therefore comes from the FIRST block and the base from the block that
// contains the index. Read as `eax` it would be right whenever every block
// carries the same stride and silently wrong the moment one does not.
//
// A negative index is not rejected: the original tests `jl` and takes it down
// the advance arm, where the block's count is subtracted from it, so it walks
// the chain growing more negative and answers null at the end.
void* NFS_THISCALL SlotPool_GetSlot(void* self, int index) {
    if (self == nullptr) { return nullptr; }
    unsigned char* block = Bytes(self);
    int left = index;
    while (block != nullptr) {
        if (left >= 0 && left < At<int>(block, 0x24u)) {
            const int stride = At<int>(self, 0x28u);
            return block + stride * left + 0x30;
        }
        left -= At<int>(block, 0x24u);
        block = At<unsigned char*>(block, 0x8u);
    }
    return nullptr;
}
namespace {

// The body both tree walks share. They differ in one bit and nothing else:
// which value of the node's byte at `+0x10` keeps the walk going.
//
// `forward` picks which link is followed and which end is started from --
// `+0x0` and the header's `+0x0` going one way, `+0x4` and the header's `+0x4`
// (that is, `self+0x2c`) going the other.
inline void* StepUntilFlag(void* self, unsigned char forward, void* node,
                           bool stopWhenZero) {
    unsigned char* const header = Bytes(self) + 0x28;
    for (;;) {
        if (forward != 0) {
            node = node != nullptr ? At<void*>(node, 0x0u)
                                   : At<void*>(header, 0x0u);
        } else {
            node = node != nullptr ? At<void*>(node, 0x4u)
                                   : At<void*>(header, 0x4u);
        }
        if (node == header) { return nullptr; }
        if (node == nullptr) { return nullptr; }
        const bool zero = At<unsigned char>(node, 0x10u) == 0;
        if (zero == stopWhenZero) { return node; }
    }
}

}  // namespace

// 0x00727B70 and 0x00727BC0 -- the same walk twice, and the pair is the point.
// thiscall, two stack arguments, `ret 0x8`.
//
// The two bodies are identical for sixty-nine of their seventy-one bytes; the
// difference is the jump at 0x00727BA9 against the one at 0x00727BF9, `jne`
// against `je`. One keeps stepping while the node's byte at `+0x10` is
// non-zero and stops on a zero; the other does the opposite.
//
// The argument order is not what the listing looks like. `mov eax,[esp+0x8]`
// stands before both pushes and therefore reads the SECOND argument; the byte
// read afterwards as `[esp+0xc]` is the first. Written the other way round the
// walk would take its direction from a pointer.
void* NFS_THISCALL TSMemoryPool_GetNextFreeNode(void* self, unsigned char forward,
                                           void* node) {
    return StepUntilFlag(self, forward, node, true);
}

void* NFS_THISCALL TSMemoryPool_GetNextAllocatedNode(void* self, unsigned char forward,
                                         void* node) {
    return StepUntilFlag(self, forward, node, false);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0045f210, nfs::world::SlotPool_GetSlot);
NFS_DIAGNOSTIC_CODE(0x0045f210, nfs::world::SlotPool_GetSlot);
NFS_BIND_CODE(0x00727b70, nfs::world::TSMemoryPool_GetNextFreeNode);
NFS_DIAGNOSTIC_CODE(0x00727b70, nfs::world::TSMemoryPool_GetNextFreeNode);
NFS_BIND_CODE(0x00727bc0, nfs::world::TSMemoryPool_GetNextAllocatedNode);
NFS_DIAGNOSTIC_CODE(0x00727bc0, nfs::world::TSMemoryPool_GetNextAllocatedNode);
