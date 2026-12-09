#include "game/world/spatial/wgrid.h"
#include "game/world/spatial/wgrid_publication.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* HeapAlloc(unsigned size, unsigned flags); }
namespace nfs::attrib { void WGrid_Init(void* block); }

namespace nfs::world {
namespace detail {
constinit WGridPublication wGridPublication{};
}  // namespace detail

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using Grid764340HeapFn = void*(unsigned size, unsigned flags);
} // namespace

// Keep the constructor's reciprocal chain and all raw bounds publications together.
WGrid* NFS_THISCALL WGrid::Initialize(WGrid* self, const unsigned* bounds,
                                     int columns, int rows, unsigned size_bits) {
    auto* const wgrid = self;
    float size;
    __builtin_memcpy(&size, &size_bits, sizeof size);
    const float reciprocal = static_cast<float>(
        static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / size);
    At<unsigned>(self, 0x0) = bounds[0];
    wgrid->field_4 = bounds[1];
    At<unsigned>(self, 0x8) = bounds[2];
    wgrid->field_c = bounds[3];
    At<int>(self, 0x18) = columns;
    wgrid->field_10 = size_bits;
    At<int>(self, 0x1c) = rows;
    wgrid->field_14 = reciprocal;
    // Original IMUL keeps only the low DWORD; JLE reads that word as signed.
    const unsigned cells_bits =
        static_cast<unsigned>(columns) * static_cast<unsigned>(rows);
    const int cells = __builtin_bit_cast(int, cells_bits);
    void* const table = ::nfs::Named<Grid764340HeapFn>(&::nfs::memory::HeapAlloc)(
        cells_bits * 4u, 0u);
    wgrid->field_20 = table;
    if (cells > 0) {
        ::nfs::FillWords(table, 0u, static_cast<unsigned>(cells));
    }
    return self;
}

void WGrid::Restart() {
    Shutdown();
    // Sample the block only after shutdown completes.
    attrib::WGrid_Init(::nfs::world::PublishedWGrid().sourceChunk);
}

} // namespace nfs::world

NFS_BIND_CODE(0x00764340, nfs::world::WGrid::Initialize);
NFS_DIAGNOSTIC_CODE(0x00764340, nfs::world::WGrid::Initialize);
NFS_BIND_CODE(0x00781790, nfs::world::WGrid::Restart);
NFS_DIAGNOSTIC_CODE(0x00781790, nfs::world::WGrid::Restart);
