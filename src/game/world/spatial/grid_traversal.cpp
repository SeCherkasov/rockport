#include "game/world/spatial/grid_traversal.h"
#include "game/world/spatial/grid_queries.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/rounding.h"
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace nfs::world {
namespace {
template <class T> T At(const void* p, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset, sizeof value);
    return value;
}
template <class Real> Real Root(float value) { return Real(nfs::SquareRoot(math::Calculation(value))); }
template <class Real> Real Unsigned(int value) { return Real(static_cast<unsigned>(value)); }
template <class Real> int Cell(const void* grid, Real offset) {
    const int whole = math::IntegerConversion::ToInt32(offset);
    return math::IntegerConversion::ToInt32(Real(whole) * At<float>(grid, 0x14));
}
bool Outside(const void* grid, int column, int row) {
    return column < 0 || column >= At<int>(grid, 0x1c) || row < 0 || row >= At<int>(grid, 0x18);
}
template <class Real> Real Edge(const void* grid, bool toward, unsigned count, unsigned origin) {
    return toward ? Real(At<unsigned>(grid, count)) * At<float>(grid, 0x10) + At<float>(grid, origin) -
                        0x1.99999ap-4f
                  : Real(At<float>(grid, origin)) + 0x1.99999ap-4f;
}
template <class Real> float Boundary(const void* grid, float start, bool forward) {
    const double scaled = Real(start) * At<float>(grid, 0x14);
    const Real whole = forward ? math::RoundUp(scaled) : math::RoundDown(scaled);
    return whole * At<float>(grid, 0x10);
}
void Overflow(const float* segment, GridCellList& cells, const GridTraversalContext& context) {
    GridCellList{}.swap(cells);
    CollectGridAroundPoint(context.activeGrid, segment, 1.0f, cells);
}
template <class Real>
void Segment(const void* grid, const float* segment, GridCellList& cells,
             const GridTraversalContext& context) {
    float startX = segment[0];
    float startZ = segment[2];
    const float endX = segment[4];
    float endZ = segment[6];
    // fstp at 0x0077AEAF and 0x0077AEBB.
    volatile float deltaXSlot = static_cast<Real>(endX) - startX;
    volatile float deltaZSlot = static_cast<Real>(endZ) - startZ;
    float deltaX = deltaXSlot;
    float deltaZ = deltaZSlot;
    int startColumn = Cell<Real>(grid, static_cast<Real>(startX) - At<float>(grid, 0x0));
    int startRow = Cell<Real>(grid, static_cast<Real>(startZ) - At<float>(grid, 0x8));
    const bool startOut = Outside(grid, startColumn, startRow);
    int endColumn = Cell<Real>(grid, static_cast<Real>(endX) - At<float>(grid, 0x0));
    int endRow = Cell<Real>(grid, static_cast<Real>(endZ) - At<float>(grid, 0x8));
    const bool endOut = Outside(grid, endColumn, endRow);
    // Mask 0x5 with jp: only a size strictly under the floor is replaced.
    if (std::abs(deltaX) < 0x1.99999ap-5f) {
        deltaX = 0x1.99999ap-5f;
    }
    if (std::abs(deltaZ) < 0x1.99999ap-5f) {
        deltaZ = 0x1.99999ap-5f;
    }
    if (startOut) {
        if (endOut) {
            return;
        }
        // The start is pulled back onto the grid from the end.
        const float backX = -deltaX;
        const float backZ = -deltaZ;
        // fstp at 0x0077B003.
        volatile float edgeXSlot = Edge<Real>(grid, backX > 0.0f, 0x1c, 0x0);
        const float edgeX = edgeXSlot;
        const Real edgeZ = Edge<Real>(grid, backZ > 0.0f, 0x18, 0x8);
        const Real acrossX = (static_cast<Real>(edgeX) - endX) / backX;
        // fst at 0x0077B04B, fstp at 0x0077B058.
        volatile float acrossXSlot = acrossX;
        volatile float acrossZSlot = (edgeZ - endZ) / backZ;
        const float acrossZ = acrossZSlot;
        if (acrossX < acrossZ) {
            startX = edgeX;
            startZ = static_cast<Real>(acrossXSlot) * backZ + endZ;
        } else {
            startX = static_cast<Real>(acrossZ) * backX + endX;
            startZ = edgeZ;
        }
        startColumn = Cell<Real>(grid, static_cast<Real>(startX) - At<float>(grid, 0x0));
        startRow = Cell<Real>(grid, static_cast<Real>(startZ) - At<float>(grid, 0x8));
    } else if (endOut) {
        // The end is pulled back onto the grid from the start.
        const Real edgeX = Edge<Real>(grid, deltaX > 0.0f, 0x1c, 0x0);
        // fstp at 0x0077B14C.
        volatile float edgeZSlot = Edge<Real>(grid, deltaZ > 0.0f, 0x18, 0x8);
        const float edgeZ = edgeZSlot;
        const Real acrossX = (edgeX - startX) / deltaX;
        // fst at 0x0077B158, fstp at 0x0077B166.
        volatile float acrossXSlot = acrossX;
        volatile float acrossZSlot = (static_cast<Real>(edgeZ) - startZ) / deltaZ;
        const float acrossZ = acrossZSlot;
        Real columnX;
        if (acrossX < acrossZ) {
            endZ = static_cast<Real>(acrossXSlot) * deltaZ + startZ;
            columnX = edgeX;
        } else {
            endZ = edgeZ;
            columnX = static_cast<Real>(acrossZ) * deltaX + startX;
        }
        endColumn = Cell<Real>(grid, columnX - At<float>(grid, 0x0));
        endRow = Cell<Real>(grid, static_cast<Real>(endZ) - At<float>(grid, 0x8));
    }
    cells.push_back(At<int>(grid, 0x1c) * startRow + startColumn);
    int taken = 1;
    const Real length = Root<Real>(
        static_cast<float>(static_cast<Real>(deltaZ) * deltaZ + static_cast<Real>(deltaX) * deltaX));
    // fst at 0x0077B23B.
    volatile float lengthSlot = length;
    // Mask 0x41 with jp: "not longer than a cell" takes equal too.
    if (length <= At<float>(grid, 0x10)) {
        if (startColumn == endColumn && startRow == endRow) {
            return;
        }
        if (startColumn == endColumn || startRow == endRow) {
            cells.push_back(At<int>(grid, 0x1c) * endRow + endColumn);
            return;
        }
    }
    const Real inverse = static_cast<Real>(1.0f) / lengthSlot;
    float atX = startX;
    float atZ = startZ;
    int column = startColumn;
    int row = startRow;
    // fstp at 0x0077B287, fst at 0x0077B28F.
    volatile float unitXSlot = deltaX * inverse;
    const Real unitZ = inverse * deltaZ;
    volatile float unitZSlot = unitZ;
    const float unitX = unitXSlot;
    const Real sizeX = unitX < 0.0f ? -unitX : unitX;
    // fstp at 0x0077B2A8 and 0x0077B34B.
    volatile float stepXSlot = 10000.0f;
    if (sizeX >= 0x1.a36e2ep-14f) {
        stepXSlot = static_cast<Real>(1.0f) / unitX;
    }
    const Real sizeZ = unitZ < 0.0L ? -unitZ : unitZ;
    volatile float stepZSlot = 10000.0f;
    if (sizeZ >= 0x1.a36e2ep-14f) {
        stepZSlot = static_cast<Real>(1.0f) / unitZ;
    }
    // Mask 0x1 with jne: a NaN runs backward.
    const bool forwardX = unitX >= 0.0f;
    const bool forwardZ = unitZ >= 0.0L;
    float boundaryX = Boundary<Real>(grid, startX, forwardX);
    float boundaryZ = Boundary<Real>(grid, startZ, forwardZ);
    if (startColumn != endColumn) {
        do {
            if (row == endRow) {
                // 0x0077B55F: only columns remain.
                if (column == endColumn) {
                    return;
                }
                if (forwardX) {
                    for (++column; column <= endColumn; ++column) {
                        cells.push_back(At<int>(grid, 0x1c) * row + column);
                        if (++taken > context.maximumSegmentCells) {
                            Overflow(segment, cells, context);
                            return;
                        }
                    }
                } else {
                    for (--column; column >= endColumn; --column) {
                        cells.push_back(At<int>(grid, 0x1c) * row + column);
                        if (++taken > context.maximumSegmentCells) {
                            Overflow(segment, cells, context);
                            return;
                        }
                    }
                }
                return;
            }
            const Real untilX = (static_cast<Real>(boundaryX) - atX) * stepXSlot;
            // fstp at 0x0077B422.
            volatile float untilZSlot = (static_cast<Real>(boundaryZ) - atZ) * stepZSlot;
            const float untilZ = untilZSlot;
            if (untilX < untilZ) {
                atZ = untilX * unitZSlot + atZ;
                atX = boundaryX;
                if (forwardX) {
                    boundaryX = static_cast<Real>(boundaryX) + At<float>(grid, 0x10);
                    ++column;
                } else {
                    boundaryX = static_cast<Real>(boundaryX) - At<float>(grid, 0x10);
                    --column;
                }
            } else {
                atX = static_cast<Real>(untilZ) * unitX + atX;
                atZ = boundaryZ;
                if (forwardZ) {
                    boundaryZ = static_cast<Real>(boundaryZ) + At<float>(grid, 0x10);
                    ++row;
                } else {
                    boundaryZ = static_cast<Real>(boundaryZ) - At<float>(grid, 0x10);
                    --row;
                }
            }
            cells.push_back(At<int>(grid, 0x1c) * row + column);
            if (++taken > context.maximumSegmentCells) {
                Overflow(segment, cells, context);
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
            cells.push_back(index);
            if (++taken > context.maximumSegmentCells) {
                Overflow(segment, cells, context);
                return;
            }
        }
    } else {
        for (--row; row >= endRow; --row) {
            int index = At<int>(grid, 0x1c) * row + column;
            cells.push_back(index);
            if (++taken > context.maximumSegmentCells) {
                Overflow(segment, cells, context);
                return;
            }
        }
    }
}
template <class Real>
void Annulus(const void* self, const float* point, float inner, float outer, GridCellList& cells) {
    volatile float slot = outer * outer;
    const float outerSquared = slot;
    slot = inner * inner;
    const float innerSquared = slot;

    const int reach = ::nfs::math::IntegerConversion::ToInt32(Real(outer) * At<float>(self, 0x14));

    int row = 0;
    int column = 0;
    GridRowColumn(self, point, &row, &column);

    slot = point[0] - (Unsigned<Real>(column) * At<float>(self, 0x10) + At<float>(self, 0x00));
    const float offsetX = slot;

    const int firstColumn = column - reach;
    const int lastColumn = column + reach;
    const int firstRow = row - reach;
    const int lastRow = row + reach;

    slot = (At<float>(self, 0x10) * 0.5f - outer) -
           (point[2] - (Unsigned<Real>(row) * At<float>(self, 0x10) + At<float>(self, 0x08)));
    float down = slot;

    if (static_cast<unsigned>(firstRow) > static_cast<unsigned>(lastRow)) {
        return;
    }

    for (int line = firstRow;;) {
        slot = (At<float>(self, 0x10) * 0.5f - outer) - offsetX;
        float across = slot;
        slot = down * down;
        const float downSquared = slot;

        if (static_cast<unsigned>(firstColumn) <= static_cast<unsigned>(lastColumn)) {
            for (int cell = firstColumn;;) {
                const Real distance = Real(across) * across + downSquared;
                if (distance < outerSquared && distance > innerSquared && line >= 0 &&
                    static_cast<unsigned>(line) < At<unsigned>(self, 0x18) && cell >= 0 &&
                    static_cast<unsigned>(cell) < At<unsigned>(self, 0x1c)) {
                    const int index = static_cast<int>(At<unsigned>(self, 0x1c)) * line + cell;

                    cells.push_back(index);
                }

                ++cell;
                slot = across + At<float>(self, 0x10);
                across = slot;
                if (static_cast<unsigned>(cell) > static_cast<unsigned>(lastColumn)) {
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
unsigned Clamp(unsigned value, unsigned limit) {
    return value < limit ? value : value >= 0x7fffffffu ? 0u : limit - 1u;
}
} // namespace
void CollectGridBox(const void* grid, const float* corners, GridCellList& cells) {
    int row0, column0, row1, column1;
    GridRowColumn(grid, corners, &row0, &column0);
    GridRowColumn(grid, corners + 4, &row1, &column1);
    unsigned firstRow = static_cast<unsigned>(row0), lastRow = static_cast<unsigned>(row1);
    unsigned firstColumn = static_cast<unsigned>(column0), lastColumn = static_cast<unsigned>(column1);
    if (firstRow > lastRow)
        std::swap(firstRow, lastRow);
    if (firstColumn > lastColumn)
        std::swap(firstColumn, lastColumn);
    if (lastRow - firstRow > 20u)
        lastRow = firstRow;
    if (lastColumn - firstColumn > 20u)
        lastColumn = firstColumn;
    const unsigned columns = At<unsigned>(grid, 0x1c), rows = At<unsigned>(grid, 0x18);
    firstColumn = Clamp(firstColumn, columns);
    firstRow = Clamp(firstRow, rows);
    lastColumn = Clamp(lastColumn, columns);
    lastRow = Clamp(lastRow, rows);
    if (firstColumn > lastColumn || firstRow > lastRow)
        return;
    for (unsigned column = firstColumn;; ++column) {
        for (unsigned row = firstRow;; ++row) {
            cells.push_back(std::bit_cast<int>(At<unsigned>(grid, 0x1c) * row + column));
            if (row == lastRow)
                break;
        }
        if (column == lastColumn)
            break;
    }
}
void CollectGridAroundPoint(const void* grid, const float* point, float radius, GridCellList& cells) {
    math::WithPrecision([&]<class Real>() {
        float corners[8]{};
        corners[0] = Real(point[0]) - radius;
        corners[2] = Real(point[2]) - radius;
        corners[4] = Real(radius) + point[0];
        corners[6] = Real(radius) + point[2];
        CollectGridBox(grid, corners, cells);
    });
}
void CollectGridAnnulus(const void* grid, const float* point, float inner, float outer, GridCellList& cells) {
    math::WithPrecision([&]<class Real>() { Annulus<Real>(grid, point, inner, outer, cells); });
}
void CollectGridSegment(const void* grid, const float* segment, GridCellList& cells,
                        const GridTraversalContext& context) {
    math::WithPrecision([&]<class Real>() { Segment<Real>(grid, segment, cells, context); });
}
} // namespace nfs::world
