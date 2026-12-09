#include "game/camera/motion/camera_impact_shake.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/file/legacy/file.h"
#include "game/memory/pools/objpool.h"
#include "game/stl/algorithms/unsigned_word_bounds.h"
#include "game/math/curves/shaker_presets.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep23 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// 0x00634030. The implicit-heap search again, this time over twenty-byte
// records of the table's own: key at +4, an element count at +0xC and a base
// index at +8, and the answer is an entry of a pool given separately.
void* LookupPooled_634030(unsigned key, unsigned slot, void* table,
                          void* const* pool) {
    const unsigned count = At<unsigned>(table, 0);
    unsigned index = 0;
    if (count != 0) {
        for (;;) {
            unsigned char* const record =
                static_cast<unsigned char*>(table) + 0x10 + index * 20u;
            const unsigned probe = At<unsigned>(record, 4);
            if (probe == key) {
                break;
            }
            index = index * 2u + 1u + (probe < key ? 1u : 0u);
            if (index >= count) {
                break;
            }
        }
    }
    if (index >= count) {
        return nullptr;
    }
    unsigned char* const record =
        static_cast<unsigned char*>(table) + 0x10 + index * 20u;
    if (slot >= At<unsigned>(record, 0x0c)) {
        return nullptr;
    }
    return pool[At<unsigned>(record, 8) + slot];
}

// 0x006439F0, 0x006454D0. Index of a key in a sorted word array that begins at
// a fixed offset inside the object and is as long as the object's +4 says.
// Miss is -1. Two copies, differing only in where the array starts.
template <unsigned Offset>
int NFS_THISCALL IndexOfKey(void* self, unsigned key) {
    unsigned* const first =
        reinterpret_cast<unsigned*>(static_cast<unsigned char*>(self) + Offset);
    unsigned* const last = stl::UnsignedWordEnd(first, At<unsigned>(self, 4));
    unsigned* const found = stl::UnsignedWordLowerBound(first, last, key);
    if (found >= last) {
        return -1;
    }
    if (*found != key) {
        return -1;
    }
    return static_cast<int>(found - first);
}

// 0x006598B0. Two table pointers reset to the same fixed address when they
// were not null, but only while the owner's +0x3D byte says so. The original
// writes `setne al` over the low byte of the loaded pointer and then turns the
// carry of `neg al` into a full mask, which is a value-preserving way of
// saying "keep it non-null".
void ResetTablePointers_6598b0(const void* owner) {
    auto& first = camera::CameraImpactShakeBank::At(0);
    const auto* const firstEnvelope = first.envelope;
    if (At<unsigned char>(owner, 0x3d) != 0) {
        first.envelope = firstEnvelope != nullptr ? math::DefaultShakerEnvelope() : nullptr;
    }
    auto& second = camera::CameraImpactShakeBank::At(1);
    const auto* const secondEnvelope = second.envelope;
    if (At<unsigned char>(owner, 0x3d) != 0) {
        second.envelope = secondEnvelope != nullptr ? math::DefaultShakerEnvelope() : nullptr;
    }
}

}  // namespace nfs::sweep23

NFS_BIND_CODE(0x00634030, nfs::sweep23::LookupPooled_634030);
NFS_DIAGNOSTIC_CODE(0x00634030, nfs::sweep23::LookupPooled_634030);
NFS_BIND_CODE(0x006439f0, nfs::sweep23::IndexOfKey<0x10u>);
NFS_DIAGNOSTIC_CODE(0x006439f0, nfs::sweep23::IndexOfKey<0x10u>);
NFS_BIND_CODE(0x006454d0, nfs::sweep23::IndexOfKey<0x8u>);
NFS_DIAGNOSTIC_CODE(0x006454d0, nfs::sweep23::IndexOfKey<0x8u>);
NFS_BIND_CODE(0x006598b0, nfs::sweep23::ResetTablePointers_6598b0);
NFS_DIAGNOSTIC_CODE(0x006598b0, nfs::sweep23::ResetTablePointers_6598b0);
