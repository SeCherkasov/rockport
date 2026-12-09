#if defined(__i386__)
#include "game/attrib/database/attribute_entries.h"
#include "game/car/powertrain/enginespline.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }
inline long double Wide(float value) { return value; }

using CountSamplesFn = unsigned NFS_THISCALL(void* self);
using SampleFn = long double NFS_THISCALL(void* self, unsigned index);

}  // namespace

// Only the already rounded inputs cross the two algorithm phases.
struct EngineSpline::StageSpeedInputs {
    void* record;
    float mean;
    float ratio;
    float first;
    float second;
};

// 0x006A1560: ECX is the interface at EngineSpline +0x54, RET4, no reply.
void NFS_THISCALL EngineSpline::ChooseStageSpeed(void* self, float argument) {
    StageSpeedInputs inputs;
    if (!PrepareStageSpeed(self, argument, inputs)) {
        return;
    }
    SelectAndPublishStageSpeed(self, argument, inputs);
}

bool EngineSpline::PrepareStageSpeed(void* self, const float& argument,
                                     StageSpeedInputs& inputs) {
    auto* const spline = reinterpret_cast<EngineSpline*>(
        static_cast<unsigned char*>(self) - 0x54);
    float total = 0.0f;
    if (spline->field_d4 == nullptr) {
        return false;
    }

    void* const samples = spline->field_d4;
    const unsigned count =
        reinterpret_cast<CountSamplesFn*>(VtableOf(samples)[0x8 / 4])(samples);
    for (unsigned index = 0; index < count; ++index) {
        void* const source = spline->field_d4;
        const long double one =
            reinterpret_cast<SampleFn*>(VtableOf(source)[0x68 / 4])(source,
                                                                    index);
        total = static_cast<float>(one + total);
    }

    const long double meanWide = total / static_cast<long double>(count);
    volatile float meanSlot = static_cast<float>(meanWide);
    inputs.mean = meanSlot;
    // The stored mean is rounded; the refusal still sees the wide quotient.
    if (meanWide <= NFS_OBJ(sharedFloatZero)) {
        return false;
    }

    inputs.record = spline->field_e0;
    inputs.ratio = static_cast<float>(Wide(argument) / inputs.mean);
    inputs.first = static_cast<float>(Wide(At<float>(inputs.record, 0x58u)) *
                                      NFS_OBJ(rdata_008A9398));
    inputs.second = static_cast<float>(Wide(At<float>(inputs.record, 0x5cu)) *
                                       NFS_OBJ(rdata_008A9398));
    return true;
}

void EngineSpline::SelectAndPublishStageSpeed(void* self, const float& argument,
                                             const StageSpeedInputs& inputs) {
    // The stage is an unsigned word over field_68; +0x74 is a float view
    // of field_c8. Keep their original views without adding volatile accesses.
    if (argument == NFS_OBJ(sharedFloatZero)) {
        At<unsigned>(self, 0x1cu) = 0u;
        At<unsigned>(self, 0x14u) = 2u;
        At<float>(self, 0x74u) = static_cast<float>(
            Wide(At<float>(inputs.record, 0x5cu)) * NFS_OBJ(rdata_008A9398));
        return;
    }

    if (argument < NFS_OBJ(sharedFloatZero)) {
        At<unsigned>(self, 0x14u) = 0u;
        At<unsigned>(self, 0x1cu) = 0u;
    } else {
        At<unsigned>(self, 0x14u) = 2u;
        unsigned index = 2u;
        if (::nfs::attrib::ArrayGetCount(
            reinterpret_cast<const ::nfs::attrib::Array*>(At<void*>(self, 0xa0u))) >
            index) {
            do {
                unsigned char* const array =
                    At<unsigned char*>(self, 0xa0u);
                const float* value;
                if (index < ::nfs::attrib::ArrayGetCount(
                    reinterpret_cast<const ::nfs::attrib::Array*>(array))) {
                    value = reinterpret_cast<const float*>(array + 0x8u +
                                                           index * 4u);
                } else {
                    value = static_cast<const float*>(::nfs::attrib::DefaultValuePtr(4u));
                }
                const long double scaled =
                    Wide(At<float>(At<void*>(self, 0xa0u), 0x80u)) * *value;
                if (scaled > NFS_OBJ(sharedFloatZero) &&
                    Wide(inputs.first) / scaled * inputs.mean < argument) {
                    At<unsigned>(self, 0x14u) = index;
                }
                ++index;
            } while (index < ::nfs::attrib::ArrayGetCount(
                                 reinterpret_cast<const ::nfs::attrib::Array*>(At<void*>(self, 0xa0u))));
        }
    }

    unsigned char* const array = At<unsigned char*>(self, 0xa0u);
    const unsigned stage = At<unsigned>(self, 0x14u);
    const float* value;
    if (stage < ::nfs::attrib::ArrayGetCount(reinterpret_cast<const ::nfs::attrib::Array*>(array))) {
        value = reinterpret_cast<const float*>(array + stage * 4u + 0x8u);
    } else {
        value = static_cast<const float*>(::nfs::attrib::DefaultValuePtr(4u));
    }
    const long double carried =
        Wide(At<float>(At<void*>(self, 0xa0u), 0x80u)) * *value * inputs.ratio;
    At<float>(self, 0x74u) = static_cast<float>(
        carried * ((Wide(inputs.first) - inputs.second) / inputs.first) +
        inputs.second);
}

namespace {
const EngineSpline& SplineShiftOwner(const sim::RegisteredInterface* face) {
    return *reinterpret_cast<const EngineSpline*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(EngineSpline, shiftListener));
}
}  // namespace

__attribute__((noipa))
int NFS_THISCALL ReadSplineListenerSelectedGear(const sim::RegisteredInterface* listener) {
    static_assert(offsetof(EngineSpline, selectedGear) - offsetof(EngineSpline, shiftListener) == 0x1c);
    return SplineShiftOwner(listener).selectedGear;
}

__attribute__((naked, noipa)) unsigned NFS_THISCALL SplineShiftDefaultSlot11(
    const sim::RegisteredInterface*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

unsigned NFS_THISCALL SplineSelectedGearIsZero(const sim::RegisteredInterface* listener) {
    return SplineShiftOwner(listener).selectedGear == 0;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a1560, nfs::car::EngineSpline::ChooseStageSpeed);
NFS_DIAGNOSTIC_CODE(0x006a1560, nfs::car::EngineSpline::ChooseStageSpeed);

NFS_BIND_CODE(0x006a1260, nfs::car::ReadSplineListenerSelectedGear);
NFS_DIAGNOSTIC_CODE(0x006a1260, nfs::car::ReadSplineListenerSelectedGear);

NFS_BIND_CODE(0x006a1250, nfs::car::SplineSelectedGearIsZero);
NFS_DIAGNOSTIC_CODE(0x006a1250, nfs::car::SplineSelectedGearIsZero);

NFS_BIND_CODE(0x006a12b0, nfs::car::SplineShiftDefaultSlot11);
NFS_DIAGNOSTIC_CODE(0x006a12b0, nfs::car::SplineShiftDefaultSlot11);

#endif
