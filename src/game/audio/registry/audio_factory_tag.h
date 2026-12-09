#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::audio {

// The four-byte prefix read by the audio factory registries. The class name,
// parent and creation callback follow at fixed offsets in the descriptor.
struct __attribute__((packed)) AudioFactoryTag {
    std::uint16_t tag_bits;
    std::uint8_t kind;
    std::uint8_t factory_flags;
};
static_assert(sizeof(AudioFactoryTag) == 4);
static_assert(offsetof(AudioFactoryTag, kind) == 2);
static_assert(offsetof(AudioFactoryTag, factory_flags) == 3);

}  // namespace nfs::audio
