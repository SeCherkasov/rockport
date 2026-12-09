#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/memory/pools/slotpool.h"

namespace nfs::frontend {
// Only the intrusive prefix is established; payload and full allocation size vary.
struct ScreenLayerRecord {
    ScreenLayerRecord* next;
    ScreenLayerRecord* previous;
};
static_assert(offsetof(ScreenLayerRecord, next) == 0);
static_assert(offsetof(ScreenLayerRecord, previous) == 4);
static_assert(sizeof(ScreenLayerRecord) == 8);

// Borrows the ring and owns return of its detached records to the screen pools.
class ScreenLayerRecords {
public:
    static unsigned Release(ScreenLayerRecord* record);
    static unsigned Drain(ScreenLayerRecord* head, unsigned incomingReply);
private:
    static void Detach(ScreenLayerRecord* record);
    static memory::SlotPool* Primary();
    static memory::SlotPool* Spare();
    static unsigned ReleaseTo(memory::SlotPool* pool, ScreenLayerRecord* record);
    static unsigned RetireEmptySpare();
};
namespace screen_layer_entries {
unsigned Release(void* record) asm("nfs_screen_layer_release");
__attribute__((naked)) unsigned NFS_THISCALL Drain(void* head) asm("nfs_screen_layer_drain");
__attribute__((naked, noipa)) unsigned NFS_THISCALL DrainFromScreen(void* screen);
unsigned DrainBody(ScreenLayerRecord* head, unsigned incomingReply) asm("nfs_screen_layer_drain_body");
void* NFS_THISCALL Delete(void* record, unsigned flags);
}
}  // namespace nfs::frontend
