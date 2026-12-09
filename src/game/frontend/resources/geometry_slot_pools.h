#pragma once

#include "game/memory/pools/slotpool.h"

namespace nfs::frontend {
// Owns publication of the two fixed geometry pools and creation of the spare
// polygon pool. ScreenLayerRecords owns returning polygon records and retiring
// an empty spare; its lifetime policy remains separate from primary teardown.
class GeometrySlotPools {
public:
    static memory::SlotPool* CreatePrimary();
    static void* DestroyPrimary();
    static void* AllocatePolygon();
    static void* AllocateRenderObject();
private:
    static memory::SlotPool* Open(unsigned stride, unsigned count, const char* name);
    static void CreatePolygonSpare();
    static memory::SlotPool* RenderObjects();
    static memory::SlotPool* Polygons();
    static memory::SlotPool* PolygonSpare();
};
}  // namespace nfs::frontend
