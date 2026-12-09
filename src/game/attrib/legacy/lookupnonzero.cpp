#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/stl/legacy/xlen.h"
#include "game/attrib/instances/attrib_instance.h"

namespace nfs::sweep25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

}  // namespace

// 0x00452410: two hops, each of which may be null.
void* NFS_THISCALL DerefTwice_452410(void* self) {
    auto* const instance = static_cast<::nfs::attrib::Attrib_Instance*>(self);
    void* const first = instance->field_4;
    if (first == nullptr) {
        return nullptr;
    }
    void* const second = At<void*>(first, 0x14);
    if (second == nullptr) {
        return nullptr;
    }
    return At<void*>(second, 0x0);
}

}  // namespace nfs::sweep25

NFS_BIND_CODE(0x00452410, nfs::sweep25::DerefTwice_452410);
NFS_DIAGNOSTIC_CODE(0x00452410, nfs::sweep25::DerefTwice_452410);
