#include "game/array/road_array_tables.h"
#include "game/memory/pools/fast_memory.h"
#include "game/world/spatial/wgrid.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/memory/legacy/memory.h"
#include "game/world/spatial/wgridnode.h"
#include "game/world/spatial/managed_grid_updates.h"
#include "game/containers/linked_list.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void NFS_THISCALL ListIncsize(void* self, unsigned count); }
namespace nfs::world {
void NFS_THISCALL CollectCellsInBox_7736e0(void* self, const float* corners, void* sink);
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}

// 0x0042CBF0, ours: array/destroy.cpp.
using DestroyFn = void NFS_THISCALL(void* array);

constexpr auto kArrayVtable = NFS_DATA_LOCATION(roadCellArrayTable);

void* Grid() { return ::nfs::world::PublishedWGrid().activeGrid; }

// The array of cell indices as it stands in the frame: its table, its words,
// its room and its count.
void OpenCells(unsigned* cells) {
    cells[1] = 0u;
    cells[2] = 0u;
    cells[3] = 0u;
    cells[0] = NFS_LOCATION_ADDRESS(kArrayVtable);
}

// One end of one span brought inside the grid, the way world/cellbox.cpp
// makes it.
int Inside(int end, unsigned edge) {
    if (static_cast<unsigned>(end) < edge) {
        return end;
    }
    if (static_cast<unsigned>(end) < 0x7fffffffu) {
        return static_cast<int>(edge) - 1;
    }
    return 0;
}

// 0x00782D20 and 0x00782E20, the same eleven instructions twice over.
void* CellOf(void* grid, int index) {
    const unsigned columns = At<unsigned>(grid, 0x1c);
    const unsigned row = static_cast<unsigned>(index) / columns;
    const int column = static_cast<int>(static_cast<unsigned>(index) -
                                        columns * row);
    const int settled = Inside(column, columns);
    const int line = Inside(static_cast<int>(row), At<unsigned>(grid, 0x18));
    return At<void**>(grid, 0x20)[At<unsigned>(grid, 0x1c) *
                                      static_cast<unsigned>(line) +
                                  static_cast<unsigned>(settled)];
}

struct Links {
    Links* next;
    Links* prev;
};

struct Head {
    void* allocator;
    Links* head;
    unsigned size;
};

using IncsizeFn = void NFS_THISCALL(void* self, unsigned count);

constexpr auto kFastMem = NFS_DATA_LOCATION(fastMemoryPool);


// A borrowed four-word array header, explicitly released at each original exit.
// No destructor adds an unwind policy.
struct CellSpan {
    unsigned words[4];
    void Release() { ::nfs::CodeAt<DestroyFn>(0x0042cbf0u)(words); }
};

struct GridRelocation {
    const void* from;
    const void* to;
    int list;
    void* element;

    void DetachOldCells() {
        CellSpan cells;
        OpenCells(cells.words);
        WGrid::CollectCellsAroundPoint(static_cast<WGrid*>(Grid()),
            static_cast<const float*>(from), At<float>(from, 0xc), cells.words);

        const int taken = static_cast<int>(cells.words[3]);
        for (int index = 0; index < taken; ++index) {
            void* const node =
                CellOf(Grid(), reinterpret_cast<const int*>(cells.words[1])[index]);
            if (node != nullptr) {
                WGridNode::RemoveDynamic(static_cast<WGridNode*>(node), element,
                    reinterpret_cast<void*>(list));
            }
        }
        cells.Release();
    }

    void AttachNewCells() {
        CellSpan cells;
        OpenCells(cells.words);

        // The circle the element is entering, spread into the square around it.
        // The original builds these six words itself rather than calling
        // 0x0077AE20 a second time.
        float corners[8];
        corners[0] = At<float>(to, 0x0) - At<float>(to, 0xc);
        corners[1] = 0.0f;
        corners[2] = At<float>(to, 0x8) - At<float>(to, 0xc);
        corners[4] = At<float>(to, 0xc) + At<float>(to, 0x0);
        corners[5] = 0.0f;
        corners[6] = At<float>(to, 0xc) + At<float>(to, 0x8);
        CollectCellsInBox_7736e0(Grid(), corners, cells.words);

        const int taken = static_cast<int>(cells.words[3]);
        for (int index = 0; index < taken; ++index) {
            void* const node =
                CellOf(Grid(), reinterpret_cast<const int*>(cells.words[1])[index]);
            if (node == nullptr) {
                continue;
            }

            void** const held = reinterpret_cast<void**>(
                static_cast<unsigned char*>(node) + 0x14 +
                At<unsigned short>(node, 0xc + 2u * static_cast<unsigned>(list)));
            const int count =
                At<unsigned char>(node, 0x8 + static_cast<unsigned>(list));
            bool already = false;
            for (int seen = 0; seen < count; ++seen) {
                if (held[seen] == element) {
                    already = true;
                    break;
                }
            }
            if (!already) {
                WGridNode::AddDynamic(static_cast<WGridNode*>(node),
                    element, reinterpret_cast<void*>(list));
            }
        }
        cells.Release();
    }
};

} // namespace

// The six corner publications retain their original float expression widths.
void NFS_THISCALL WGrid::CollectCellsAroundPoint(
    WGrid* grid, const float* point, float radius, void* sink) {
    float corners[8];
    corners[0] = point[0] - radius;
    corners[1] = 0.0f;
    corners[2] = point[2] - radius;
    corners[4] = radius + point[0];
    corners[5] = 0.0f;
    corners[6] = radius + point[2];
    CollectCellsInBox_7736e0(grid, corners, sink);
}

// Lazily create the list, then publish a two-word member at its retained head.
void NFS_THISCALL WGridNode::AddDynamic(WGridNode* self, void* first, void* second) {
    Head** const held = reinterpret_cast<Head**>(self);
    if (*held == nullptr) {
        Head* const built = static_cast<Head*>(
            ::nfs::memory::FastMemAlloc(
                reinterpret_cast<::nfs::memory::FastMem*>(NFS_LOCATION_ADDRESS(kFastMem)), 0xcu, nullptr));
        if (built != nullptr) {
            built->head =
                static_cast<Links*>(::nfs::containers::NodeList::CreateSentinel(0x10u));
            built->size = 0u;
        }
        *held = built;
    }

    Head* const list = ::nfs::Opaque(*held);
    const void* const value[2] = {first, second};

    Links* const where = list->head;
    Links* const node = static_cast<Links*>(
        ::nfs::containers::NodeList::CreateWordNode(2u, where, where->prev, value));
    ::nfs::Named<IncsizeFn>(&::nfs::stl::ListIncsize)(list, 1u);
    where->prev = node;
    node->prev->next = node;
}

void NFS_THISCALL WGridNode::RemoveDynamic(WGridNode* self, void* first, void* second) {
    auto* const nodeObject = static_cast<::nfs::world::WGridNode*>(self);
    unsigned char* const container = nodeObject->field_0;
    if (container == nullptr) {
        return;
    }
    void* const head = At<void*>(container, 0x4);
    void* entry = At<void*>(head, 0x0);
    if (entry == head) {
        return;
    }
    while (At<void*>(entry, 0x8) != first || At<void*>(entry, 0xc) != second) {
        entry = At<void*>(entry, 0x0);
        if (entry == head) {
            return;
        }
    }
    if (entry == At<void*>(container, 0x4)) {
        return;
    }
    At<void*>(At<void*>(entry, 0x4), 0x0) = At<void*>(entry, 0x0);
    At<void*>(At<void*>(entry, 0x0), 0x4) = At<void*>(entry, 0x4);
    ::nfs::memory::FastMemFree(
        ::nfs::memory::kFastMem, entry, 0x10u, nullptr);
    --At<int>(container, 0x8);
}

void ManagedGridUpdates::RelocateElement(
    const void* from, const void* to, int list, void* element) {
    GridRelocation relocation{from, to, list, element};
    if (from != nullptr) relocation.DetachOldCells();
    if (to == nullptr) return;
    relocation.AttachNewCells();
}

} // namespace nfs::world

NFS_BIND_CODE(0x0077ae20, nfs::world::WGrid::CollectCellsAroundPoint);
NFS_DIAGNOSTIC_CODE(0x0077ae20, nfs::world::WGrid::CollectCellsAroundPoint);
NFS_BIND_CODE(0x00782b30, nfs::world::WGridNode::AddDynamic);
NFS_DIAGNOSTIC_CODE(0x00782b30, nfs::world::WGridNode::AddDynamic);
NFS_BIND_CODE(0x0077a680, nfs::world::WGridNode::RemoveDynamic);
NFS_DIAGNOSTIC_CODE(0x0077a680, nfs::world::WGridNode::RemoveDynamic);
NFS_BIND_CODE(0x00782cb0, nfs::world::ManagedGridUpdates::RelocateElement);
NFS_DIAGNOSTIC_CODE(0x00782cb0, nfs::world::ManagedGridUpdates::RelocateElement);
