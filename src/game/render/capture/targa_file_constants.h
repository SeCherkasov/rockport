#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::render {

struct TargaFileConstants {
    float legacyReferenceWidth;
    std::uint32_t signatureWords[4];
    std::uint32_t unk_14;
    char binaryWriteMode[4];
};
static_assert(sizeof(TargaFileConstants) == 0x1c);
static_assert(offsetof(TargaFileConstants, signatureWords) == 0x04);
static_assert(offsetof(TargaFileConstants, binaryWriteMode) == 0x18);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const TargaFileConstants targaFileConstants __asm__("targaFileConstants");
#endif

[[gnu::always_inline]] inline const TargaFileConstants& TargaConstants() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return targaFileConstants;
#else
    return *reinterpret_cast<const TargaFileConstants*>(0x008ae8f8u);
#endif
}

}  // namespace nfs::render
