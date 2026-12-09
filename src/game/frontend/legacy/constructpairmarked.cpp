#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008b751c.h"
#include "game/frontend/original_data/objects.h"

// ConstructPairMarked, EA library unit 03.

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

}  // namespace

// 0x007A9F20. A table, two words and a mark.
void* NFS_THISCALL ConstructPairMarked_7a9f20(void* self, unsigned first,
                                              unsigned second) {
    auto* const obj = static_cast<Class_008B751C*>(self);
    obj->field_0 = NFS_AT(rdata_008B7518, 0x4);
    obj->field_c = reinterpret_cast<void*>(first);
    obj->field_10 = reinterpret_cast<void*>(second);
    obj->field_14 = 1u;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a9f20, nfs::frontend::ConstructPairMarked_7a9f20);
NFS_DIAGNOSTIC_CODE(0x007a9f20, nfs::frontend::ConstructPairMarked_7a9f20);
