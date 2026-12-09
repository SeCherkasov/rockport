#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/render/ivisualtreatment.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// AccumulateScalarPair, zWorld.obj.

namespace nfs::attrib::visual_look {

namespace {
// A .rdata word the original names as a float operand.
float Constant(unsigned address) { return *::nfs::OpaqueAt<float>(address); }

// The x87 width the original works at between a store and its next use.
long double Wide(float value) { return value; }

}  // namespace

// 0x0073E110, thiscall, `ret 0x10`. One word.
void NFS_THISCALL AccumulateScalarPair(IVisualTreatment* treatment, float* result, float first,
                                       float second, ChannelGetter* get) {
    result[0] = 0.0f;
    if (first != Constant(NFS_AT_INT(sharedFloatZero))) {
        const float* const row = get(&treatment->field_184);
        result[0] = static_cast<float>(Wide(first) * row[0] + result[0]);
    }
    if (second != Constant(NFS_AT_INT(sharedFloatZero))) {
        const float* const row = get(&treatment->field_198);
        result[0] = static_cast<float>(Wide(second) * row[0] + result[0]);
    }
}

}  // namespace nfs::attrib::visual_look

NFS_BIND_CODE(0x0073e110, nfs::attrib::visual_look::AccumulateScalarPair);
NFS_DIAGNOSTIC_CODE(0x0073e110, nfs::attrib::visual_look::AccumulateScalarPair);
