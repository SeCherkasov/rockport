#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/world/streaming/track_streamer_live_regions.h"
#include "game/world/roads/trackstreamer.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::world {
namespace {
struct __attribute__((may_alias)) LiveSectionAccounting {
    unsigned char unk_00[0x0b];
    unsigned char active;
    unsigned state;
    unsigned char unk_10[8];
    int byteSize;
    unsigned char unk_1c[0x28];
    int weightClass;
};
static_assert(offsetof(LiveSectionAccounting, active) == 0x0b);
static_assert(offsetof(LiveSectionAccounting, state) == 0x0c);
static_assert(offsetof(LiveSectionAccounting, byteSize) == 0x18);
static_assert(offsetof(LiveSectionAccounting, weightClass) == 0x44);

volatile TrackStreamer& Fields(TrackStreamer& owner) { return owner; }
volatile LiveSectionAccounting& Section(void* entry) {
    return *static_cast<volatile LiveSectionAccounting*>(entry);
}
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
struct __attribute__((packed, may_alias)) BitmapWord { unsigned value; };
void ClearBitmap(void* bitmap, unsigned bytes) {
    auto* cursor = static_cast<unsigned char*>(bitmap);
    // Native clears whole DWORDs first, followed by the remaining bytes.
    for (unsigned words = bytes >> 2; words != 0; --words, cursor += 4)
        reinterpret_cast<volatile BitmapWord*>(cursor)->value = 0u;
    for (unsigned tail = bytes & 3u; tail != 0; --tail, ++cursor)
        *static_cast<volatile unsigned char*>(cursor) = 0;
}
long double WeightedKilobytes(volatile LiveSectionAccounting& section) {
    // Signed IDIV-by-1024 rounding is toward zero, including negative sizes.
    const int bytes = section.byteSize;
    const int kind = section.weightClass;
    const int kilobytes = bytes / 1024;
    long double value = static_cast<long double>(kilobytes) *
                        Constant(NFS_AT_INT(sharedGeometryEpsilon));
    if (kind == 1) value *= Constant(NFS_AT_INT(sharedFloat0p4));
    if (kind == 2) value *= Constant(NFS_AT_INT(sharedFloat0p2));
    return value;
}
} // namespace

void TrackStreamerLiveRegions::DeactivateAll() {
    auto& owner = Fields(owner_);
    // Clearing a section can alias the owner; reload the count after each store.
    for (unsigned index = 0; __builtin_bit_cast(int, index) < owner.field_2c0;
         ++index) {
        Section(owner.field_2c4[index]).active = 0;
    }
    owner.field_2c0 = 0;
    const unsigned bytes = static_cast<unsigned>(owner.field_848 >> 3);
    void* const bitmap = owner.field_84c;
    ClearBitmap(bitmap, bytes);
}
unsigned TrackStreamerLiveRegions::HasSettled() const {
    auto& owner = Fields(owner_);
    if (owner.field_188 != 0u) return 0u;
    const unsigned completed = static_cast<unsigned>(owner.field_24);
    const unsigned retiring = owner.field_28;
    const int total = __builtin_bit_cast(int, completed + retiring);
    return total < owner.field_2c0 ? 0u : 1u;
}
void TrackStreamerLiveRegions::RecalculateWeight() {
    auto& owner = Fields(owner_);
    const int count = owner.field_2c0;
    long double total = Constant(NFS_AT_INT(sharedFloatZero));
    // The native holds this count; no publication takes place inside the loop.
    for (int index = 0; index < count; ++index) {
        auto& section = Section(owner.field_2c4[index]);
        if (section.active == 0) continue;
        const unsigned state = section.state;
        if (state == 3u || state == 4u) continue;
        total += WeightedKilobytes(section);
    }
    owner.field_18c = static_cast<float>(total);
}
void NFS_THISCALL DeactivateTrackRegions(void* owner) {
    TrackStreamerLiveRegions(*static_cast<TrackStreamer*>(owner)).DeactivateAll();
}
unsigned NFS_THISCALL TrackRegionsSettled(void* owner) {
    return TrackStreamerLiveRegions(*static_cast<TrackStreamer*>(owner)).HasSettled();
}
void NFS_THISCALL RecalculateTrackRegionWeight(void* owner) {
    TrackStreamerLiveRegions(*static_cast<TrackStreamer*>(owner)).RecalculateWeight();
}
} // namespace nfs::world

NFS_BIND_CODE(0x00723940, nfs::world::DeactivateTrackRegions);
NFS_DIAGNOSTIC_CODE(0x00723940, nfs::world::DeactivateTrackRegions);
NFS_BIND_CODE(0x00723a80, nfs::world::TrackRegionsSettled);
NFS_DIAGNOSTIC_CODE(0x00723a80, nfs::world::TrackRegionsSettled);
NFS_BIND_CODE(0x00723ad0, nfs::world::RecalculateTrackRegionWeight);
NFS_DIAGNOSTIC_CODE(0x00723ad0, nfs::world::RecalculateTrackRegionWeight);
