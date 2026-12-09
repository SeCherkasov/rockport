#include "game/car/original_data/car_variant_suffixes.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/car/render/car_render_environment.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
}
namespace nfs::math {
void* eRotateZ(void* result, const void* source, unsigned angle);
}
namespace nfs::car {
void RenderReferenceFrame::SetIdentity() {
    // 0x007376E7..0x0073777D publishes raw words, without touching x87.
    for (unsigned index = 0; index != 16; ++index)
        words[index] = index % 5 == 0 ? 0x3f800000u : 0u;
}

void RenderReferenceFrame::SetMirror() {
    // The twelve zeroes precede the four out-of-order diagonal stores.
    constexpr unsigned zeroes[] = {1,2,3,4,6,7,8,9,11,12,13,14};
    for (unsigned index : zeroes) words[index] = 0;
    words[15] = 0x3f800000u;
    words[0] = 0x3f800000u;
    words[5] = 0xbf800000u;
    words[10] = 0x3f800000u;
}
void CarRenderEnvironment::CreatePartModelPool() {
    void* pool = memory::OpenNamedPool_4662e0(0x18, 0x400,
        reinterpret_cast<const char*>(NFS_AT(carPartModelPoolName)), 0);
    *reinterpret_cast<void* volatile*>(NFS_AT(partModelPool)) = pool;
}
void CarRenderEnvironment::PrepareHalfTurnFrame() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    auto* frame = &halfTurnRenderFrame;
#else
    auto* frame = reinterpret_cast<RenderReferenceFrame*>(NFS_AT(bss_009B3600));
#endif
    frame->SetIdentity();
    // Source and destination intentionally coincide; retain the accepted
    // rotation provider's arithmetic and its original integer angle packet.
    math::eRotateZ(frame, frame, 0x8000);
}
void CarRenderEnvironment::PrepareMirrorFrame() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    mirrorRenderFrame.SetMirror();
#else
    reinterpret_cast<RenderReferenceFrame*>(NFS_AT(bss_009B0BF0))->SetMirror();
#endif
}
void CarRenderEnvironment::Initialize() {
    CreatePartModelPool();
    PrepareHalfTurnFrame();
    PrepareMirrorFrame();
}
}  // namespace nfs::car
NFS_BIND_CODE(0x007376c0, nfs::car::CarRenderEnvironment::Initialize);
NFS_DIAGNOSTIC_CODE(0x007376c0, nfs::car::CarRenderEnvironment::Initialize);
