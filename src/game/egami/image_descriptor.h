#pragma once

#include <cstddef>
#include <cstdint>
#include "core/original.h"

namespace nfs::egami {

// EAGL image and surface requests use this descriptor as their binary record.
struct __attribute__((may_alias)) ImageDescriptor {
    std::byte unk_00[4];
    volatile std::uint32_t flags;
    std::byte unk_08[0xc];
    volatile std::uint32_t format;
    volatile std::uint32_t width;
    volatile std::uint32_t height;
    std::byte unk_20[8];
    volatile std::uint32_t unk_28;
    std::byte unk_2c[0x24];
    volatile std::uint32_t imagePlacementOverride;
    std::byte unk_54[0xc];
    volatile std::uint32_t palettePlacementOverride;
    std::byte unk_64[0x18];
    volatile std::uint32_t hotSpotColumns;
    volatile std::uint32_t hotSpotRows;
    volatile std::uint32_t unk_84;
    std::byte unk_88[8];
    volatile std::uint32_t originTextLength;
    std::byte unk_94[0x2c];

    void Reset() { ResetStorage(this); }

    // Raw borrowed storage entry at 0x007E9A90, with its zero EAX reply.
    static unsigned NFS_THISCALL ResetStorage(void* storage);
};

static_assert(sizeof(ImageDescriptor) == 0xc0);
static_assert(offsetof(ImageDescriptor, flags) == 0x04);
static_assert(offsetof(ImageDescriptor, format) == 0x14);
static_assert(offsetof(ImageDescriptor, width) == 0x18);
static_assert(offsetof(ImageDescriptor, height) == 0x1c);
static_assert(offsetof(ImageDescriptor, unk_28) == 0x28);
static_assert(offsetof(ImageDescriptor, imagePlacementOverride) == 0x50);
static_assert(offsetof(ImageDescriptor, palettePlacementOverride) == 0x60);
static_assert(offsetof(ImageDescriptor, hotSpotColumns) == 0x7c);
static_assert(offsetof(ImageDescriptor, hotSpotRows) == 0x80);
static_assert(offsetof(ImageDescriptor, unk_84) == 0x84);
static_assert(offsetof(ImageDescriptor, originTextLength) == 0x90);

}  // namespace nfs::egami
