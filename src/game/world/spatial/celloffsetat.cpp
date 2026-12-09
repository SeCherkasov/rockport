#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// CellOffsetAt, TerrainHeightAt, zWorld.obj.

namespace nfs::math {
int NFS_THISCALL ProbeByteCellTree(const void* self, float across, float down);
int NFS_THISCALL ProbeWordCellTree(const void* self, float across, float down);
}  // namespace nfs::math

namespace nfs::sweep19 {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0074B5C0. Turns a point into an offset into the cell table: the byte tree
// at +0x18 answers first, the word tree at +0x1C second, and a table with
// neither answers cell zero. The cell index is scaled by the stride the
// descriptor at +0x08 keeps at +0x1C and biased by +0x14.
int NFS_THISCALL CellOffsetAt_74b5c0(void* self, float across, float down) {
    if (At<void*>(self, 0x18) != nullptr) {
        const int cell = ::nfs::math::ProbeByteCellTree(self, across, down);
        return At<int>(At<void*>(self, 0x8), 0x1c) * cell +
               At<int>(self, 0x14);
    }
    int cell = 0;
    if (At<void*>(self, 0x1c) != nullptr) {
        cell = ::nfs::math::ProbeWordCellTree(self, across, down);
    }
    return At<int>(At<void*>(self, 0x8), 0x1c) * cell + At<int>(self, 0x14);
}

// 0x00753AC0. The height of the terrain under a point, read out of the cell
// table at 0x009B0C48. 0x0073CA50 answers a reference height first; the cell
// offset is remembered at 0x009B0C54; the table's second plane (+0x10, +0x04)
// gives a ceiling and the first (+0x10, +0x00) the height itself. A reference
// above the ceiling, or no table at all, answers the global at 0x009B0A3C.
float TerrainHeightAt_753ac0(float across, float down) {
    const float reference =
        ::nfs::CodeAt<float(float, float)>(0x0073ca50u)(across, down);
    void* const table = NFS_OBJ(bss_009B0C3C, .field_0C);
    if (table == nullptr) {
        return NFS_OBJ(bss_009B0A3C);
    }
    const int offset = CellOffsetAt_74b5c0(table, across, down);
    reinterpret_cast<int&>(NFS_OBJ(bss_009B0C3C, .field_18_bits)) = offset;
    float ceiling = 0.0f;
    if (offset != 0) {
        const unsigned plane =
            At<unsigned>(At<void*>(table, 0x10), 0x4) +
            static_cast<unsigned>(offset);
        if (plane != 0u) {
            ceiling = Global<float>(plane);
        }
    }
    if (reference > ceiling) {
        return NFS_OBJ(bss_009B0A3C);
    }
    if (offset == 0) {
        return 0.0f;
    }
    const unsigned ground = At<unsigned>(At<void*>(table, 0x10), 0x0) +
                            static_cast<unsigned>(offset);
    if (ground == 0u) {
        return 0.0f;
    }
    return Global<float>(ground);
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x0074b5c0, nfs::sweep19::CellOffsetAt_74b5c0);
NFS_DIAGNOSTIC_CODE(0x0074b5c0, nfs::sweep19::CellOffsetAt_74b5c0);
NFS_BIND_CODE(0x00753ac0, nfs::sweep19::TerrainHeightAt_753ac0);
NFS_DIAGNOSTIC_CODE(0x00753ac0, nfs::sweep19::TerrainHeightAt_753ac0);
