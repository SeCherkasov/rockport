#include "game/render/particles/emittersystem.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {
template<class T> T& Global(unsigned address) { return *::nfs::OpaqueAt<T>(address); }
template<class T> T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}
// The two anchors a controller keeps a copy of, taken from whichever of the
// two globals is live. Each anchor is six floats in two groups of three, and
// the first of each group goes across as a raw dword.
void EmitterSystem::UpdateInterestPoints() {
    EmitterSystem* const system = this;
    if (void* const first = NFS_OBJ(bss_00919650, .field_40)) {
        system->field_320 = At<unsigned>(first, 0x40);
        system->field_324 = At<float>(first, 0x44);
        system->field_328 = At<float>(first, 0x48);
        system->field_340 = At<unsigned>(first, 0x50);
        system->field_344 = At<float>(first, 0x54);
        system->field_348 = At<float>(first, 0x58);
    }
    if (void* const second = *reinterpret_cast<void**>(NFS_AT_INT(bss_009196C0, __builtin_offsetof(::nfs::copy::Bss_009196C0, field_40)))) {
        system->field_330 = At<unsigned>(second, 0x40);
        system->field_334 = At<float>(second, 0x44);
        system->field_338 = At<float>(second, 0x48);
        system->field_350 = At<unsigned>(second, 0x50);
        system->field_354 = At<float>(second, 0x54);
        system->field_358 = At<float>(second, 0x58);
    }
}

}  // namespace nfs::render

namespace nfs::math {
void NFS_THISCALL CopyAnchorPair(void* self) {
    static_cast<render::EmitterSystem*>(self)->UpdateInterestPoints();
}
}
NFS_BIND_CODE(0x004fee70, nfs::math::CopyAnchorPair);
NFS_DIAGNOSTIC_CODE(0x004fee70, nfs::math::CopyAnchorPair);
