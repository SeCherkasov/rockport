#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/garage/selectable_part_record.h"
#include "game/frontend/original_data/objects.h"

// ConstructEight, EA library unit 03.

namespace nfs::frontend {
// 0x007A9EA0. Eight arguments and a table. Two of the eight are bytes, and
// each of them still takes a whole word of the stack.
void* NFS_THISCALL ConstructEight_7a9ea0(void* self, unsigned first,
                                         unsigned second, unsigned third,
                                         unsigned fourth, unsigned char fifth,
                                         unsigned sixth, unsigned seventh,
                                         unsigned char eighth) {
    auto* const obj = static_cast<SelectablePartRecord*>(self);
    obj->field_c = first;
    obj->field_10 = second;
    obj->field_14 = third;
    obj->field_18 = fourth;
    obj->field_1c = fifth;
    obj->field_20 = sixth;
    obj->field_0 = NFS_AT(rdata_008B7518);
    obj->field_24 = seventh;
    obj->field_28 = eighth;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a9ea0, nfs::frontend::ConstructEight_7a9ea0);
NFS_DIAGNOSTIC_CODE(0x007a9ea0, nfs::frontend::ConstructEight_7a9ea0);
