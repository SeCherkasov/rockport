#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// NameOrder, EA library unit 03.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A74B0, 84 bytes. Sort predicate over two car entries: the names of
// the records of their handles (+0x8) -- 0x0056ECC0 on
// [0x0091CF90]+0x10 +0x414 (`ret 0x4`, the database pointer computed once)
// and 0x00581BF0 (thiscall) -- compared with bStrCmp (0x00460D20); answers
// 1 when the first is not greater. cdecl, `ret`.
using Order7a74b0RecordFn = void* NFS_THISCALL(void* self, unsigned handle);
using Order7a74b0NameFn = const char* NFS_THISCALL(void* record);
using Order7a74b0CompareFn = int(const char* first, const char* second);

int NameOrder_7a74b0(void* first, void* second) {
    void* const cars =
        At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10) + 0x414;
    const char* const a = ::nfs::CodeAt<Order7a74b0NameFn>(0x00581bf0u)(
        ::nfs::CodeAt<Order7a74b0RecordFn>(0x0056ecc0u)(
            cars, At<unsigned>(first, 0x8)));
    const char* const b = ::nfs::CodeAt<Order7a74b0NameFn>(0x00581bf0u)(
        ::nfs::CodeAt<Order7a74b0RecordFn>(0x0056ecc0u)(
            cars, At<unsigned>(second, 0x8)));
    return ::nfs::Named<Order7a74b0CompareFn>(&::nfs::str::Compare)(a, b) <= 0 ? 1
                                                                       : 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a74b0, nfs::frontend::NameOrder_7a74b0);
NFS_DIAGNOSTIC_CODE(0x007a74b0, nfs::frontend::NameOrder_7a74b0);
