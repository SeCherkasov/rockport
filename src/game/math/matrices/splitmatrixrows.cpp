#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// SplitMatrixRows, zFoundation.obj.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x005C89D0. The three-by-four matrix split in two: its first three rows are
// packed three words to the row, and the fourth is handed out on its own.
void SplitMatrixRows(const void* source, void* rows, void* translation) {
    const char* from = reinterpret_cast<const char*>(source);
    char* to = reinterpret_cast<char*>(rows);
    for (int left = 3; left != 0; --left) {
        At<unsigned>(to, 0x0) = At<unsigned>(from, 0x0);
        At<unsigned>(to, 0x4) = At<unsigned>(from, 0x4);
        At<unsigned>(to, 0x8) = At<unsigned>(from, 0x8);
        from += 0x10;
        to += 0xc;
    }
    At<unsigned>(translation, 0x0) = At<unsigned>(source, 0x30);
    At<unsigned>(translation, 0x4) = At<unsigned>(source, 0x34);
    At<unsigned>(translation, 0x8) = At<unsigned>(source, 0x38);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x005c89d0, nfs::math::SplitMatrixRows);
NFS_DIAGNOSTIC_CODE(0x005c89d0, nfs::math::SplitMatrixRows);
