#include "game/world/spatial/grid_queries.h"
#include "game/math/calculation.h"
#include "game/math/scalar/integer_conversion.h"
#include <cstdint>
#include <cstring>
#include <bit>

namespace nfs::world {
namespace {
template <class T> T Read(const void* p, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset, sizeof value);
    return value;
}
template <class Real> void RowColumn(const void* grid, const float* point, int* row, int* column) {
    const Real x = (Real(point[0]) - Read<float>(grid, 0)) * Read<float>(grid, 20);
    *column = math::IntegerConversion::ToInt32(x);
    const Real z = (Real(point[2]) - Read<float>(grid, 8)) * Read<float>(grid, 20);
    *row = math::IntegerConversion::ToInt32(z);
    const auto clamp = [](int* value, std::uint32_t limit) {
        const auto raw = static_cast<std::uint32_t>(*value);
        if (raw >= limit)
            *value = raw >= 0x7fffffffu ? 0 : std::bit_cast<int>(limit - 1u);
    };
    clamp(column, Read<std::uint32_t>(grid, 28));
    clamp(row, Read<std::uint32_t>(grid, 24));
}
template <class Real> unsigned Contains(const int* corner, const float* point, int level) {
    const int x = static_cast<int>(math::IntegerConversion::ToInt64(Real(point[0]) * Real(0x1.99999ap-3f)));
    const int y = static_cast<int>(math::IntegerConversion::ToInt64(Real(point[1]) * Real(0x1.99999ap-3f)));
    const int z = static_cast<int>(math::IntegerConversion::ToInt64(Real(point[2]) * Real(0x1.99999ap-3f)));
    const std::uint32_t half = 1u << (static_cast<unsigned>(level) & 31u);
    const std::uint32_t spread = (std::uint32_t(corner[1]) - std::uint32_t(y) + half) |
                                 (std::uint32_t(corner[2]) - std::uint32_t(z) + half) |
                                 (std::uint32_t(corner[0]) - std::uint32_t(x) + half);
    return (std::bit_cast<std::int32_t>(spread) >> ((static_cast<unsigned>(level) + 1u) & 31u)) == 0 ? 1u
                                                                                                     : 0u;
}
} // namespace
void GridRowColumn(const void* grid, const float* point, int* row, int* column) {
    math::WithPrecision([&]<class Real>() { RowColumn<Real>(grid, point, row, column); });
}
unsigned GridCellContains(const int* corner, const float* point, int level) {
    return math::WithPrecision([&]<class Real>() { return Contains<Real>(corner, point, level); });
}
} // namespace nfs::world
