#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep04 {
void NFS_THISCALL WGrid_GetRowCol(void* self, const float* point, int* out_a, int* out_b);
}  // namespace nfs::sweep04



// 0x007738B0. Collect the cells of the grid whose centres fall inside the ring
// between two radii around a point, and append each one's linear index to a
// growable array of words.
//
// thiscall, four stack arguments, `ret 0x10`. No caller in the image.
//
// The grid is the one 0x00763690 -- ours, world/wgridgetrowcol.cpp -- reads:
// its origin at +0x00 and +0x08, the cell size at +0x10, its reciprocal at
// +0x14, the number of rows at +0x18 and of columns at +0x1C. 0x00763690 is
// handed the point and two out-slots, and it answers the column in the second
// and the row in the first -- which is why the row lands in the caller's own
// second argument slot, overwriting the inner radius that was read out of it
// two instructions after entry.
//
// The four arguments are the point (three floats), the inner radius, the outer
// radius and the array. The array's shape is the one src/game/array/grow.cpp
// knows: table at +0x00, words at +0x04, room at +0x08, count at +0x0C; when
// the count has caught up with the room, slot +0x0C of the table is asked for
// the next room and 0x0041B250 -- ours -- makes it.
//
// The span of rows and of columns is the cell the point sits in, give or take
// the outer radius turned into whole cells through the original's own _ftol.
// Both spans are walked with unsigned comparisons (`ja` at 0x0077395C and
// 0x00773995, `jbe` at 0x00773A2E and 0x00773A46), so a span whose low end
// came out negative is not walked at all rather than being clipped -- and the
// per-cell tests below then make the clipping unnecessary.
//
// Inside, the distance from the point to the cell's centre is carried as two
// running floats rather than recomputed: the column one steps by one cell
// across the row, the row one by one cell down the grid, and each is written
// back through a float slot every step (`fstp DWORD PTR [esp+0x34]` at
// 0x00773A2A and `[esp+0x30]` at 0x00773A42), so both are rounded and neither
// keeps the width the coprocessor would otherwise hold.
//
// The two ring tests are read off the disassembler: `test ah,0x5` with `jp` at
// 0x007739B5 is `!(distance < outer^2)`, and `test ah,0x41` with `jne` at
// 0x007739C0 leaves only "greater" falling through, so the ring is open at
// both ends and an unordered answer is thrown out at either.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// 0x00763690, ours: world/wgridgetrowcol.cpp. The third argument is the row and
// the fourth the column.
using CellFn = void NFS_THISCALL(void* self, const float* point, int* row,
                                 int* column);

// 0x0041B250, ours: array/grow.cpp.
using ReserveFn = void NFS_THISCALL(void* array, unsigned room);

// Slot +0x0C of the array's own table: `mov edx,[edi]; call [edx+0xc]` with
// the object in ecx -- two dereferences, a real vtable.
using RoomFn = unsigned NFS_THISCALL(void* array, unsigned wanted);


// `fild` and, when the word read as signed was negative, one 2^32 on top:
// the coprocessor's way of reading the word as unsigned.
long double Unsigned(int value) {
    long double wide = value;
    if (value < 0) {
        wide += Global<const float>(NFS_AT(sharedUnsigned32WrapFloat));
    }
    return wide;
}

}  // namespace

void NFS_THISCALL CollectCellsInAnnulus_7738b0(void* self, const float* point,
                                               float inner, float outer,
                                               void* sink) {
    volatile float slot = outer * outer;
    const float outerSquared = slot;
    slot = inner * inner;
    const float innerSquared = slot;

    const int reach = ::nfs::math::IntegerConversion::ToInt32(Wide(outer) * At<float>(self, 0x14));

    int row = 0;
    int column = 0;
    ::nfs::Named<CellFn>(&::nfs::sweep04::WGrid_GetRowCol)(self, point, &row, &column);

    slot = point[0] -
           (Unsigned(column) * At<float>(self, 0x10) + At<float>(self, 0x00));
    const float offsetX = slot;

    const int firstColumn = column - reach;
    const int lastColumn = column + reach;
    const int firstRow = row - reach;
    const int lastRow = row + reach;

    slot = (At<float>(self, 0x10) * Global<const float>(NFS_AT(sharedGeneralHalf)) - outer) -
           (point[2] - (Unsigned(row) * At<float>(self, 0x10) +
                        At<float>(self, 0x08)));
    float down = slot;

    if (static_cast<unsigned>(firstRow) > static_cast<unsigned>(lastRow)) {
        return;
    }

    for (int line = firstRow;;) {
        slot = (At<float>(self, 0x10) * Global<const float>(NFS_AT(sharedGeneralHalf)) -
                outer) -
               offsetX;
        float across = slot;
        slot = down * down;
        const float downSquared = slot;

        if (static_cast<unsigned>(firstColumn) <=
            static_cast<unsigned>(lastColumn)) {
            for (int cell = firstColumn;;) {
                const long double distance =
                    Wide(across) * across + downSquared;
                if (distance < outerSquared && distance > innerSquared &&
                    line >= 0 &&
                    static_cast<unsigned>(line) < At<unsigned>(self, 0x18) &&
                    cell >= 0 &&
                    static_cast<unsigned>(cell) < At<unsigned>(self, 0x1c)) {
                    const int index =
                        static_cast<int>(At<unsigned>(self, 0x1c)) * line +
                        cell;

                    const unsigned held = At<unsigned>(sink, 0x0c);
                    if (held >= At<unsigned>(sink, 0x08)) {
                        const unsigned room =
                            At<RoomFn*>(At<void*>(sink, 0x00), 0x0c)(sink,
                                                                     held + 1u);
                        ::nfs::CodeAt<ReserveFn>(0x0041b250u)(sink, room);
                    }

                    int* const place =
                        At<int*>(sink, 0x04) + At<unsigned>(sink, 0x0c);
                    if (place != nullptr) {
                        *place = index;
                    }
                    At<unsigned>(sink, 0x0c) = At<unsigned>(sink, 0x0c) + 1u;
                }

                ++cell;
                slot = across + At<float>(self, 0x10);
                across = slot;
                if (static_cast<unsigned>(cell) >
                    static_cast<unsigned>(lastColumn)) {
                    break;
                }
            }
        }

        ++line;
        slot = down + At<float>(self, 0x10);
        down = slot;
        if (static_cast<unsigned>(line) > static_cast<unsigned>(lastRow)) {
            return;
        }
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007738b0, nfs::world::CollectCellsInAnnulus_7738b0);
NFS_DIAGNOSTIC_CODE(0x007738b0, nfs::world::CollectCellsInAnnulus_7738b0);

#else
#include "game/world/spatial/grid_traversal.h"
namespace nfs::world {
void CollectCellsInAnnulus_7738b0(const void* grid,const float* point,float inner,float outer,GridCellList& cells) {
    CollectGridAnnulus(grid,point,inner,outer,cells);
}
}
#endif
