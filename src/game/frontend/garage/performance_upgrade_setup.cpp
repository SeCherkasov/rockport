#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/frontend/garage/performance_upgrade_detail.h"

namespace nfs::frontend {

namespace {
using FormatHashFn = unsigned(const char* format, ...);
using BlendTuningFn = bool(void* handle, float* out);
using GaugeSetupFn = void NFS_THISCALL(void* self, void* package, const char* name, int zero_a, float scale, int zero_b, float current, float tuned, float range);
using TunedValueFn = float NFS_THISCALL(void* self, unsigned which, unsigned char direct);
} // namespace

void PerformanceUpgradeScreen::BindDetailWidgets() {
    if ((At<unsigned char>(Game(), 0x12c) & 1u) == 0 && Global<unsigned char>(NFS_AT(bss_009B9E8D)) == 0) {
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(Engine()), 0xde511657u,
            static_cast<const char*>(Package(this)), 0);
    }
    for (int line = 1; line <= 3; ++line) {
        void* package = Package(this);
        View(this)->detailText[line-1] = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(package),
            ::nfs::Named<FormatHashFn>(&::nfs::str::HashFormatted)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B7DD8)), line), FEObjectKind::Text);
        package = Package(this);
        View(this)->detailIcon[line-1] = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(package),
            ::nfs::Named<FormatHashFn>(&::nfs::str::HashFormatted)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B7DBC)), line), FEObjectKind::Image);
    }
}

void PerformanceUpgradeScreen::InitializeGauges() {
    float tuned[3] = {
        0.0f, 0.0f, 0.0f
    };
    ReadTunedValues(tuned);
    const unsigned tunedAcceleration = At<FloatWord>(tuned, 8);
    float current[3] = {
        0.0f, 0.0f, 0.0f
    };
    ::nfs::Named<BlendTuningFn>(&::nfs::attrib::BlendJunkmanTuning_67c570)(Car(), current);
    {
        void* const gauge = &acceleration;
        Slot<GaugeSetupFn>(gauge, 0x28)(
            gauge, Package(this), reinterpret_cast<const char*>(NFS_AT(rdata_0089B310)), 0, 1.0f, 0, current[2], __builtin_bit_cast(float, tunedAcceleration), 160.0f);
    }
    float tuned2[3] = {
        0.0f, 0.0f, 0.0f
    };
    ReadTunedValues(tuned2);
    const unsigned tunedHandling = At<FloatWord>(tuned2, 4);
    float current2[3] = {
        0.0f, 0.0f, 0.0f
    };
    ::nfs::Named<BlendTuningFn>(&::nfs::attrib::BlendJunkmanTuning_67c570)(Car(), current2);
    {
        void* const gauge = &handling;
        Slot<GaugeSetupFn>(gauge, 0x28)(
            gauge, Package(this), reinterpret_cast<const char*>(NFS_AT(rdata_0089B2F8)), 0, 1.0f, 0, current2[1], __builtin_bit_cast(float, tunedHandling), 160.0f);
    }
    float current3[3] = {
        0.0f, 0.0f, 0.0f
    };
    ::nfs::Named<BlendTuningFn>(&::nfs::attrib::BlendJunkmanTuning_67c570)(Car(), current3);
    {
        const unsigned currentSpeed = At<FloatWord>(current3, 0);
        void* const package = Package(this);
        void* const gauge = &topSpeed;
        void* const table = At<void*>(gauge, 0);
        const float speed = ::nfs::Named<TunedValueFn>(&::nfs::attrib::JunkmanTuningComponent_7af220)(Menu(), 0u, 0);
        At<GaugeSetupFn*>(table, 0x28)(
            gauge, package, reinterpret_cast<const char*>(NFS_AT(rdata_0089B304)), 0, 1.0f, 0, __builtin_bit_cast(float, currentSpeed), speed, 160.0f);
    }
}

int PerformanceUpgradeScreen::SelectUpgradeKind() {
    int kind = 4;
    switch (View(this)->parts.category - 0x201u) {
        case 0:
        kind = 4;
        At<unsigned>(&parts, 0x15c) = 0x9853d9a6u;
        break;
        case 1:
        kind = 3;
        At<unsigned>(&parts, 0x15c) = 0x29aa74bau;
        break;
        case 2:
        kind = 2;
        At<unsigned>(&parts, 0x15c) = 0x6e101aa7u;
        break;
        case 3:
        kind = 6;
        At<unsigned>(&parts, 0x15c) = 0x4ce19aa4u;
        break;
        case 4:
        kind = 0;
        At<unsigned>(&parts, 0x15c) = 0x05aa9137u;
        break;
        case 5:
        kind = 1;
        At<unsigned>(&parts, 0x15c) = 0x91997ee8u;
        break;
        case 6:
        kind = 5;
        At<unsigned>(&parts, 0x15c) = IsInductionOne_7afae0(Menu()) != 0
        ? 0x05b1255cu
        : 0xbb6812bbu;
        break;
        default:
        break;
    }
    return kind;
}

struct PerformanceUpgradeScreen::TunedValues {
    unsigned words[5];
    float* values;
    bool armed = true;
};

void PerformanceUpgradeScreen::ReadTunedBody(void* payload) {
    auto& state = *static_cast<TunedValues*>(payload);
    static_cast<FEPlayerCarDB*>(CarOwner())->ReadCustomization(At<unsigned>(CarState(), 0), state.words);
    attrib::BlendJunkmanTuning_67c570(state.words, state.values);
    state.armed = false;
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(state.words));
}

void PerformanceUpgradeScreen::ReleaseTuned(void* payload) {
    auto& state = *static_cast<TunedValues*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(state.words));
    }
}

void PerformanceUpgradeScreen::ReadTunedValues(float* values) {
    TunedValues state;
    state.values = values;
    ::nfs::attrib::CollectionHandle::BindPhysicsVehicle(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(state.words), At<unsigned>(CarState(), 8));
    platform::RunWithRuntimeCleanup(ReadTunedBody, ReleaseTuned, &state);
}
} // namespace nfs::frontend
