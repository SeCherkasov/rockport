// Shared writable objects from the original image. Historical subsection
// names identify comparison records; related fields and compatibility aliases
// must stay within their owner object. make datasrc compares initialization
// bytes and pointer targets.

#define NFS_COPY_DEFINITIONS
#include "game/frontend/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/world/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/shared/shared_float_operands.h"

namespace nfs::copy {

NFS_COPY_DATA(0x008F2A28)
Data_008F2A28 NFS_COPY_NAME(data_008F2A28) = {
    "333@", {},
    {
        0xc0a00000u, 0x40a00000u, 0x00000000u, 0x4089999au, 0x40200000u,
        0x40200000u, 0x00000000u, 0xc089999au, 0x40200000u, 0x40200000u,
        0x00000000u, 0x43000000u, 0x43000000u, 0x43000000u, 0x00000000u,
        0x42800000u, 0x42800000u, 0x42800000u, 0x00000000u, 0x42800000u,
        0x42800000u, 0x42800000u, 0x00000000u, 0xbf3d70a4u, 0x00000000u,
        0x3f0ccccdu, 0x00000000u, 0x42a00000u, 0x42a00000u, 0x42a00000u
    },
    {}
};

// Keep the unrelated suffix and the zero padding for the relocated timer seed.
NFS_COPY_DATA(0x008F3050)
static uint32_t lightingDataSuffix[114] = {
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0x00000002u, 0u, 0u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3e4ccccdu, 0x00000003u,
    0u, 0u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3e4ccccdu, 0x00000001u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0x00000002u, 0u, 0u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3e4ccccdu, 0x00000003u,
    0u, 0u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3e4ccccdu, 0x00000001u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0x01010000u, 0u, 0u, 0u, 0u, 0x3f800000u, 0x3f800000u, 0xc0966666u,
    0u, 0x3fcccccdu, 0xc0966666u, 0u, 0x3fcccccdu, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0u, 0x41c00000u, 0x41c00000u, 0x3f000000u,
    0x3f000000u, 0u, 0u, 0u, 0u, 0u, 0u, 0x00002525u,
    0x00006464u, 0u,
};

NFS_COPY_DATA(0x008F6C80)
Data_008F6C80 NFS_COPY_NAME(data_008F6C80) = "vanquish";

// Keep the unrelated bytes on either side of the Attrib handler slots.
using Data_008F7CF0Prefix = uint32_t[14];
using Data_008F7CF0Suffix = uint32_t[34];
NFS_COPY_DATA(0x008F7CF0)
Data_008F7CF0Prefix NFS_COPY_NAME(data_008F7CF0) = {
    0x37800080u, 0x00800000u, 0x7e800000u, 0x3c000000u, 0x3d7a00fau, 0x418311ecu,
    0x3df0f0f1u, 0x41080000u, 0x3c480640u, 0x42a3d1ecu, 0x3bfa00fau, 0x430311ecu,
    0x3c7a00fau, 0x428311ecu,
};

NFS_COPY_DATA(0x008F7D44)
Data_008F7CF0Suffix NFS_COPY_NAME(data_008F7D44) = {
    0u, 0x01010000u, 0u, 0u, 0u, 0u,
    0x3f800000u, 0x3f800000u, 0xc0966666u, 0u, 0x3fcccccdu, 0xc0966666u,
    0u, 0x3fcccccdu, 0u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0x41c00000u, 0x41c00000u,
    0x3f000000u, 0x3f000000u, 0u, 0u, 0u, 0u,
    0u, 0u, 0x00002525u, 0x00006464u,
};

NFS_COPY_DATA(0x008F8320)
static std::uint32_t unknownMessageNeighborWords[2] = {0x00800000u, 0x7e800000u};

// The preserved neighboring bytes are not part of EasterEggs.
NFS_COPY_DATA(0x008F8448)
static uint32_t easterEggNeighborData[0x8c / sizeof(uint32_t)] = {
    0x01010000u, 0, 0, 0, 0,
    0x3f800000u, 0x3f800000u, 0xc0966666u, 0, 0x3fcccccdu, 0xc0966666u, 0, 0x3fcccccdu,
    0, 0, 0, 0, 0, 0, 0, 0,
    0x41c00000u, 0x41c00000u, 0x3f000000u, 0x3f000000u,
    0, 0, 0, 0, 0, 0,
    0x00002525u, 0x00006464u, 0, 0,
};

NFS_COPY_DATA(0x00905CE4)
constinit float NFS_COPY_NAME(sharedWritableQuarter) = 0.25f;

}  // namespace nfs::copy
