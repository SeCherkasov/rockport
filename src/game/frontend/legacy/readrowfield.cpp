#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// ReadRowField, zMain.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

// The row of the table at 0x0091F41C that `index` and `row` name. Rows are
// twelve bytes and blocks are 0x34.
// The base is held opaque. Every row this file asks for is a literal, so at
// -O3 GCC folds `base + row * 0xc` into an address of its own -- 0x0091F434
// for the third row -- and the image never names that address: the original
// forms it with `lea [ecx+eax*4+0x91f41c]` from the one base it does name.
inline void* TableRow(unsigned index, unsigned row) {
    return ::nfs::OpaqueAt<char>(NFS_AT(bss_0091F41C)) + index * 0x34u + row * 0xcu;
}

}  // namespace

// 0x00627BD0. The second word of the row under kind 1, the third under kind 3,
// and nothing when the row's head is empty or the kind is neither.
unsigned ReadRowField(unsigned kind, unsigned index, unsigned char flag) {
    if (kind == 1u) {
        void* const row = TableRow(index, flag == 0 ? 1u : 0u);
        if (At<unsigned>(row, 0x0) == 0u) {
            return 0u;
        }
        return At<unsigned>(row, 0x4);
    }
    if (kind == 3u) {
        void* const row = TableRow(index, flag != 0 ? 2u : 3u);
        if (At<unsigned>(row, 0x0) == 0u) {
            return 0u;
        }
        return At<unsigned>(row, 0x8);
    }
    return 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00627bd0, nfs::frontend::ReadRowField);
NFS_DIAGNOSTIC_CODE(0x00627bd0, nfs::frontend::ReadRowField);
