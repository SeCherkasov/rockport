#include "game/frontend/garage/car_display_pose.h"
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/legacy/frontendrenderingcar.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/car/original_data/objects.h"
#include <cstddef>
#include <cstdint>

namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
void* DefaultValuePtr(unsigned);
}
namespace nfs::frontend {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
struct __attribute__((may_alias)) OriginalPartFrame {
    unsigned char unk_000[0x17ac];
    unsigned char attributes[8];
    const volatile CarDisplayPoseWord* rows;
};
static_assert(offsetof(OriginalPartFrame, rows) == 0x17b4);
using OwnerFn = void*();
using ModeFn = int NFS_THISCALL(void*);
using NoticeFn = void NFS_THISCALL(void*, const void*, const void*, unsigned, unsigned);
class OriginalPoseRuntime final : public CarDisplayPoseRuntime {
    GarageMainScreen* screen;
    FrontEndRenderingCar* rig;
public:
    OriginalPoseRuntime(GarageMainScreen* screen, FrontEndRenderingCar* rig)
        : screen(screen), rig(rig) {}
    bool RigFieldAddressValid() override {
        return reinterpret_cast<std::uintptr_t>(rig) + 8u != 0;
    }
    CarDisplayPosePartFrame ReadPartFrame() override {
        auto* frame = At<OriginalPartFrame* volatile>(rig, 0x318);
        if (frame == nullptr) return {nullptr, nullptr};
        return {frame->attributes, frame->rows};
    }
    const float* FindPartDelta(CarDisplayPosePartFrame frame, int axle) override {
        return static_cast<const float*>(attrib::GetValuePtr(frame.attributes, 0x8d5beb72u, axle));
    }
    const float* DefaultPartDelta() override {
        return static_cast<const float*>(attrib::DefaultValuePtr(4));
    }
    int ReadMode() override {
        return CodeAt<ModeFn>(0x00516e20u)(CodeAt<OwnerFn>(0x00516e10u)());
    }
    void NotifyPlacement(const CarDisplayPoseWord* probe) override {
        void* stage = NFS_OBJ(bss_00911FA8, .field_00);
        void* target = At<void*>(stage, 0x58);
        if (target == nullptr) return;
        void* owner = At<void*>(screen, 0x2c);
        if (At<unsigned char>(owner, 0x621) == 0) return;
        if (reinterpret_cast<std::uintptr_t>(owner) + 0x310u == 0) return;
        const unsigned zero[3]{};
        CodeAt<NoticeFn>(0x004af820u)(target, probe, zero,
            reinterpret_cast<unsigned>(NFS_OBJ(bss_00919650, .field_40)),
            At<unsigned>(screen, 0x70));
    }
};
}
// Actual i686 lifetime/UI provider for the shared 7A96C0 numerical consumer.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL GarageMainScreen::UpdateCarDisplayPose(
    GarageMainScreen* self, FrontEndRenderingCar* rig) {
    OriginalPoseRuntime runtime(self, rig);
    // Preserve the address guard before forming any field reference.
    if (!runtime.RigFieldAddressValid()) {
        At<unsigned>(rig, 0x574) = 0; return;
    }
    CarDisplayPoseRig view{At<volatile int>(rig, 8),
        &At<CarDisplayPoseWord>(rig, 0x320), &At<CarDisplayPoseWord>(rig, 0x330),
        reinterpret_cast<CarDisplayPoseWord (*)[16]>(&At<CarDisplayPoseWord>(rig, 0x370)),
        reinterpret_cast<CarDisplayPoseWord (*)[16]>(&At<CarDisplayPoseWord>(rig, 0x470)),
        At<volatile CarDisplayPoseWord>(rig, 0x574),
        At<volatile CarDisplayPoseWord>(rig, 0x580), At<volatile CarDisplayPoseWord>(rig, 0x584)};
    UpdateCarDisplayPoseNative(view, self->unk_6c, runtime,
        {NFS_OBJ(bss_009B09DC), NFS_OBJ(bss_009B9E50), NFS_OBJ(bss_009B9E54), NFS_OBJ(data_00905E20)});
}
} // namespace nfs::frontend
