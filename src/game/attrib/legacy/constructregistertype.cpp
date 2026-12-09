#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/formations/pursuitformation.h"
#include "core/original_data/shared/objects.h"




namespace nfs::attrib {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0043F120, 121 bytes. Pursuit formation constructor: vtable 0x00892B68,
// +0x4 = 0, +0x8 = 1, byte +0xC = 0, the record vector +0x14..+0x1C
// zeroed (the free the original compiles after it is dead: its begin is
// the constant 0 at 0x0043F15C). Answers self. The EH frame only unwinds.
// Thiscall, bare `ret`.
void* NFS_THISCALL Construct_43f120(void* self) {
    auto* const pursuitFormation = static_cast<::nfs::attrib::PursuitFormation*>(self);
    pursuitFormation->field_0 = NFS_AT(rdata_00892B68);
    pursuitFormation->field_4 = 0u;
    pursuitFormation->field_8 = 1u;
    pursuitFormation->field_c = 0;
    pursuitFormation->field_14 = 0u;
    pursuitFormation->field_18 = 0u;
    pursuitFormation->field_1c = 0u;
    return self;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0043f120, nfs::attrib::Construct_43f120);
NFS_DIAGNOSTIC_CODE(0x0043f120, nfs::attrib::Construct_43f120);
