#pragma once

#include <cstddef>

namespace nfs::memory {

inline constexpr unsigned kSmallLimit = 0x400;

inline constexpr unsigned kBucketCount = 64;
inline constexpr unsigned kBucketStep = 16;

// One block of pool memory. The first is 0x21F400 bytes, taken from the heap
// on the first allocation; each later one is 0x2000. They form a list so that
// shutdown can walk it. Blocks are handed out starting at offset 0x10.
struct Slab {
    Slab* next;
    unsigned size;
};

// The small-block pool. Native entries address the free-list array from
// the object base, so the first member and its stride are part of the ABI.
struct FastMem {
    void* heads[kBucketCount];      // +0x000  free lists, one per 16 bytes
    const char* name;               // +0x100  "gFastMem"
    unsigned grow_step;             // +0x104  0x2000, size of a later slab
    unsigned grow_denied;           // +0x108  nonzero forbids new slabs
    unsigned char ready;            // +0x10c  set by the lazy init
    unsigned char pad_10d[3];
    Slab* slab;                     // +0x110  newest slab, head of the list
    unsigned slab_size;             // +0x114
    unsigned slab_used;             // +0x118  bump offset into the slab
    void* unknown_11c[64];          // +0x11c  zeroed at init, never read again
    void* unknown_21c[64];          // +0x21c  the same
    unsigned unknown_31c;
    unsigned unknown_320;
    unsigned unknown_324;           // 0x200
    unsigned unknown_328;

    static FastMem& Global();
    void Initialize();
    static unsigned __attribute__((thiscall)) ShutdownEntry(FastMem* self);
    static unsigned __attribute__((thiscall, force_align_arg_pointer))
        ShutdownIfAllocated(FastMem* self);
    static unsigned __attribute__((force_align_arg_pointer)) ShutdownGlobalIfAllocated();
    bool Grow();
    bool Carve(unsigned size);
    bool Refill(unsigned bucket);
    void* Allocate(unsigned size, const char* tag);
    // Untagged sized allocation from the fixed global pool, cdecl one word.
    static void* AllocateBlock(unsigned size);
    static void* __attribute__((stdcall)) BuildPooledRecord(
        unsigned first, unsigned second, unsigned third, void* source, unsigned char flag);
    void Free(void* block, unsigned size, const char* tag);
    // Counted fixed-record storage; multiplication wraps as an unsigned word.
    static void* AllocateArrayStorage(unsigned count, unsigned recordBytes);
    static void ReleaseArrayStorage(void* block, unsigned count, unsigned recordBytes);
    template <unsigned RecordBytes>
    struct ArrayStorage {
        static void* Allocate(unsigned count) {
            return AllocateArrayStorage(count, RecordBytes);
        }
        __attribute__((force_align_arg_pointer))
        static void __attribute__((stdcall)) Release(void* block, unsigned count) {
            ReleaseArrayStorage(block, count, RecordBytes);
        }
        __attribute__((force_align_arg_pointer))
        static void __attribute__((stdcall)) ReleaseTagged(void* block, unsigned count) {
            if (block != nullptr) {
                ReleaseNonNullTaggedArrayStorage(block, count, RecordBytes);
            }
        }
    };
    // Nullable global-pool deallocation for sized runtime storage.
    // Cdecl two-word physical entry; a null block does not read its size.
    static void ReleaseBlock(void* block, unsigned size);
    // Nullable DWORD-array release; stdcall two-word physical entry.
    // The element count is read only for a non-null block and scales modulo 32 bits.
    static void __attribute__((stdcall)) ReleaseDwordArray(void* block, unsigned count);
    // Fixed-width array protocols retain their original count and allocation tag.
    static void __attribute__((stdcall)) ReleaseTripleWordArray(void* block, unsigned count);
    static void __attribute__((stdcall)) ReleaseTaggedDwordArray(void* block, unsigned count);
    static void __attribute__((stdcall)) ReleaseTaggedTripleWordArray(void* block, unsigned count);
    static void __attribute__((stdcall)) ReleaseTaggedSixWordArray(void* block, unsigned count);
    // Inline storage protocols accept wrapped zero byte counts. The block is
    // non-null here; unlike Free, this operation has no zero-size gate.
    void ReturnStorageUnchecked(void* block, unsigned bytes);
    static void RecycleBlock(void* block, unsigned bytes);
    static void __attribute__((stdcall)) RecyclePairArray(void* block, unsigned count);
    static void __attribute__((stdcall)) RecycleSixWordArray(void* block, unsigned count);
    static void __attribute__((stdcall)) RecycleDwordArray(void* block, unsigned count);
    void* Reallocate(void* block, unsigned size, unsigned wanted, const char* tag);

private:
    static unsigned __attribute__((force_align_arg_pointer, noipa))
        ShutdownWithReply(FastMem* self, unsigned incomingEax);
    static void ReleaseNonNullTaggedArrayStorage(void* block, unsigned count,
                                                 unsigned recordBytes);
};
static_assert(offsetof(FastMem, name) == 0x100);
static_assert(offsetof(FastMem, grow_step) == 0x104);
static_assert(offsetof(FastMem, ready) == 0x10c);
static_assert(offsetof(FastMem, slab) == 0x110);
static_assert(offsetof(FastMem, slab_size) == 0x114);
static_assert(offsetof(FastMem, slab_used) == 0x118);
static_assert(offsetof(FastMem, unknown_11c) == 0x11c);
static_assert(offsetof(FastMem, unknown_21c) == 0x21c);
static_assert(offsetof(FastMem, unknown_31c) == 0x31c);
static_assert(sizeof(FastMem) == 0x32c, "gFastMem is 0x32C bytes");


inline unsigned BucketOf(unsigned size) { return (size - 1u) / kBucketStep; }

}  // namespace nfs::memory

namespace nfs::copy {
extern memory::FastMem fastMemoryPool __asm__("fastMemoryPool");
namespace raw {
extern unsigned char fastMemoryPool[] __asm__("fastMemoryPool");
}
namespace at {
inline constexpr unsigned fastMemoryPool = 0x00925b30u;
}
}  // namespace nfs::copy
