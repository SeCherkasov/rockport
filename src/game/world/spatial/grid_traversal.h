#pragma once
#include <vector>

namespace nfs::world {
// Runtime publication is explicit: an overflow uses the active grid, which may
// differ from the grid traversed. The shipped segment limit starts at 100.
struct GridTraversalContext {
    const void* activeGrid;
    int maximumSegmentCells;
};
using GridCellList = std::vector<int>;
void CollectGridBox(const void* grid, const float* corners, GridCellList& cells);
void CollectGridAroundPoint(const void* grid, const float* point, float radius, GridCellList& cells);
void CollectGridAnnulus(const void* grid, const float* point, float inner, float outer, GridCellList& cells);
void CollectGridSegment(const void* grid, const float* segment, GridCellList& cells,
                        const GridTraversalContext& context);
#if !defined(__i386__)
void CollectCellsInBox_7736e0(const void* grid, const float* corners, GridCellList& cells);
void CollectCellsInAnnulus_7738b0(const void* grid, const float* point, float inner, float outer,
                                  GridCellList& cells);
void CollectSegmentCells_77ae80(const void* grid, const float* segment, GridCellList& cells,
                                const GridTraversalContext& context);
#endif
} // namespace nfs::world
