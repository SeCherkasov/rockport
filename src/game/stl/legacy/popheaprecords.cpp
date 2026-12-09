#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// An unreferenced _Pop_heap over the 0x2C-byte records keyed at +0x24 whose
// _Adjust_heap is 0x007097B0 (AdjustHeapRecords_7097b0) and whose insertion
// sort is 0x0070E1A0. Container plumbing, placed by content.

namespace nfs::stl {
namespace {

// Eleven words, passed and copied whole.
struct Record709970 {
    unsigned words[11];
};

}  // namespace

// 0x007097B0 -- _Adjust_heap: base, hole, bottom and the record by value.
// Cdecl, `ret`.
using Adjust709970Fn = void(Record709970* base, int hole, int bottom,
                            Record709970 value);

// 0x00709970, 75 bytes. The top record copied to `out` (eleven-word `rep
// movs`), then _Adjust_heap from hole 0 over (last - first) / 0x2C records
// (signed division) with the value handed on as it came. Cdecl, `ret`.
void PopHeap_709970(Record709970* first, Record709970* last,
                    Record709970* out, Record709970 value) {
    ::nfs::CopyWords(out, first, 11u);
    const int bytes = static_cast<int>(reinterpret_cast<unsigned char*>(last) -
                                       reinterpret_cast<unsigned char*>(first));
    const int count = bytes / 0x2c;
    ::nfs::CodeAt<Adjust709970Fn>(0x007097b0u)(first, 0, count, value);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00709970, nfs::stl::PopHeap_709970);
NFS_DIAGNOSTIC_CODE(0x00709970, nfs::stl::PopHeap_709970);
