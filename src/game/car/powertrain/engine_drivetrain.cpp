#if defined(__i386__)
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/powertrain/engine_drivetrain.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) InertiaRecord {
    unsigned char unk_00[0x50];
    volatile float inertia;
};
static_assert(offsetof(InertiaRecord, inertia) == 0x50);
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
}  // namespace

long double EngineTuning::Inertia(const attrib::CollectionHandle* collection,
                                 unsigned char driven) {
    // Native loads the scale before following the collection's cached base.
    long double scale = Constant(driven != 0 ? NFS_AT(sharedUnitAndBaseInterface)
                                             : NFS_AT(rdata_008A9348));
    asm volatile("" : "+t"(scale) : : "memory");
    const unsigned base = reinterpret_cast<const volatile attrib::CollectionHandle*>(
        collection)->base;
    const auto* const record = reinterpret_cast<const InertiaRecord*>(base);
    long double value = static_cast<long double>(record->inertia) *
                        Constant(NFS_AT(sharedFloat0p025));
    asm volatile("" : "+t"(value) : : "memory");
    value += Constant(NFS_AT(sharedFloatQuarter));
    asm volatile("" : "+t"(value) : : "memory");
    return scale * value;
}

long double TransmissionRatioArray::Read(
        attrib::Array* held, const volatile unsigned& originalIndex) {
    const unsigned count = attrib::ArrayGetCount(held);
    const unsigned index = originalIndex;
    const volatile float* value;
    if (index < count) {
        const unsigned address = static_cast<unsigned>(
            reinterpret_cast<std::uintptr_t>(held)) + 8u + index * 4u;
        value = reinterpret_cast<const volatile float*>(address);
    } else {
        value = static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
    }
    return *value;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0066bb00, nfs::car::EngineTuning::Inertia);
NFS_DIAGNOSTIC_CODE(0x0066bb00, nfs::car::EngineTuning::Inertia);

#endif
