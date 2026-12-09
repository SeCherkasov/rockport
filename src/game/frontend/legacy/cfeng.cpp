#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* PayloadOf_5720b0(void* self);
}  // namespace nfs::frontend


// cFEng, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00525A00, 112 bytes. Walks the package list whose head record sits at
// [*self]+0xD8 (skipped when that address is null, 0x00525A1F): for each
// package from +0x8 along +0x4, a two-word visitor on the stack -- vtable
// 0x0089B4C0 and the package's render info (0x005720B0, cdecl) -- is
// handed to 0x005B1560 (thiscall, `ret 0x4`). FuncInfo 0x008D0D54, no try
// blocks. Thiscall, `ret`.
using Dirty525a00InfoFn = void*(void* package);
using Dirty525a00VisitFn = unsigned NFS_THISCALL(void* package,
                                                 void* visitor);

struct Visitor525a00 {
    unsigned vtable;
    void* info;
};
static_assert(sizeof(Visitor525a00) == 0x8);

void NFS_THISCALL MarkPackagesDirty_525a00(void* self) {
    const unsigned list = At<unsigned>(self, 0x0) + 0xd8u;
    if (list == 0) {
        return;
    }
    Visitor525a00 visitor;
    visitor.vtable = NFS_AT(rdata_0089B4B8, 0x8);
    void* package = *reinterpret_cast<void**>(list + 0x8u);
    while (package != nullptr) {
        visitor.info = ::nfs::Named<Dirty525a00InfoFn>(&::nfs::frontend::PayloadOf_5720b0)(package);
        ::nfs::CodeAt<Dirty525a00VisitFn>(0x005b1560u)(package, &visitor);
        package = At<void*>(package, 0x4);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00525a00, nfs::frontend::MarkPackagesDirty_525a00);
NFS_DIAGNOSTIC_CODE(0x00525a00, nfs::frontend::MarkPackagesDirty_525a00);
