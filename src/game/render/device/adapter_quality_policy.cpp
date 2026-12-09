#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/device/render_settings_policy.h"
#include "game/render/device/resources.h"
#include "game/runtime/processor_calibration.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {

template<class T>
struct __attribute__((may_alias)) Cell { T value; };

template<class T>
T Read(unsigned address) {
    return reinterpret_cast<volatile Cell<T>*>(address)->value;
}

template<class T>
void Write(unsigned address, T value) {
    reinterpret_cast<volatile Cell<T>*>(address)->value = value;
}

bool ExceedsVendorThreshold(int quality) {
    auto& threshold = reinterpret_cast<volatile Cell<float>*>(
        NFS_AT(sharedFloat3))->value;
    unsigned short status;
    asm volatile(
        "fildl %[quality]\n\t"
        "fcomps %[threshold]\n\t"
        "fnstsw %%ax"
        : "=a"(status)
        : [quality] "m"(quality), [threshold] "m"(threshold)
        : "st", "memory", "cc");
    return (status & 0x4100u) == 0u;
}

} // namespace

// Keep the physical query ST0 through the accepted ftol2 conversion. The saved
// EBX home and frame pointer belong to the compiler, not to a native frame copy.
__attribute__((noinline, noipa, force_align_arg_pointer,
               optimize("no-omit-frame-pointer")))
int RenderSettingsPolicy::AdapterQuality(const void* adapter) {
    const unsigned query = reinterpret_cast<unsigned>(&RenderSettingsPolicy::AdapterLimit);
    auto* const convert = ::nfs::math::LoadX87TruncationEntry();
    const unsigned subject = reinterpret_cast<unsigned>(adapter);
    int quality;
    asm volatile(
        "movl %[subject], %%eax\n\t"
        "movl %%esp, %%ebx\n\t"
        "andl $-16, %%esp\n\t"
        "subl $12, %%esp\n\t"
        "pushl %%eax\n\t"
        "call *%[query]\n\t"
        "addl $16, %%esp\n\t"
        "call *%[convert]\n\t"
        "movl %%ebx, %%esp"
        : "=&a"(quality)
        : [query] "r"(query), [convert] "r"(convert), [subject] "m"(subject)
        : "ebx", "ecx", "edx", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)", "memory", "cc");
    return quality;
}

void RenderSettingsPolicy::MeasureAdapterQuality() {
    const int forced = Read<int>(NFS_AT(bss_00982C34));
    const int quality = forced == 0
        ? AdapterQuality(&DeviceResources::AdapterIdentity()) : 0;
    Write<int>(NFS_AT(bss_00982C00), quality);
}

void RenderSettingsPolicy::ApplyAdapterQualityOverrides() {
    const unsigned vendor = DeviceResources::VolatileAdapterIdentity().vendorId;
    if (vendor == 0x10deu) {
        const unsigned device = DeviceResources::VolatileAdapterIdentity().deviceId;
        if (device == 0x322u || device == 0x312u) {
            if (ExceedsVendorThreshold(Read<int>(NFS_AT(bss_00982C00)))) {
                Write<int>(NFS_AT(bss_00982C00), 3);
            }
        }
    } else if (vendor == 0x1039u) {
        const unsigned device = DeviceResources::VolatileAdapterIdentity().deviceId;
        if (device == 0x6330u) { Write<int>(NFS_AT(bss_00982C00), 0); }
    }
}

void RenderSettingsPolicy::ApplyPlatformQualityPolicy() {
    if (::nfs::runtime::ProcessorCalibration::ReadFrequencyLowWord() < 0x400) {
        if (IsLegacyWindows() != 0) {
            Write<unsigned char>(NFS_AT(bss_00982C31), 1u);
        }
    }
    // This publication precedes the defaults callback in the owning operation.
    Write<unsigned>(NFS_AT(data_0090181C), 0u);
    ResetTierDefaults();
    const unsigned vendor = DeviceResources::VolatileAdapterIdentity().vendorId;
    if (vendor == 0x1002u && IsLegacyWindows() != 0) {
        Write<unsigned>(NFS_AT(data_00901808), 0u);
    }
}

void RenderSettingsPolicy::SettleAdapterQuality() {
    MeasureAdapterQuality();
    ApplyAdapterQualityOverrides();
    ApplyPlatformQualityPolicy();
    ClampToCapabilities();
}

} // namespace nfs::render

NFS_BIND_CODE(0x006df8f0, nfs::render::RenderSettingsPolicy::SettleAdapterQuality);
NFS_DIAGNOSTIC_CODE(0x006df8f0, nfs::render::RenderSettingsPolicy::SettleAdapterQuality);
