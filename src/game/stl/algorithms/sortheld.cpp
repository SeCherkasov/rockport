#include "game/containers/partition_sort.h"
#include "core/hook.h"
#include "core/original.h"

// Sorts over a range an object holds as a begin pointer and a count.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00459890, 27 bytes. Sorts the 8-byte records from the begin pointer at
// +0x00 over the count at +0x08 (0x00458690, cdecl: first, last, count).
// Dead in the retail build. thiscall, no stack words, `ret`.

void NFS_THISCALL SortHeld_459890(void* self) {
    unsigned char* const first = At<unsigned char*>(self, 0x0);
    unsigned char* const last = first + At<unsigned>(self, 0x8) * 8u;
    nfs::containers::PartitionSort::SortTypeHandlers(first, last,
                                      static_cast<int>(last - first) >> 3);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00459890, nfs::stl::SortHeld_459890);
NFS_DIAGNOSTIC_CODE(0x00459890, nfs::stl::SortHeld_459890);
