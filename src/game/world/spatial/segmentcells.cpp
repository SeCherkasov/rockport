#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/collision_numeric_operands.h"
#include "game/math/scalar/rounding.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/world/spatial/wgrid.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::array {
void NFS_THISCALL Release(void* self);
}  // namespace nfs::array



// CollectSegmentCells, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}



// 0x005C5E80 -- cdecl: fsqrt of one float, left wide. Ours.
using Root77ae80Fn = long double(float value);
// Slot +0xC of the array: the capacity to grow to. thiscall, one word.
using GrowTo77ae80Fn = unsigned NFS_THISCALL(void* array, unsigned wanted);
// 0x0041B250 -- thiscall, `ret 0x4`: reserve. Ours (array/grow.cpp).
using Reserve77ae80Fn = void NFS_THISCALL(void* array, unsigned capacity);
// 0x0041BBB0 -- thiscall, `ret 0x4`: add one word by reference. Ours.
using Add77ae80Fn = void NFS_THISCALL(void* array, const int* value);
// 0x00424C90 -- thiscall: empties and frees the array. Ours.
using Release77ae80Fn = void NFS_THISCALL(void* array);
// 0x0077AE20 -- thiscall on the grid, `ret 0xc`: the cells around a point.
// Ours (world/gridcells.cpp).

// A grid coordinate: the offset from the origin truncated, then times the
// reciprocal of the cell size at +0x14 and truncated again (two _ftol).
int Cell77ae80(void* grid, long double offset) {
    const int whole = ::nfs::math::IntegerConversion::ToInt32(offset);
    return ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(whole) *
                          At<float>(grid, 0x14));
}

// Signed tests against the columns at +0x1C and the rows at +0x18.
bool Outside77ae80(void* grid, int column, int row) {
    return column < 0 || column >= At<int>(grid, 0x1c) || row < 0 ||
           row >= At<int>(grid, 0x18);
}

// The grid's far edge on one axis, pulled in by the inset at 0x00890CD4,
// when the walk runs toward it, else the near edge pushed out by the same.
// The count is loaded as unsigned (fild and 2^32 when negative).
long double Edge77ae80(void* grid, bool toward, unsigned count,
                       unsigned origin) {
    if (toward) {
        return static_cast<long double>(At<unsigned>(grid, count)) *
                   At<float>(grid, 0x10) +
               At<float>(grid, origin) - NFS_OBJ(earlySharedFloat0p1);
    }
    return static_cast<long double>(At<float>(grid, origin)) +
           NFS_OBJ(earlySharedFloat0p1);
}

// The array's add, written out in place by the original: grow through
// slot +0xC and 0x0041B250 when full, store unless the slot is null, count.
void Push77ae80(void* array, int value) {
    unsigned count = At<unsigned>(array, 0xc);
    if (count >= At<unsigned>(array, 0x8)) {
        const unsigned wanted =
            Slot<GrowTo77ae80Fn>(array, 0xc)(array, count + 1);
        ::nfs::CodeAt<Reserve77ae80Fn>(0x0041b250u)(array, wanted);
        count = At<unsigned>(array, 0xc);
    }
    int* const slot =
        ::nfs::Opaque(At<int*>(array, 0x4) + count);
    if (slot != nullptr) {
        *slot = value;
    }
    At<unsigned>(array, 0xc) = At<unsigned>(array, 0xc) + 1;
}

// Too many cells: the array is emptied and the cells within one unit of
// the first point are taken instead.
void Overflow77ae80(const float* segment, void* array) {
    ::nfs::Named<Release77ae80Fn>(&::nfs::array::Release)(array);
    WGrid::CollectCellsAroundPoint(
        ::nfs::world::PublishedWGrid().activeGrid, segment, 1.0f, array);
}

// One boundary of the walk: the start coordinate in cells, rounded up when
// the walk runs forward and down when back, times the cell size.
float Boundary77ae80(void* grid, float start, bool forward) {
    const double scaled =
        static_cast<long double>(start) * At<float>(grid, 0x14);
    const long double whole =
        forward ? math::RoundUp(scaled)
                : math::RoundDown(scaled);
    return whole * At<float>(grid, 0x10);
}

}  // namespace


// 0x0077AE80, 2112 bytes. Collects into `array` the index (columns * row +
// column) of every grid cell the segment `segment` (x and z at +0/+8 and
// +0x10/+0x18) passes through. An end outside the grid is first clipped to
// its edge; both outside gives nothing. A segment no longer than a cell adds
// at most the other end's cell; otherwise the cells are walked boundary by
// boundary, and past the count at 0x00905D48 the array is emptied and the
// cells around the first point taken instead (0x0077AE20). The original's
// fst/fstp stand as volatile slots. thiscall, two words, `ret 0x8`.
void NFS_THISCALL CollectSegmentCells_77ae80(void* grid,
                                             const float* segment,
                                             void* array) {
    float startX = segment[0];
    float startZ = segment[2];
    const float endX = segment[4];
    float endZ = segment[6];
    // fstp at 0x0077AEAF and 0x0077AEBB.
    volatile float deltaXSlot = static_cast<long double>(endX) - startX;
    volatile float deltaZSlot = static_cast<long double>(endZ) - startZ;
    float deltaX = deltaXSlot;
    float deltaZ = deltaZSlot;
    int startColumn = Cell77ae80(
        grid, static_cast<long double>(startX) - At<float>(grid, 0x0));
    int startRow = Cell77ae80(
        grid, static_cast<long double>(startZ) - At<float>(grid, 0x8));
    const bool startOut = Outside77ae80(grid, startColumn, startRow);
    int endColumn = Cell77ae80(
        grid, static_cast<long double>(endX) - At<float>(grid, 0x0));
    int endRow = Cell77ae80(
        grid, static_cast<long double>(endZ) - At<float>(grid, 0x8));
    const bool endOut = Outside77ae80(grid, endColumn, endRow);
    // Mask 0x5 with jp: only a size strictly under the floor is replaced.
    if (__builtin_fabsl(deltaX) < NFS_OBJ(sharedFloatOneTwentieth)) {
        deltaX = 0.05f;
    }
    if (__builtin_fabsl(deltaZ) < NFS_OBJ(sharedFloatOneTwentieth)) {
        deltaZ = 0.05f;
    }
    if (startOut) {
        if (endOut) {
            return;
        }
        // The start is pulled back onto the grid from the end.
        const float backX = -deltaX;
        const float backZ = -deltaZ;
        // fstp at 0x0077B003.
        volatile float edgeXSlot =
            Edge77ae80(grid, backX > 0.0f, 0x1c, 0x0);
        const float edgeX = edgeXSlot;
        const long double edgeZ = Edge77ae80(grid, backZ > 0.0f, 0x18, 0x8);
        const long double acrossX =
            (static_cast<long double>(edgeX) - endX) / backX;
        // fst at 0x0077B04B, fstp at 0x0077B058.
        volatile float acrossXSlot = acrossX;
        volatile float acrossZSlot = (edgeZ - endZ) / backZ;
        const float acrossZ = acrossZSlot;
        if (acrossX < acrossZ) {
            startX = edgeX;
            startZ = static_cast<long double>(acrossXSlot) * backZ + endZ;
        } else {
            startX = static_cast<long double>(acrossZ) * backX + endX;
            startZ = edgeZ;
        }
        startColumn = Cell77ae80(
            grid, static_cast<long double>(startX) - At<float>(grid, 0x0));
        startRow = Cell77ae80(
            grid, static_cast<long double>(startZ) - At<float>(grid, 0x8));
    } else if (endOut) {
        // The end is pulled back onto the grid from the start.
        const long double edgeX = Edge77ae80(grid, deltaX > 0.0f, 0x1c, 0x0);
        // fstp at 0x0077B14C.
        volatile float edgeZSlot =
            Edge77ae80(grid, deltaZ > 0.0f, 0x18, 0x8);
        const float edgeZ = edgeZSlot;
        const long double acrossX = (edgeX - startX) / deltaX;
        // fst at 0x0077B158, fstp at 0x0077B166.
        volatile float acrossXSlot = acrossX;
        volatile float acrossZSlot =
            (static_cast<long double>(edgeZ) - startZ) / deltaZ;
        const float acrossZ = acrossZSlot;
        long double columnX;
        if (acrossX < acrossZ) {
            endZ = static_cast<long double>(acrossXSlot) * deltaZ + startZ;
            columnX = edgeX;
        } else {
            endZ = edgeZ;
            columnX = static_cast<long double>(acrossZ) * deltaX + startX;
        }
        endColumn = Cell77ae80(grid, columnX - At<float>(grid, 0x0));
        endRow = Cell77ae80(
            grid, static_cast<long double>(endZ) - At<float>(grid, 0x8));
    }
    Push77ae80(array, At<int>(grid, 0x1c) * startRow + startColumn);
    int taken = 1;
    const long double length = ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(
        static_cast<long double>(deltaZ) * deltaZ +
        static_cast<long double>(deltaX) * deltaX);
    // fst at 0x0077B23B.
    volatile float lengthSlot = length;
    // Mask 0x41 with jp: "not longer than a cell" takes equal too.
    if (length <= At<float>(grid, 0x10)) {
        if (startColumn == endColumn && startRow == endRow) {
            return;
        }
        if (startColumn == endColumn || startRow == endRow) {
            Push77ae80(array, At<int>(grid, 0x1c) * endRow + endColumn);
            return;
        }
    }
    const long double inverse =
        static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / lengthSlot;
    float atX = startX;
    float atZ = startZ;
    int column = startColumn;
    int row = startRow;
    // fstp at 0x0077B287, fst at 0x0077B28F.
    volatile float unitXSlot = deltaX * inverse;
    const long double unitZ = inverse * deltaZ;
    volatile float unitZSlot = unitZ;
    const float unitX = unitXSlot;
    const long double sizeX = unitX < 0.0f ? -unitX : unitX;
    // fstp at 0x0077B2A8 and 0x0077B34B.
    volatile float stepXSlot = 10000.0f;
    if (sizeX >= NFS_OBJ(sharedGeometryEpsilon)) {
        stepXSlot = static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) /
                    unitX;
    }
    const long double sizeZ = unitZ < 0.0L ? -unitZ : unitZ;
    volatile float stepZSlot = 10000.0f;
    if (sizeZ >= NFS_OBJ(sharedGeometryEpsilon)) {
        stepZSlot =
            static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / unitZ;
    }
    // Mask 0x1 with jne: a NaN runs backward.
    const bool forwardX = unitX >= 0.0f;
    const bool forwardZ = unitZ >= 0.0L;
    float boundaryX = Boundary77ae80(grid, startX, forwardX);
    float boundaryZ = Boundary77ae80(grid, startZ, forwardZ);
    if (startColumn != endColumn) {
        do {
            if (row == endRow) {
                // 0x0077B55F: only columns remain.
                if (column == endColumn) {
                    return;
                }
                if (forwardX) {
                    for (++column; column <= endColumn; ++column) {
                        Push77ae80(array,
                                   At<int>(grid, 0x1c) * row + column);
                        if (++taken > Global<int>(NFS_AT(data_00905D48))) {
                            Overflow77ae80(segment, array);
                            return;
                        }
                    }
                } else {
                    for (--column; column >= endColumn; --column) {
                        Push77ae80(array,
                                   At<int>(grid, 0x1c) * row + column);
                        if (++taken > Global<int>(NFS_AT(data_00905D48))) {
                            Overflow77ae80(segment, array);
                            return;
                        }
                    }
                }
                return;
            }
            const long double untilX =
                (static_cast<long double>(boundaryX) - atX) * stepXSlot;
            // fstp at 0x0077B422.
            volatile float untilZSlot =
                (static_cast<long double>(boundaryZ) - atZ) * stepZSlot;
            const float untilZ = untilZSlot;
            if (untilX < untilZ) {
                atZ = untilX * unitZSlot + atZ;
                atX = boundaryX;
                if (forwardX) {
                    boundaryX = static_cast<long double>(boundaryX) +
                                At<float>(grid, 0x10);
                    ++column;
                } else {
                    boundaryX = static_cast<long double>(boundaryX) -
                                At<float>(grid, 0x10);
                    --column;
                }
            } else {
                atX = static_cast<long double>(untilZ) * unitX + atX;
                atZ = boundaryZ;
                if (forwardZ) {
                    boundaryZ = static_cast<long double>(boundaryZ) +
                                At<float>(grid, 0x10);
                    ++row;
                } else {
                    boundaryZ = static_cast<long double>(boundaryZ) -
                                At<float>(grid, 0x10);
                    --row;
                }
            }
            Push77ae80(array, At<int>(grid, 0x1c) * row + column);
            if (++taken > Global<int>(NFS_AT(data_00905D48))) {
                Overflow77ae80(segment, array);
                return;
            }
        } while (column != endColumn);
    }
    // 0x0077B4FD: only rows remain, added through 0x0041BBB0.
    if (row == endRow) {
        return;
    }
    if (forwardZ) {
        for (++row; row <= endRow; ++row) {
            int index = At<int>(grid, 0x1c) * row + column;
            ::nfs::CodeAt<Add77ae80Fn>(0x0041bbb0u)(array, &index);
            if (++taken > Global<int>(NFS_AT(data_00905D48))) {
                Overflow77ae80(segment, array);
                return;
            }
        }
    } else {
        for (--row; row >= endRow; --row) {
            int index = At<int>(grid, 0x1c) * row + column;
            ::nfs::CodeAt<Add77ae80Fn>(0x0041bbb0u)(array, &index);
            if (++taken > Global<int>(NFS_AT(data_00905D48))) {
                Overflow77ae80(segment, array);
                return;
            }
        }
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0077ae80, nfs::world::CollectSegmentCells_77ae80);
NFS_DIAGNOSTIC_CODE(0x0077ae80, nfs::world::CollectSegmentCells_77ae80);

#else
#include "game/world/spatial/grid_traversal.h"
namespace nfs::world {
void CollectSegmentCells_77ae80(const void* grid,const float* segment,GridCellList& cells,const GridTraversalContext& context) {
    CollectGridSegment(grid,segment,cells,context);
}
}
#endif
