#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/render/ivisualtreatment.h"

// ResetSixSubobjects, zWorld.obj.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A rest state written partly into the object and partly through six pointers
// it holds: a scale of one at +0x174, a pair of -1.0f at +0x1D8, a handle of -1
// at +0x1E8, and then the subobjects at +0x1C0..+0x1D4 have their own fields
// cleared. Four of the six get two words cleared and two of them get three.
unsigned NFS_THISCALL ResetSixSubobjects(void* self) {
    auto* const visual_treatment = static_cast<::nfs::attrib::IVisualTreatment*>(self);
    At<unsigned>(self, 0x174) = 0x3f800000u;  // 1.0f
    At<unsigned>(self, 0x178) = 0;
    visual_treatment->field_180 = 0;
    At<unsigned>(self, 0x17c) = 0;
    At<unsigned>(self, 0x00) = 0;
    visual_treatment->field_1e8 = 0xffffffffu;
    At<unsigned>(self, 0x1d8) = 0xbf800000u;  // -1.0f
    At<unsigned>(self, 0x1dc) = 0xbf800000u;

    unsigned* sub = At<unsigned*>(self, 0x1d0);
    sub[3] = 0;
    sub[2] = 0;
    sub[1] = 0;
    for (unsigned at = 0x1c0; at <= 0x1cc; at += 4) {
        sub = At<unsigned*>(self, at);
        sub[1] = 0;
        sub[2] = 0;
    }
    sub = At<unsigned*>(self, 0x1d4);
    sub[3] = 0;
    sub[2] = 0;
    sub[1] = 0;
    return 0;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x0073de50, nfs::render::ResetSixSubobjects);
NFS_DIAGNOSTIC_CODE(0x0073de50, nfs::render::ResetSixSubobjects);
