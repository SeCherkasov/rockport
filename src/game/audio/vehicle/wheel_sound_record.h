#pragma once

#include <cstddef>
#include "game/attrib/collections/collection_handle.h"

namespace nfs::audio {

struct WheelSoundRecord {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned grounded;
    attrib::CollectionHandle current;
    attrib::CollectionHandle previous;
    unsigned field_3c;
    unsigned char field_40;
    unsigned char field_41;
    unsigned char unk_42[2];

    WheelSoundRecord* Initialize();
    void Reset();
    void Destroy();
};
static_assert(offsetof(WheelSoundRecord, grounded) == 0x10);
static_assert(offsetof(WheelSoundRecord, current) == 0x14);
static_assert(offsetof(WheelSoundRecord, previous) == 0x28);
static_assert(offsetof(WheelSoundRecord, field_3c) == 0x3c);
static_assert(offsetof(WheelSoundRecord, field_40) == 0x40);
static_assert(offsetof(WheelSoundRecord, field_41) == 0x41);
static_assert(sizeof(WheelSoundRecord) == 0x44);
}  // namespace nfs::audio
