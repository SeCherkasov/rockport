#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a2e14.h"
#include "game/frontend/original_data/objects.h"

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

// 0x005BBFF0. The table at 0x008A2DEC, the two guard words, three cleared
// fields and the owner the caller handed over.
void* NFS_THISCALL MakeGuardedNode(void* self, void* owner) {
    At<unsigned>(self, 0x4) = 0xabadcafeu;
    At<unsigned>(self, 0x8) = 0xabadcafeu;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2DEC);
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0xc) = NFS_AT(rdata_008A2C14, 0x4);
    At<void*>(self, 0x1c) = owner;
    return self;
}

// 0x005BCCA0. The same shape one field wider: the table at 0x008A2E14, the two
// guard words and five cleared fields.
void* NFS_THISCALL MakeGuardedList(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008A2E14*>(self);
    obj->field_4 = 0xabadcafeu;
    obj->field_8 = 0xabadcafeu;
    obj->field_c = 0u;
    obj->field_10 = 0u;
    obj->field_0 = NFS_AT(rdata_008A2DEC, 0x28);
    obj->field_14 = NFS_AT(rdata_008A2C14, 0x4);
    obj->field_1c = 0u;
    obj->field_20 = 0u;
    obj->field_18 = 0u;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bbff0, nfs::frontend::MakeGuardedNode);
NFS_DIAGNOSTIC_CODE(0x005bbff0, nfs::frontend::MakeGuardedNode);
NFS_BIND_CODE(0x005bcca0, nfs::frontend::MakeGuardedList);
NFS_DIAGNOSTIC_CODE(0x005bcca0, nfs::frontend::MakeGuardedList);
