#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/legacy/class_00892b20.h"
#include "game/ai/original_data/objects.h"

// ConstructRingOwner, zAI.obj.

namespace nfs::ai {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}
using NewRingHeadFn = void* NFS_THISCALL(void*);

}  // namespace

// 0x00435400. The vtable is written before the ring head is taken, and the ring
// belongs to the sub-object at +0x8: the original hands 0x0041B8E0 `self+8` in
// ecx (0x00435407) and stores its answer at +0xC.
void* NFS_THISCALL ConstructRingOwner_435400(void* self, void* tag) {
    auto* const obj = static_cast<Class_00892B20*>(self);
    obj->field_0 = NFS_AT(rdata_0089293C, 0x1e4);
    obj->field_c =
        ::nfs::CodeAt<NewRingHeadFn>(0x0041b8e0u)(Bytes(self, 0x8));
    obj->field_10 = 0u;
    obj->field_4 = 0u;
    obj->field_14 = tag;
    return self;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00435400, nfs::ai::ConstructRingOwner_435400);
NFS_DIAGNOSTIC_CODE(0x00435400, nfs::ai::ConstructRingOwner_435400);
