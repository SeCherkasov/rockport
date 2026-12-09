#include "core/hook.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape10 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Three numbers are written where the caller asked for them: by the object the
// field holds, if there is one, and from the shared zero vector otherwise.
template <unsigned Field, unsigned Slot>
void* NFS_THISCALL VectorOrDefault(void* self, void* out) {
    void* field = At<void*>(self, Field);
    if (field != nullptr) {
        void** vtable = *reinterpret_cast<void***>(field);
        return reinterpret_cast<void* (NFS_THISCALL *)(void*, void*)>(
            vtable[Slot / 4])(field, out);
    }
    At<unsigned>(out, 0) = std::bit_cast<unsigned>(::nfs::math::ZeroVectorOperand<0>());
    At<unsigned>(out, 4) = std::bit_cast<unsigned>(::nfs::math::ZeroVectorOperand<1>());
    At<unsigned>(out, 8) = std::bit_cast<unsigned>(::nfs::math::ZeroVectorOperand<2>());
    return out;
}

// A box is set around a point: two of its three coordinates, each pushed out by
// the same margin on both sides. The original reads the coordinate once and
// keeps it on the stack of the coprocessor between the two writes, which is
// what the subtraction and the addition sharing a load mean here.
inline void NFS_THISCALL SetBounds(void* self, const float* centre,
                                   float margin) {
    float x = centre[0];
    At<float>(self, 0x08) = x - margin;
    At<float>(self, 0x20) = x + margin;
    float z = centre[2];
    At<float>(self, 0x3c) = z - margin;
    At<float>(self, 0x54) = z + margin;
}

// A field is looked for in a table of pairs, and the second word of the pair it
// was found in is the answer. The end of the table is worked out from a count
// kept beside its address, both in globals.
template <unsigned Field, auto Count, auto Base, unsigned Target>
unsigned NFS_THISCALL LookupPairValue(void* self) {
    void* key = At<void*>(self, Field);
    if (key == nullptr) {
        return 0u;
    }
    unsigned count = *reinterpret_cast<unsigned*>(Count.Address());
    unsigned char* base = *reinterpret_cast<unsigned char**>(Base.Address());
    void* found = CodeAt<void*(unsigned char*, unsigned char*, void*)>(
        Target)(base, base + count * 8u, key);
    if (found == nullptr) {
        return 0u;
    }
    return At<unsigned>(found, 4);
}

}  // namespace nfs::shape10

namespace {

NFS_BIND_CODE(0x00669630,
    nfs::shape10::VectorOrDefault<0x40u, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x00669630,
    nfs::shape10::VectorOrDefault<0x40u, 0x4cu>);
NFS_BIND_CODE(0x00686bf0,
    nfs::shape10::LookupPairValue<
        0x34u, NFS_COPY_LOCATION(bss_0092FEB0, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0x4),
        0x5d51f0u>);
NFS_DIAGNOSTIC_CODE(0x00686bf0,
    nfs::shape10::LookupPairValue<
        0x34u, NFS_COPY_LOCATION(bss_0092FEB0, 0xc), NFS_COPY_LOCATION(bss_0092FEB0, 0x4),
        0x5d51f0u>);
NFS_BIND_CODE(0x006b0c00, nfs::shape10::SetBounds);
NFS_DIAGNOSTIC_CODE(0x006b0c00, nfs::shape10::SetBounds);

}  // namespace
