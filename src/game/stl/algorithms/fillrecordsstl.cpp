#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/stl/algorithms/fillrecords.h"

#include <cstdint>

namespace nfs::stl {

// 0x00425A80. Fill `count` consecutive 32-byte records with one 32-byte
// pattern. Test the raw address on every turn, including after 32-bit wrap.
// The cursor advances even when that turn's destination is null.
void* FillRecords_425a80(void* out, unsigned count, const void* source) {
    if (count == 0u) {
        return nullptr;
    }
    std::uintptr_t cursor = reinterpret_cast<std::uintptr_t>(out);
    for (unsigned left = count; left != 0u; --left) {
        if (cursor != 0u) {
            const unsigned* const from =
                static_cast<const unsigned*>(source);
            unsigned* const to = reinterpret_cast<unsigned*>(cursor);
            for (unsigned word = 0u; word < 8u; ++word) {
                to[word] = from[word];
            }
        }
        cursor += 0x20u;
    }
    return reinterpret_cast<void*>(cursor);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00425a80, nfs::stl::FillRecords_425a80);
NFS_DIAGNOSTIC_CODE(0x00425a80, nfs::stl::FillRecords_425a80);
