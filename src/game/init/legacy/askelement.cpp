#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// AskElement, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00627A80, 34 bytes. Asks element `index` of the array at +0x8 (count
// +0x4) through its slot 1 (thiscall, no arguments, `al`); out of range or
// empty answers false. Thiscall, `ret 0x4`.
using Ask627a80Fn = bool NFS_THISCALL(void* self);

bool NFS_THISCALL AskElement_627a80(void* self, int index) {
    if (index < 0 || index >= At<int>(self, 0x4)) {
        return false;
    }
    void* const element =
        At<void*>(self, 0x8u + static_cast<unsigned>(index) * 4u);
    if (element == nullptr) {
        return false;
    }
    return At<Ask627a80Fn*>(*static_cast<void**>(element), 0x4)(element);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00627a80, nfs::init::AskElement_627a80);
NFS_DIAGNOSTIC_CODE(0x00627a80, nfs::init::AskElement_627a80);
