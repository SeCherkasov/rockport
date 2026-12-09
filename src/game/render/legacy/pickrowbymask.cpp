#include "core/hook.h"
#include "core/opaque.h"

#include <cstddef>
#include <cstdint>

// PickRowByMask, zPlatform.obj.

namespace nfs::render {
namespace {
struct ShaderMaskRow {
    std::uint32_t mask;
    std::int32_t result;
    std::uint32_t unk_08;
};
using ShaderMaskTable = ShaderMaskRow[7];
static_assert(offsetof(ShaderMaskRow, result) == 4);
static_assert(sizeof(ShaderMaskRow) == 0xc);
static_assert(sizeof(ShaderMaskTable) == 0x54);


constexpr ShaderMaskTable kShaderMaskRows = {
    {0x00000001u, 2, 0u},
    {0x00000040u, 1, 0u},
    {0x00000002u, 5, 0u},
    {0x00000008u, 6, 0u},
    {0x00000080u, 4, 0u},
    {0x00020000u, 3, 0u},
    {0x00000000u, 0, 0u},
};

const ShaderMaskTable& ShaderMaskRows() {
    return *::nfs::Opaque(&kShaderMaskRows);
}
}  // namespace

// 0x006C5720. Seven rows of twelve bytes from 0x008FACD0. The row answered is
// the first whose first word either meets the mask or is empty, and the answer
// is that row's second word. No row leaves minus one.
int PickRowByMask_6c5720(unsigned mask) {
    for (const auto& row : ShaderMaskRows()) {
        const unsigned bits = row.mask;
        if ((mask & bits) != 0u || bits == 0u) {
            return row.result;
        }
    }
    return -1;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c5720, nfs::render::PickRowByMask_6c5720);
NFS_DIAGNOSTIC_CODE(0x006c5720, nfs::render::PickRowByMask_6c5720);
