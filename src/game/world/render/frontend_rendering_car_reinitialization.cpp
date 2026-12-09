#include "game/frontend/legacy/frontendrenderingcar.h"
#include "game/memory/runtime_memory.h"
#include "game/car/render/car_render_info_construction.h"
#include "game/car/render/car_render_info_lifetime.h"
#include "core/fill.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

// 0x007609B0. Replacement keeps the old release-before-copy order, including
// null-source teardown. The inherited native EH boundary remains unclaimed.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL FrontEndRenderingCar::ReinitializeFrom(
    FrontEndRenderingCar* self, const void* source) {
    self->ReleaseRenderInfo();
    if (source == nullptr) {
        return;
    }
    self->BuildRenderInfoFrom(source);
}

void FrontEndRenderingCar::ReleaseRenderInfo() {
    unsigned char* const at = reinterpret_cast<unsigned char*>(this);
    void* const old = At<void*>(at, 0x318);
    if (old != nullptr) {
        ::nfs::car::DestroyCarRenderInfo(old);
        ::nfs::memory::runtime::Release(old);
        At<void*>(at, 0x318) = nullptr;
    }
}

void FrontEndRenderingCar::BuildRenderInfoFrom(const void* source) {
    unsigned char* const at = reinterpret_cast<unsigned char*>(this);
    ::nfs::CopyWords(at + 0x8, source, 0xc4u);
    void* const block = ::nfs::memory::runtime::Allocate(0x17e0u);
    void* info = nullptr;
    if (block != nullptr) {
        info = ::nfs::car::ConstructCarRenderInfo(
            static_cast<::nfs::car::CarRenderInfoConstruction*>(block), at + 0x8);
    }
    At<void*>(at, 0x318) = info;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007609b0, nfs::frontend::FrontEndRenderingCar::ReinitializeFrom);
NFS_DIAGNOSTIC_CODE(0x007609b0, nfs::frontend::FrontEndRenderingCar::ReinitializeFrom);
