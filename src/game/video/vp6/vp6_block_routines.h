#pragma once

#include <cstdint>

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#include "core/original.h"
#endif

namespace nfs::video {

class Vp6BlockRoutines final {
public:
    // The dispatch words are also published in the raw decoder context.
    using InverseTransform = void(short* block, void* output, int stride);
    enum class InverseTransformSlot : unsigned {
        DcOnly = 1,
        FirstTen = 9,
        Full = 63,
    };

    static const uint32_t* PrimaryInverseTransformTable() {
        return PrimaryInverseTransformWords();
    }

    static InverseTransform* GetInverseTransform(InverseTransformSlot slot) {
        return reinterpret_cast<InverseTransform*>(
            PrimaryInverseTransformWords()[static_cast<unsigned>(slot)]);
    }

    static void Select();
    static void ReadFeatures(int* first, int* second, int* third);
    static int SupportsSse2Transform();

private:
    static constexpr unsigned kInverseTransformSlotCount = 65;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static uint32_t primaryInverseTransforms_[kInverseTransformSlotCount];
    static uint32_t secondaryInverseTransforms_[kInverseTransformSlotCount];
    static_assert(sizeof(primaryInverseTransforms_) == 0x104);
#endif

    static uint32_t* PrimaryInverseTransformWords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return primaryInverseTransforms_;
#else
        return reinterpret_cast<uint32_t*>(NFS_DATA(0x009c6840u));
#endif
    }

    static uint32_t* SecondaryInverseTransformWords();
};

}  // namespace nfs::video
