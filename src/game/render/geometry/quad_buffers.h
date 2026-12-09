#pragma once

#include <cstddef>

namespace nfs::render {
struct QuadBufferEntries;

// Proven prefix used by creation and drawing, not the full allocation size.
struct __attribute__((may_alias)) QuadBufferState {
    void* volatile vertices;
    void* volatile indices;
    unsigned volatile quadCapacity;
    unsigned volatile vertexCapacity;
    unsigned volatile unk_10;
    unsigned volatile vertexCount;
    unsigned volatile startVertex;
    unsigned char volatile applyBlend;
    unsigned char unk_1d[3];
    unsigned volatile vertexStride;
    unsigned char volatile locked;
    unsigned char volatile unk_25;
    unsigned char unk_26[2];
    void* volatile vertexData;
    void* volatile vertexEnd;
    void* volatile vertexCurrent;
    unsigned char volatile unk_34;
    unsigned char unk_35[3];
};
static_assert(offsetof(QuadBufferState, indices) == 4);
static_assert(offsetof(QuadBufferState, vertexCapacity) == 0xc);
static_assert(offsetof(QuadBufferState, vertexCount) == 0x14);
static_assert(offsetof(QuadBufferState, startVertex) == 0x18);
static_assert(offsetof(QuadBufferState, applyBlend) == 0x1c);
static_assert(offsetof(QuadBufferState, locked) == 0x24);
static_assert(offsetof(QuadBufferState, vertexData) == 0x28);
static_assert(offsetof(QuadBufferState, vertexCurrent) == 0x30);
static_assert(offsetof(QuadBufferState, unk_34) == 0x34);
static_assert(sizeof(QuadBufferState) == 0x38);

namespace detail {
// The global buffer also publishes its lit-vertex declaration. Retain the
// unknown tail of this instance without extending borrowed buffer states.
struct QuadBufferStorage {
    QuadBufferState state;
    void* declaration;
    unsigned char reserved[0x104];
};
static_assert(offsetof(QuadBufferStorage, declaration) == 0x38);
static_assert(sizeof(QuadBufferStorage) == 0x140);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern QuadBufferStorage quadBufferStorage;
#endif

inline QuadBufferStorage& CurrentQuadBuffer() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return quadBufferStorage;
#else
    return *reinterpret_cast<QuadBufferStorage*>(0x0093caf4u);
#endif
}
} // namespace detail

class QuadBuffers final {
public:
    static QuadBufferState& Global() { return detail::CurrentQuadBuffer().state; }
    static void** DeclarationSlot() { return &detail::CurrentQuadBuffer().declaration; }
    static long Create(QuadBufferState&, const volatile unsigned& format,
                       const volatile unsigned& quadCount);
    static long CreateParticles(const volatile unsigned& quadCount);
    static void* Lock(QuadBufferState&, const volatile unsigned& quadCount);
    static unsigned Draw(QuadBufferState&);

private:
    struct Arguments;
    struct LockArguments;
    static long CreateBorrowed(QuadBufferState&, Arguments&);
    static void* LockBorrowed(QuadBufferState&, LockArguments&);
    static void FillIndices(Arguments&, const volatile unsigned& quadCount);
    static void WriteIndex(Arguments&, unsigned offset, unsigned value);
    friend struct QuadBufferEntries;
};

}  // namespace nfs::render
