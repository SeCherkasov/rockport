#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

struct MixerLookupEntry {
    void* parameters;
    void* fields;
};
static_assert(sizeof(MixerLookupEntry) == 8);

struct MixerLookupTable {
    MixerLookupEntry* NFS_THISCALL FindObjectFields(unsigned key, unsigned channel) const;
    MixerLookupEntry* NFS_THISCALL FindDirectObject(unsigned key, unsigned channel) const;
    MixerLookupEntry* NFS_THISCALL FindExtendedFields(unsigned key, unsigned channel) const;
    MixerLookupEntry* NFS_THISCALL FindCommandGroup(unsigned key, unsigned channel) const;
    MixerLookupEntry* NFS_THISCALL FindPackedCommandGroup(unsigned key, unsigned channel) const;

    struct Channel {
        unsigned char unk_00[8];
        MixerLookupEntry* objectFields;
        MixerLookupEntry* commandGroups;
        MixerLookupEntry* packedCommandGroups;
        MixerLookupEntry* directObjects;
        MixerLookupEntry* extendedFields;
        unsigned char unk_1c[0x2c];
        int objectFieldCount;
        int directObjectCount;
        int extendedFieldCount;
        int commandGroupCount;
        int packedCommandGroupCount;
        unsigned char unk_5c[4];
    };
    static_assert(sizeof(Channel) == 0x60);
    static_assert(offsetof(Channel, objectFields) == 0x08);
    static_assert(offsetof(Channel, extendedFields) == 0x18);
    static_assert(offsetof(Channel, objectFieldCount) == 0x48);
    static_assert(offsetof(Channel, packedCommandGroupCount) == 0x58);

    unsigned char unk_00[0x5c];
    const Channel* channels;
};
static_assert(offsetof(MixerLookupTable, channels) == 0x5c);

} // namespace nfs::audio
