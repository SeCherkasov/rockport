#pragma once
#include <cstddef>

namespace nfs::world {
inline constexpr unsigned kScreenEffectSlotCount = 5;
inline constexpr int kPaletteEffectCapacity = 3;
// Original 72548D calls this word cdecl, pushing controller and index.
using ScreenEffectNotice = void(unsigned index, void* controller);
struct ScreenEffectSlot {
    float values[5];
    unsigned char unk_14[56];
    ScreenEffectNotice* notice;
};
struct ScreenEffectRecord {
    unsigned kind;
    unsigned elapsed;
    unsigned active;
};
// 7252A0 and 72A900 visit five records/slots. Indexed entry points reject
// selectors outside these physical arrays.
struct ScreenEffectRuntimePrefix {
    unsigned char unk_00[4];
    ScreenEffectRecord records[5];
    ScreenEffectSlot slots[5];
    unsigned counters[5];
    float accumulator;
};
// 725410/7254F0 reload the signed count, capped by the physical three entries.
// Bases +4/+10/+100 and adapters 72AA30/72AA50 establish a 0x10C record.
struct PaletteEffectRuntimePrefix {
    int count;
    unsigned indices[3];
    ScreenEffectSlot effects[3];
    unsigned kinds[3];
};
static_assert(sizeof(ScreenEffectSlot) == 0x50);
static_assert(offsetof(ScreenEffectSlot, notice) == 0x4c);
static_assert(sizeof(ScreenEffectRecord) == 0x0c);
static_assert(offsetof(ScreenEffectRuntimePrefix, records) == 4);
static_assert(offsetof(ScreenEffectRuntimePrefix, slots) == 0x40);
static_assert(offsetof(ScreenEffectRuntimePrefix, counters) == 0x1d0);
static_assert(offsetof(ScreenEffectRuntimePrefix, accumulator) == 0x1e4);
static_assert(sizeof(ScreenEffectRuntimePrefix) == 0x1e8);
static_assert(offsetof(PaletteEffectRuntimePrefix, indices) == 4);
static_assert(offsetof(PaletteEffectRuntimePrefix, effects) == 0x10);
static_assert(offsetof(PaletteEffectRuntimePrefix, kinds) == 0x100);
static_assert(sizeof(PaletteEffectRuntimePrefix) == 0x10c);
}  // namespace nfs::world
