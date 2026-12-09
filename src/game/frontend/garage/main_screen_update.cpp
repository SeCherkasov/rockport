#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/legacy/frontendrenderingcar.h"
#include "game/frontend/manager/resources.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/camera/controllers/camera_transition_state.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::frontend {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Cell(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}

using BindAttributes = void* NFS_THISCALL(attrib::CollectionHandle*, unsigned, unsigned, unsigned);

// 7B9F28..62: quiet unordered comparison, with the zero loaded before each axis.
bool AxisAtRest(const volatile unsigned& axis) {
    unsigned short status;
    asm volatile("flds %[zero]\n\tflds %[axis]\n\tfucompp\n\tfnstsw %%ax"
        : "=a"(status) : [zero] "m"(Global<float>(NFS_AT(sharedFloatZero))),
          [axis] "m"(axis) : "st", "st(1)", "memory");
    return (status & 0x4400u) == 0x4000u;
}

// Keep FLD32 -> FMUL32 extended until the accepted integer conversion.
int CountdownSteps(const unsigned char* data) {
    long double steps;
    asm volatile("flds 0x20(%[data])\n\tfmuls %[scale]"
        : "=t"(steps) : [data] "r"(data),
          [scale] "m"(Global<float>(NFS_AT(sharedFloat60))) : "memory");
    return math::IntegerConversion::ToInt32(steps);
}

struct SeedVectors { float place[3]; float angles[3]; };
// These are private value buffers, not replicas of native stack addresses.
// Preserve the actual FLD/FSTP32 points, including the raw first-coordinate MOVs.
void ReadSeedVectors(const unsigned char* data, SeedVectors& result) {
    asm volatile(
        "flds 0x50(%[src])\n\tmovl 0x3c(%[src]), %%eax\n\tflds 0x54(%[src])\n\t"
        "movl %%eax, 0(%[dst])\n\tfstps 4(%[dst])\n\tfstps 8(%[dst])\n\t"
        "movl 0x2c(%[src]), %%eax\n\tflds 0x34(%[src])\n\tflds 0x30(%[src])\n\t"
        "movl %%eax, 12(%[dst])\n\tfstps 16(%[dst])\n\tfstps 20(%[dst])"
        : "=m"(result) : [src] "r"(data), [dst] "r"(&result)
        : "eax", "st", "st(1)", "memory");
}
}

struct GarageMainScreen::CameraCollectionUpdate {
    GarageMainScreen* screen;
    unsigned key;
    unsigned baseKey;
    bool fresh;
    attrib::CollectionHandle base;
    attrib::CollectionHandle selected;
    volatile bool baseCredit = false;
    volatile bool selectedCredit = false;
};

void GarageMainScreen::ReleaseBaseAttributes(void* payload) {
    auto& state = *static_cast<CameraCollectionUpdate*>(payload);
    if (state.baseCredit) {
        state.baseCredit = false;
        // Own state0 credit; accepted5112D0 alias has the same HandleRelease body.
        attrib::HandleRelease(&state.base);
    }
}

void GarageMainScreen::ReleaseCameraCollections(void* payload) {
    auto& state = *static_cast<CameraCollectionUpdate*>(payload);
    if (state.selectedCredit) {
        state.selectedCredit = false;
        platform::RunWithRuntimeCleanup([](void* payload) {
            auto& state = *static_cast<CameraCollectionUpdate*>(payload);
            attrib::HandleRelease(&state.selected);
        }, ReleaseBaseAttributes, &state);
    }
    ReleaseBaseAttributes(&state);
}

void GarageMainScreen::RefreshPendingCar() {
    auto* const fields = static_cast<volatile GarageMainScreen*>(this);
    if (fields->unk_54 != 0) return;
    void* const car = fields->previewCar;
    if (Cell<unsigned char>(car, 0x62c) == 0) return;
    Cell<unsigned char>(car, 0x62c) = 0;
    void* const currentCar = fields->previewCar;
    fields->unk_54 = 1;
    if (Cell<unsigned char>(currentCar, 0x621) == 0) return;
    const unsigned rigAddress = reinterpret_cast<unsigned>(currentCar) + 0x310u;
    if (rigAddress == 0) return;
    FrontEndRenderingCar::ReinitializeFrom(
        static_cast<FrontEndRenderingCar*>(fields->unk_34),
        reinterpret_cast<void*>(rigAddress));
    void* const renderer = fields->unk_34;
    Cell<unsigned>(renderer, 0x574) = 1;
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_AT(publishedFrontendController))), 0x913fa282u,
        nullptr, 0);
}

bool GarageMainScreen::UpdateIdleCountdown() {
    auto* const fields = static_cast<volatile GarageMainScreen*>(this);
    auto& countdown = Global<int>(NFS_AT(bss_009B9E58));
    int current;
    if (AxisAtRest(fields->firstAxisBits) && AxisAtRest(fields->secondAxisBits) &&
        AxisAtRest(fields->pairedAxisBits)) {
        current = countdown;
        if (current > 0) {
            if (Global<unsigned char>(NFS_AT(bss_00926134)) == 0) {
                const int decrementBase = countdown;
                countdown = std::bit_cast<int>(std::bit_cast<unsigned>(decrementBase) - 1u);
            }
            current = countdown;
        }
    } else current = countdown;
    if (current != 0 || fields->inputAxesEnabled == 0 ||
        Global<unsigned char>(NFS_AT(bss_009B9E5D)) != 0) return false;
    if (Global<unsigned char>(NFS_AT(bss_009B9E5C)) == 0) return true;
    const unsigned preset = Global<unsigned>(NFS_AT(data_00905E28));
    CodeAt<void NFS_THISCALL(void*, unsigned)>(0x00476f30u)(fields->poseController, preset);
    Global<unsigned char>(NFS_AT(bss_009B9E5C)) = 0;
    Global<unsigned char>(NFS_AT(bss_009B9E5D)) = 1;
    return false;
}

void GarageMainScreen::SeedCameraCollection(const unsigned char* data) {
    SeedVectors vectors;
    ReadSeedVectors(data, vectors);
    const unsigned after = Cell<unsigned>(const_cast<unsigned char*>(data), 0x48);
    const unsigned before = Cell<unsigned>(const_cast<unsigned char*>(data), 0x1c);
    const unsigned last = Cell<unsigned>(const_cast<unsigned char*>(data), 0x20);
    const unsigned second = Cell<unsigned>(const_cast<unsigned char*>(data), 0x24);
    const unsigned first = Cell<unsigned>(const_cast<unsigned char*>(data), 0x44);
    auto* const controller = static_cast<camera::CameraTransitionState*>(
        static_cast<volatile GarageMainScreen*>(this)->poseController);
    camera::SeedCameraTransitionState(controller,
        vectors.place, first, second, vectors.angles, last, before, after);
}

void GarageMainScreen::ApplyCameraCollection(void* payload) {
    auto& state = *static_cast<CameraCollectionUpdate*>(payload);
    auto* const fields = static_cast<volatile GarageMainScreen*>(state.screen);
    CodeAt<BindAttributes>(0x0051e1a0u)(&state.base, state.baseKey, 0, 0);
    state.baseCredit = true;
    CodeAt<BindAttributes>(0x0051e1a0u)(&state.selected, state.key, 0, 0);
    state.selectedCredit = true;
    const unsigned oldKey = fields->unk_74;
    if (state.key != oldKey || state.fresh) {
        const unsigned char* const data = reinterpret_cast<const unsigned char*>(
            static_cast<volatile attrib::CollectionHandle*>(&state.base)->base);
        const int steps = CountdownSteps(data);
        if (state.key != oldKey) {
            Global<unsigned char>(NFS_AT(bss_009B9E5C)) = 0;
            Global<unsigned char>(NFS_AT(bss_009B9E5D)) = 0;
        } else Global<unsigned char>(NFS_AT(bss_009B9E5C)) = 1;
        Global<int>(NFS_AT(bss_009B9E58)) = steps;
        const unsigned char* const own = reinterpret_cast<const unsigned char*>(
            static_cast<volatile attrib::CollectionHandle*>(&state.selected)->base);
        fields->unk_74 = state.key;
        const unsigned char enabled = Cell<unsigned char>(const_cast<unsigned char*>(own), 0x5a);
        const unsigned char pending = fields->posesPending;
        fields->inputAxesEnabled = enabled;
        if (pending == 0) state.screen->SeedCameraCollection(data);
    }
    state.selectedCredit = false;
    attrib::HandleRelease(&state.selected);
    state.baseCredit = false;
    attrib::HandleRelease(&state.base);
}

void GarageMainScreen::RefreshCameraCollection(bool fresh) {
    void* const head = CodeAt<void* NFS_THISCALL(void*)>(0x00516ac0u)(
        Global<void*>(NFS_AT(publishedFrontendController)));
    if (head == nullptr) return;
    const int variant = static_cast<volatile GarageMainScreen*>(this)->unk_88;
    const char* const name = Cell<const char*>(head, 0x0c);
    const unsigned key =
        attrib::CollectionHandle::FrontendScreenCollectionKey(name, variant);
    const unsigned baseKey = attrib::CollectionHandle::FrontendBaseCollectionKey(key);
    CameraCollectionUpdate state;
    state.screen = this;
    state.key = key;
    state.baseKey = baseKey;
    state.fresh = fresh;
    platform::RunWithRuntimeCleanup(ApplyCameraCollection, ReleaseCameraCollections, &state);
}

void GarageMainScreen::FinishPreviewFrame() {
    void* const listener = Global<void*>(NFS_AT(bss_00919650, 0x64));
    if (listener != nullptr) {
        const unsigned value = Global<unsigned>(NFS_AT(bss_009B9E60));
        CodeAt<void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned, unsigned)>(
            0x0072a990u)(listener, 4, value, 0, 0, 0);
    }
    UpdateCarDisplayPose(this, static_cast<FrontEndRenderingCar*>(
        static_cast<volatile GarageMainScreen*>(this)->unk_34));
    FrontendResources::ReloadIfPlatformChanged(this);
}

void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) GarageMainScreen::Update(
        GarageMainScreen* screen, unsigned) {
    screen->RefreshPendingCar();
    screen->DrainInputAxes();
    const bool fresh = screen->UpdateIdleCountdown();
    screen->RefreshCameraCollection(fresh);
    screen->FinishPreviewFrame();
}
}

NFS_BIND_CODE(0x007b9ea0, nfs::frontend::GarageMainScreen::Update);
NFS_DIAGNOSTIC_CODE(0x007b9ea0, nfs::frontend::GarageMainScreen::Update);
