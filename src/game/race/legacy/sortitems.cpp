#include "game/containers/partition_sort.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// SortItems, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005EF060: std::_Sort over eight-byte items, cdecl (first, last,
// ideal).

// 0x005F1720, 37 bytes. Sorts the [+0x1A] (sixteen-bit) eight-byte items
// of the array at +0x1C and sets bit 0x2 of the byte +0x18. Thiscall, bare
// `ret`.
void NFS_THISCALL SortItems_5f1720(void* self) {
    unsigned char* const first = At<unsigned char*>(self, 0x1cu);
    unsigned char* const last =
        first + static_cast<unsigned>(At<unsigned short>(self, 0x1au)) * 8u;
    nfs::containers::PartitionSort::SortGameplayEntries(
        first, last, static_cast<int>(last - first) >> 3);
    At<unsigned char>(self, 0x18u) |= 0x2u;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f1720, nfs::race::SortItems_5f1720);
NFS_DIAGNOSTIC_CODE(0x005f1720, nfs::race::SortItems_5f1720);
