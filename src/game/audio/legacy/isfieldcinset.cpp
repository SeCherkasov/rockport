#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"

// IsFieldCInSet, zSpeech.obj.

namespace nfs::sweep03 {

// 0x00700440 (34 bytes, membership set)
bool NFS_THISCALL IsFieldCInSet(void* self) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned v = cop->field_c;
    return v == 3u || v == 4u || v == 5u || v == 2u || v == 9u;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00700440, nfs::sweep03::IsFieldCInSet);
NFS_DIAGNOSTIC_CODE(0x00700440, nfs::sweep03::IsFieldCInSet);
