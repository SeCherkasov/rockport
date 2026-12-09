#include "game/world/spatial/wgrid.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void HeapFree(void* block); }
namespace nfs::stl { void NFS_THISCALL ElementFree_77d470(void* self); }

namespace nfs::world {
namespace {

// These are representation accesses, not a second grid or cell layout.
template <class T>
T Read(const void* base, unsigned offset = 0) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

void* CurrentGrid() {
    return ::nfs::world::PublishedWGrid().activeGrid;
}

struct GridShutdown {
    void* grid;

    void DrainCells() {
        // Preserve the signed product and reread its operands at each loop head.
        for (int index = 0;
             index < Read<int>(grid, 0x1c) * Read<int>(grid, 0x18); ++index) {
            void** const cell = Read<void***>(grid, 0x20)[index];
            if (cell != nullptr) {
                void* const list = Read<void*>(cell);
                if (list != nullptr) {
                    stl::ElementFree_77d470(list);
                    memory::FastMem::Global().Free(list, 0x0cu, nullptr);
                }
                // Retain the incoming cell through both callbacks. The table
                // and then the next loop's grid come from separate fresh roots.
                StoreWord<void*>(cell, 0, nullptr);
                void** const currentTable = Read<void**>(CurrentGrid(), 0x20);
                StoreWord<void*>(currentTable + index, 0, nullptr);
                grid = CurrentGrid();
            }
        }
    }

    void ReleaseStorage() {
        memory::HeapFree(Read<void*>(grid, 0x20));
        memory::runtime::Release(grid);
        volatile auto& publication = PublishedWGrid();
        publication.activeGrid = nullptr;
        publication.sourceChunk = nullptr;
    }
};

} // namespace

// WGrid::Shutdown, 7816F0: drain the cell lists before releasing their storage.
void WGrid::Shutdown() {
    GridShutdown shutdown{CurrentGrid()};
    if (shutdown.grid == nullptr) {
        static_cast<void* volatile&>(PublishedWGrid().sourceChunk) = nullptr;
        return;
    }
    shutdown.DrainCells();
    shutdown.ReleaseStorage();
}

} // namespace nfs::world

NFS_BIND_CODE(0x007816f0, nfs::world::WGrid::Shutdown);
NFS_DIAGNOSTIC_CODE(0x007816f0, nfs::world::WGrid::Shutdown);
