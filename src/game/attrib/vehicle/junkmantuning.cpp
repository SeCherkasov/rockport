#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/attrib/instances/default_value.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/vehicle/junkman_tuning_readback.h"
#include "game/attrib/vehicle/normalised_span_registry.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
long double UpgradeFraction_677f80(void* instance, int kind);
}

namespace nfs::attrib {
namespace {
typedef unsigned RawWord __attribute__((may_alias));

void Clear(volatile float& value) {
    *reinterpret_cast<volatile RawWord*>(&value) = 0u;
}

void AddWeight(volatile float& total, const volatile float& weight) {
    __asm__ volatile("flds %0\n\tfadds %1\n\tfstps %0"
                     : "+m"(total) : "m"(weight) : "st", "memory");
}

void AddWeightedComponent(volatile float& total, const volatile float& share,
                           const volatile float& weight) {
    __asm__ volatile("flds %1\n\tfmuls %2\n\tfadds %0\n\tfstps %0"
                     : "+m"(total) : "m"(share), "m"(weight) : "st", "memory");
}

void NormalizeComponent(volatile float& value, const volatile float& column) {
    __asm__ volatile(
        "flds %1\n\tfcomps " NFS_ASM_AT(sharedAttributeAndVehicleEpsilon, +0x0, 0x008a92d4) "\n\tfnstsw %%ax\n\t"
        "test $0x41,%%ah\n\tjnz 1f\n\t"
        "flds %0\n\tfdivs %1\n\tfstps %0\n\t1:"
        : "+m"(value) : "m"(column) : "eax", "cc", "st", "memory");
}

void CorrectComponent(volatile float& value, volatile float& low,
                       volatile float& high, const volatile float& running,
                       const volatile float& installed) {
    // The two FSTs publish binary32 values while retaining their wider x87
    // intermediates. The cap tests the unrounded product, including unordered.
    __asm__ volatile(
        "flds %[running]\n\tfcomps " NFS_ASM_AT(sharedAttributeAndVehicleEpsilon, +0x0, 0x008a92d4) "\n\t"
        "fnstsw %%ax\n\ttest $0x41,%%ah\n\tjnz 2f\n\t"
        "flds %[installed]\n\tfdivs %[running]\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tfsubs %[high]\n\t"
        "fmul %%st(1),%%st\n\tfadds %[high]\n\tfsts %[high]\n\t"
        "fsubs %[low]\n\tfmul %%st(1),%%st\n\t"
        "fmuls " NFS_ASM_AT(rdata_008A934C, +0x0, 0x008a934c) "\n\tfadds %[low]\n\tfstps %[low]\n\t"
        "fmuls " NFS_ASM_AT(rdata_008A934C, +0x0, 0x008a934c) "\n\tfadds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fmuls %[value]\n\tfcoms " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tfsts %[value]\n\t"
        "fnstsw %%ax\n\ttest $5,%%ah\n\tjnp 1f\n\t"
        "fstp %%st(0)\n\tflds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "1: fstps %[value]\n\t2:"
        : [value] "+m"(value), [low] "+m"(low), [high] "+m"(high)
        : [running] "m"(running), [installed] "m"(installed)
        : "eax", "cc", "memory");
}

void InterpolateComponent(volatile float& value, const volatile float& low,
                           const volatile float& high) {
    __asm__ volatile("flds %2\n\tfsubs %1\n\tfmuls %0\n\tfadds %1\n\tfstps %0"
                     : "+m"(value) : "m"(low), "m"(high) : "st", "memory");
}
}  // namespace

struct JunkmanTuningReadback::BlendState {
    CollectionHandle* handle;
    volatile RawWord* outputCell;
    volatile float* output;
    volatile float low[3];
    volatile float high[3];
    volatile float column[3];
    volatile float installed[3];
    volatile float running[3];
    volatile float share;
};

bool JunkmanTuningReadback::Blend(CollectionHandle*, float*) {
    __asm__ volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                     "add $4,%%esp\n\tret"
                     : : "i"(&JunkmanTuningReadback::BlendArguments) : "memory");
}

bool JunkmanTuningReadback::BlendArguments(volatile unsigned* arguments) {
    auto* const cells = reinterpret_cast<volatile RawWord*>(arguments);
    BlendState state;
    state.handle = reinterpret_cast<CollectionHandle*>(cells[0]);
    state.outputCell = &cells[1];
    if (!ReadBounds(state)) return false;
    BeginAccumulation(state);
    AccumulateSlots(state);
    NormalizeColumns(state);
    ApplyInstalledCorrection(state);
    PublishTriple(state);
    return true;
}

bool JunkmanTuningReadback::ReadBounds(BlendState& state) {
    Clear(state.low[0]);
    Clear(state.low[1]);
    Clear(state.low[2]);
    Clear(state.high[0]);
    Clear(state.high[1]);
    Clear(state.high[2]);
    // Preserve the inherited native raw-word port and the public float storage.
    if (!NormalisedSpanRegistry::ReadLowerWords(
            state.handle,
            reinterpret_cast<unsigned*>(const_cast<float*>(state.low)))) {
        return false;
    }
    return NormalisedSpanRegistry::ReadUpperWords(
        state.handle,
        reinterpret_cast<unsigned*>(const_cast<float*>(state.high)));
}

void JunkmanTuningReadback::BeginAccumulation(BlendState& state) {
    state.output = reinterpret_cast<volatile float*>(*state.outputCell);
    Clear(state.output[2]);
    Clear(state.output[1]);
    Clear(state.output[0]);
    for (unsigned i = 0; i != 3; ++i) Clear(state.column[i]);
    for (unsigned i = 0; i != 3; ++i) Clear(state.installed[i]);
    for (unsigned i = 0; i != 3; ++i) Clear(state.running[i]);
}

void JunkmanTuningReadback::AccumulateSlots(BlendState& state) {
    unsigned cursor = reinterpret_cast<unsigned>(NFS_AT(carUpgradeWeights,
        __builtin_offsetof(::nfs::copy::CarUpgradeWeights, rows[0].thirdComponentWeight)));
    __asm__ volatile("" : "+r"(cursor));
    for (unsigned slot = 0; slot != 7; ++slot, cursor += 12u) {
        const volatile float& weight0 = *reinterpret_cast<const volatile float*>(cursor - 8u);
        const volatile float& weight1 = *reinterpret_cast<const volatile float*>(cursor - 4u);
        const volatile float& weight2 = *reinterpret_cast<const volatile float*>(cursor);
        state.share = static_cast<float>(car::UpgradeFraction_677f80(state.handle,
                                                                   static_cast<int>(slot)));
        AddWeight(state.running[1], weight1);
        AddWeight(state.running[2], weight2);
        AddWeight(state.running[0], weight0);
        const volatile unsigned* flags =
            static_cast<const volatile unsigned*>(state.handle->ValuePointer(0xcdc136e8u, 0));
        if (flags == nullptr) flags = static_cast<const volatile unsigned*>(DefaultValuePtr(4));
        if ((*flags & (1u << slot)) != 0u) {
            AddWeight(state.installed[1], weight1);
            AddWeight(state.installed[2], weight2);
            AddWeight(state.installed[0], weight0);
        }
        AddWeight(state.column[1], weight1);
        AddWeightedComponent(state.output[1], state.share, weight1);
        AddWeight(state.column[2], weight2);
        AddWeightedComponent(state.output[2], state.share, weight2);
        AddWeight(state.column[0], weight0);
        AddWeightedComponent(state.output[0], state.share, weight0);
    }
}

void JunkmanTuningReadback::NormalizeColumns(BlendState& state) {
    NormalizeComponent(state.output[1], state.column[1]);
    NormalizeComponent(state.output[2], state.column[2]);
    NormalizeComponent(state.output[0], state.column[0]);
}

void JunkmanTuningReadback::ApplyInstalledCorrection(BlendState& state) {
    CorrectComponent(state.output[1], state.low[1], state.high[1], state.running[1], state.installed[1]);
    CorrectComponent(state.output[2], state.low[2], state.high[2], state.running[2], state.installed[2]);
    CorrectComponent(state.output[0], state.low[0], state.high[0], state.running[0], state.installed[0]);
}

void JunkmanTuningReadback::PublishTriple(BlendState& state) {
    InterpolateComponent(state.output[1], state.low[1], state.high[1]);
    InterpolateComponent(state.output[2], state.low[2], state.high[2]);
    InterpolateComponent(state.output[0], state.low[0], state.high[0]);
}

// Existing direct users outside this owner's finite migration keep the exact
// physical cdecl argument cells through this compatibility tail boundary.
bool __attribute__((naked)) BlendJunkmanTuning_67c570(void*, float*) {
    __asm__ volatile("jmp %P0" : : "i"(&JunkmanTuningReadback::Blend));
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x0067c570, nfs::attrib::JunkmanTuningReadback::Blend);
NFS_DIAGNOSTIC_CODE(0x0067c570, nfs::attrib::JunkmanTuningReadback::Blend);
