#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a2cd0.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// ConnectResources, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005BC670, 79 bytes. Connects an object to its resources by type
// (+0x18): type 4 is a list box (ResourceConnector::ConnectListBoxResources,
// 0x005B86E0, thiscall, `ret 0x4`), types 5 and 6 have none, and any other
// with a resource index at +0x22 other than 0xFFFF takes the two words at
// +0x14 and +0x10 of that 0x18-byte record of the table behind +0x8 into
// +0x28 and +0x24. thiscall, `ret 0x4`, answers 1 in al.
using Connect5bc670Fn = void NFS_THISCALL(void* self, void* object);

bool NFS_THISCALL ConnectResources_5bc670(void* self, void* object) {
    auto* const obj = static_cast<Class_008A2CD0*>(self);
    const int type = At<int>(object, 0x18);
    if (type == 4) {
        ::nfs::CodeAt<Connect5bc670Fn>(0x005b86e0u)(self, object);
        return true;
    }
    if (type == 5 || type == 6) {
        return true;
    }
    const unsigned short index = At<unsigned short>(object, 0x22);
    if (index == 0xffffu) {
        return true;
    }
    const unsigned offset = index * 0x18u;
    At<unsigned>(object, 0x28) =
        At<unsigned>(*obj->field_8, offset + 0x14);
    At<unsigned>(object, 0x24) =
        At<unsigned>(*obj->field_8, offset + 0x10);
    return true;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bc670, nfs::frontend::ConnectResources_5bc670);
NFS_DIAGNOSTIC_CODE(0x005bc670, nfs::frontend::ConnectResources_5bc670);
