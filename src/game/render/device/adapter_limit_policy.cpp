#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/render/device/render_settings_policy.h"
#include "platform/render/resources.h"
#include "game/render/device/adapter_tuning_table.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
long double Measure_6dd230();
}
namespace nfs::render {

namespace {

template<class T>
struct __attribute__((may_alias)) Cell { T value; };

template<class T>
T Read(unsigned address) {
    return reinterpret_cast<volatile Cell<T>*>(address)->value;
}

unsigned Field(const void* adapter, unsigned offset) {
    return reinterpret_cast<unsigned>(adapter) + offset;
}

long double SelectNativeMinimum(const volatile float& known, unsigned tierAddress) {
    auto& tier = reinterpret_cast<volatile Cell<float>*>(tierAddress)->value;
    long double selected;
    asm volatile(
        "flds %[tier]\n\t"
        "fcoms %[known]\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jnp 1f\n\t"
        "fstp %%st(0)\n\t"
        "flds %[known]\n\t"
        "1:"
        : "=t"(selected)
        : [tier] "m"(tier), [known] "m"(known)
        : "eax", "memory", "cc");
    return selected;
}

} // namespace

unsigned RenderSettingsPolicy::ProbeProcessorTierAddress() {
    static_cast<void>(::nfs::Named<long double()>(&::nfs::ai::Measure_6dd230)());
    // The probe publishes a signed 64-bit counter. Read the held high word
    // before the low word, matching its comparison protocol without overflow.
    const int high = Read<int>(NFS_AT(bss_00982918, 4));
    const unsigned low = Read<unsigned>(NFS_AT(bss_00982918));
    if (high < 0) { return NFS_AT(sharedUnitAndBaseInterface); }
    if (high > 0) { return NFS_AT(earlySharedFloatFour); }
    if (low < 0x578u) { return NFS_AT(sharedUnitAndBaseInterface); }
    if (low < 0x708u) { return NFS_AT(earlySharedFloatTwo); }
    if (low < 0x960u) { return NFS_AT(sharedFloat3); }
    return NFS_AT(earlySharedFloatFour);
}

long double RenderSettingsPolicy::AdapterLimit(const void* adapter) {
    const unsigned device = Read<unsigned>(Field(adapter, offsetof(platform::render::AdapterInfo, deviceId)));
    const unsigned vendor = Read<unsigned>(Field(adapter, offsetof(platform::render::AdapterInfo, vendorId)));
    // The lookup reply is rounded to m32 before the processor callback.
    volatile float known = AdapterTuningTable::Lookup(vendor, device);
    const unsigned tierAddress = ProbeProcessorTierAddress();
    long double selected = SelectNativeMinimum(known, tierAddress);

    // Callbacks can change this record. Exclusions use its fresh identity.
    const unsigned currentVendor = Read<unsigned>(Field(adapter, offsetof(platform::render::AdapterInfo, vendorId)));
    const bool excluded = currentVendor == 0x18cau || currentVendor == 0x8086u ||
        (currentVendor == 0x1002u &&
         Read<unsigned>(Field(adapter, offsetof(platform::render::AdapterInfo, deviceId))) == 0x5834u);
    if (excluded) {
        auto& zero = reinterpret_cast<volatile Cell<float>*>(
            NFS_AT(sharedFloatZero))->value;
        asm volatile(
            "fstp %%st(0)\n\t"
            "flds %[zero]"
            : "+t"(selected)
            : [zero] "m"(zero)
            : "memory");
    }
    return selected;
}

} // namespace nfs::render

NFS_BIND_CODE(0x006dd380, nfs::render::RenderSettingsPolicy::AdapterLimit);
NFS_DIAGNOSTIC_CODE(0x006dd380, nfs::render::RenderSettingsPolicy::AdapterLimit);
