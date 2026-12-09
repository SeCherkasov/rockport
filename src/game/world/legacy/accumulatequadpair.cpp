#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/render/ivisualtreatment.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// AccumulateQuadPair, zWorld.obj.

namespace nfs::attrib::visual_look {

namespace {
// A .rdata word the original names as a float operand.
float Constant(unsigned address) { return *::nfs::OpaqueAt<float>(address); }

// The x87 width the original works at between a store and its next use.
long double Wide(float value) { return value; }

}  // namespace

// 0x0073E180, thiscall, `ret 0x10`. Four words.
void NFS_THISCALL AccumulateQuadPair(IVisualTreatment* treatment, float* result, float first,
                                     float second, ChannelGetter* get) {
    result[0] = 0.0f;
    result[1] = 0.0f;
    result[2] = 0.0f;
    result[3] = 0.0f;
    if (first != Constant(NFS_AT_INT(sharedFloatZero))) {
        const float* const row = get(&treatment->field_184);
        result[0] = static_cast<float>(Wide(first) * row[0] + result[0]);
        result[1] = static_cast<float>(Wide(first) * row[1] + result[1]);
        result[2] = static_cast<float>(Wide(first) * row[2] + result[2]);
        result[3] = static_cast<float>(Wide(first) * row[3] + result[3]);
    }
    if (second != Constant(NFS_AT_INT(sharedFloatZero))) {
        const float* const row = get(&treatment->field_198);
        result[0] = static_cast<float>(Wide(second) * row[0] + result[0]);
        result[1] = static_cast<float>(Wide(second) * row[1] + result[1]);
        result[2] = static_cast<float>(Wide(second) * row[2] + result[2]);
        result[3] = static_cast<float>(Wide(second) * row[3] + result[3]);
    }
}

}  // namespace nfs::attrib::visual_look

NFS_BIND_CODE(0x0073e180, nfs::attrib::visual_look::AccumulateQuadPair);
NFS_DIAGNOSTIC_CODE(0x0073e180, nfs::attrib::visual_look::AccumulateQuadPair);
