#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/attrib/collections/collection_handle.h"
#include <bit>
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/attrib/vehicle/junkman_tuning_application.h"
#include "game/attrib/vehicle/normalised_span_registry.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
bool BlendJunkmanSlot_678730(CollectionHandle* target, unsigned slot, int level,
                            float share);
long double CeilThroughFtol_5c8150(float value);
}  // namespace nfs::attrib
namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high);
}  // namespace nfs::math

namespace nfs::attrib {
namespace {
typedef unsigned RawWord __attribute__((may_alias));

unsigned ReadWord(const volatile float& value) {
    const unsigned word = *reinterpret_cast<const volatile RawWord*>(&value);
    __asm__ volatile("" : : : "memory");
    return word;
}
}  // namespace

struct JunkmanTuningApplication::Application {
    CollectionHandle* target;
    volatile RawWord* wantedCell;
    CollectionHandle work;
    volatile float low[3];
    volatile float high[3];
    volatile float position[3];
    bool volatile armed;
    bool applied;
};

bool JunkmanTuningApplication::Apply(CollectionHandle*, const void*) {
    __asm__ volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                     "add $4,%%esp\n\tret"
                     : : "i"(&JunkmanTuningApplication::ApplyArguments)
                     : "memory");
}

bool JunkmanTuningApplication::ApplyArguments(volatile unsigned* arguments) {
    auto* const cells = reinterpret_cast<volatile RawWord*>(arguments);
    Application application;
    application.target = reinterpret_cast<CollectionHandle*>(cells[0]);
    application.wantedCell = &cells[1];
    application.armed = false;
    application.applied = false;
    platform::RunWithRuntimeCleanup(&Complete, &ReleaseOnUnwind, &application);
    return application.applied;
}

void JunkmanTuningApplication::InitializeWork(Application& application) {
    CollectionHandle::CopyPhysicsVehicle(&application.work, application.target);
    // Native reads the low flags byte before arming its handle cleanup.
    const unsigned char ownsData =
        *reinterpret_cast<const volatile unsigned char*>(&application.work.flags) & 1u;
    __asm__ volatile("" : : : "memory");
    application.armed = true;
    if (ownsData != 0u) HandleStepToParent(&application.work);
}

bool JunkmanTuningApplication::ReadBounds(Application& application) {
    application.low[0] = 0.0f;
    application.low[1] = 0.0f;
    application.low[2] = 0.0f;
    application.high[0] = 0.0f;
    application.high[1] = 0.0f;
    application.high[2] = 0.0f;
    // Preserve the inherited native raw-word port and the public float storage.
    if (!NormalisedSpanRegistry::ReadLowerWords(
            &application.work,
            reinterpret_cast<unsigned*>(const_cast<float*>(application.low)))) {
        return false;
    }
    return NormalisedSpanRegistry::ReadUpperWords(
        &application.work,
        reinterpret_cast<unsigned*>(const_cast<float*>(application.high)));
}

float JunkmanTuningApplication::PositionFromWords(unsigned, unsigned, unsigned) {
    // Preserve the three binary32 arguments without an earlier FLD/FSTP pair.
    __asm__ volatile("jmp %P0" : : "i"(&math::InverseLerp_401ae0));
}

void JunkmanTuningApplication::ResolvePositions(Application& application) {
    // The first pair of bounds precedes the late incoming wanted-cell read.
    unsigned high = ReadWord(application.high[2]);
    unsigned low = ReadWord(application.low[2]);
    const auto* const wanted =
        reinterpret_cast<const volatile RawWord*>(*application.wantedCell);
    __asm__ volatile("" : : : "memory");
    unsigned value = wanted[2];
    application.position[2] = PositionFromWords(value, low, high);

    high = ReadWord(application.high[0]);
    low = ReadWord(application.low[0]);
    value = wanted[0];
    application.position[0] = PositionFromWords(value, low, high);

    high = ReadWord(application.high[1]);
    low = ReadWord(application.low[1]);
    value = wanted[1];
    application.position[1] = PositionFromWords(value, low, high);
}

bool JunkmanTuningApplication::ResolveSlotBlend(
    unsigned slot, const volatile float* positions, volatile float& rounded) {
    const volatile float* first;
    const volatile float* second = nullptr;
    const volatile float* third = nullptr;
    switch (slot) {
    case 1: first = &positions[1]; break;
    case 0:
    case 2: first = &positions[1]; second = &positions[0]; break;
    case 3:
    case 4: first = &positions[0]; second = &positions[2]; break;
    case 5:
    case 6: first = &positions[2]; break;
    default:
        first = &positions[1]; second = &positions[0]; third = &positions[2];
        break;
    }

    unsigned accepted;
    // Keep the native FST32 while the wide blend is still on ST0. The first
    // zero test uses that wide value; the second reloads the rounded word.
    __asm__ volatile(
        "flds (%[first])\n\t"
        "test %[second],%[second]\n\tjz 2f\n\t"
        "fadds (%[second])\n\t"
        "test %[third],%[third]\n\tjz 1f\n\t"
        "fadds (%[third])\n\tfmuls " NFS_ASM_AT(sharedFloatOneThird, +0x0, 0x00894c30) "\n\tjmp 2f\n\t"
        "1: fmuls " NFS_ASM_AT(sharedGeneralHalf, +0x0, 0x008933d4) "\n\t"
        "2: fcoms " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tfnstsw %%ax\n\t"
        "testb $5,%%ah\n\tjp 3f\n\t"
        "fsts %[rounded]\n\tflds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fcomp %%st(1)\n\tfnstsw %%ax\n\tfstp %%st(0)\n\t"
        "testb $0x41,%%ah\n\tjz 5f\n\tjmp 4f\n\t"
        "3: fstp %%st(0)\n\tmovl $0x3f800000,%[rounded]\n\t"
        "4: flds %[rounded]\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\ttestb $0x41,%%ah\n\tsetz %%al\n\t"
        "movzbl %%al,%%eax\n\tjmp 6f\n\t"
        "5: xor %%eax,%%eax\n\t6:"
        : "=&a"(accepted), [rounded] "=m"(rounded)
        : [first] "r"(first), [second] "r"(second), [third] "r"(third)
        : "cc", "st", "st(1)", "memory");
    return accepted != 0u;
}

long double JunkmanTuningApplication::CeilShareWord(unsigned) {
    __asm__ volatile("jmp %P0" : : "i"(&CeilThroughFtol_5c8150));
}

unsigned char JunkmanTuningApplication::ApplySlotWords(
    CollectionHandle*, unsigned, int, unsigned) {
    __asm__ volatile("jmp %P0" : : "i"(&BlendJunkmanSlot_678730));
}

bool JunkmanTuningApplication::ApplySlots(Application& application) {
    for (unsigned slot = 0; slot != 7u; ++slot) {
        volatile float rounded;
        if (!ResolveSlotBlend(slot, application.position, rounded)) continue;
        const int levels = JunkmanSlotOperations::ReadMaxLevel(application.target, std::bit_cast<int>(slot));
        if (levels <= 0) continue;
        volatile float share;
        __asm__ volatile("fildl %1\n\tfmuls %2\n\tfstps %0"
                         : "=m"(share) : "m"(levels), "m"(rounded)
                         : "st", "memory");
        const int level = math::IntegerConversion::ToInt32(
            CeilShareWord(ReadWord(share)));
        const unsigned rawShare = ReadWord(rounded);
        if (ApplySlotWords(&application.work, slot, level, rawShare) == 0u)
            return false;
    }
    return true;
}

void JunkmanTuningApplication::Finish(Application& application, bool applied) {
    application.armed = false;
    application.work.Release();
    application.applied = applied;
}

void JunkmanTuningApplication::Complete(void* payload) {
    auto& application = *static_cast<Application*>(payload);
    InitializeWork(application);
    if (!ReadBounds(application)) {
        Finish(application, false);
        return;
    }
    ResolvePositions(application);
    if (!ApplySlots(application)) {
        Finish(application, false);
        return;
    }
    HandleAssign(application.target, &application.work);
    Finish(application, true);
}

void JunkmanTuningApplication::ReleaseOnUnwind(void* payload) {
    auto& application = *static_cast<Application*>(payload);
    if (application.armed) {
        application.armed = false;
        application.work.Release();
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0067c310, nfs::attrib::JunkmanTuningApplication::Apply);
NFS_DIAGNOSTIC_CODE(0x0067c310, nfs::attrib::JunkmanTuningApplication::Apply);
