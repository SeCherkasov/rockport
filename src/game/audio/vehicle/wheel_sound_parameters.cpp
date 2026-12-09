#if defined(__x86_64__)
#include "game/audio/vehicle/wheel_sound_controller.h"
namespace nfs::audio {
void WheelSoundController::UpdateTireParameters() {UpdateWheelSoundParameters(*this);}
void WheelSoundController::UpdateEmitterPositions() {UpdateWheelSoundPositions(*this);}
void WheelSoundController::UpdateSurfaceCollections() {UpdateWheelSoundSurfaces(*this);}
const float* WheelSoundController::GetWheelPosition(int first,int selector) {return selector==2?(first==0?leadPoint:trailPoint):telemetry->position;}
const WheelSoundTelemetry* WheelSoundController::Records() const {return telemetry;}
}
#else
#include "game/audio/vehicle/wheel_sound_controller.h"
#include "game/audio/vehicle/vehicle_sound_state.h"
#include "core/original.h"
#include "core/field.h"
#include "game/attrib/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);        // 0.0f
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);         // 1.0f
constexpr auto kLowBound = NFS_DATA_LOCATION(rdata_008974A8);    // -1023.0f
constexpr auto kHighBound = NFS_DATA_LOCATION(rdata_00897184);   // 1023.0f

constexpr auto kOutLow = NFS_DATA_LOCATION(data_008EEB08);      // 0.0f
constexpr auto kOutHigh = NFS_DATA_LOCATION(data_008EEB0C);     // 1023.0f
constexpr auto kInLow = NFS_DATA_LOCATION(data_008EEB10);
constexpr auto kInHigh = NFS_DATA_LOCATION(data_008EEB14);

constexpr auto kFirstScale = NFS_DATA_LOCATION(data_008EE6B0);  // 200.0f
constexpr auto kSecondScale = NFS_DATA_LOCATION(data_008EE6B4); // 81.0f

constexpr auto kTraceValue = NFS_DATA_LOCATION(data_008EEB18);
constexpr auto kTraceLevel = NFS_DATA_LOCATION(data_008EEB1C);
constexpr auto kTraceFlag = NFS_DATA_LOCATION(data_008EEB20);

// The record's four blocks: 0x44 apart, the first at +0xBC.
constexpr unsigned kFirstBlock = 0xbcu;
constexpr unsigned kBlockStride = 0x44u;

}

// 0x004c4b90: retain the wide lower tests and rounded upper tests.
void WheelSoundController::UpdateTireParameters() {
    UpdateEmitterPositions();
    UpdateSurfaceCollections();

    void* const record = At<void*>(base.owner, 0x34);

    endPairActive = 1;
    if (At<unsigned>(record, 0x0cc) == 0u &&
        At<unsigned>(record, 0x198) == 0u) {
        endPairActive = 0;
    }
    middlePairActive = 1;
    if (At<unsigned>(record, 0x110) == 0u &&
        At<unsigned>(record, 0x154) == 0u) {
        middlePairActive = 0;
    }

    middlePairTotals[0] = 0.0f;
    middlePairTotals[1] = 0.0f;
    endPairTotals[0] = 0.0f;
    endPairTotals[1] = 0.0f;

    for (unsigned index = 0; index < 4u; ++index) {
        void* const block = &At<unsigned char>(
            At<void*>(base.owner, 0x34),
            kFirstBlock + index * kBlockStride);

        magnitudes[index] =
            __builtin_fabsf(At<float>(block, 0x0c));

        // The pair the original carries as two raw words.
        float pair[2];
        ::nfs::StoreWord(pair, 0, At<unsigned>(block, 0x00));
        ::nfs::StoreWord(pair, 4, At<unsigned>(block, 0x04));

        const float reading = At<float>(block, 0x3c);
        Global<float>(NFS_LOCATION_ADDRESS(kTraceValue)) = reading;

        const long double wideFraction =
            (reading - Global<float>(NFS_LOCATION_ADDRESS(kInLow))) /
            (Global<float>(NFS_LOCATION_ADDRESS(kInHigh)) - Global<float>(NFS_LOCATION_ADDRESS(kInLow)));
        volatile float fractionSlot = static_cast<float>(wideFraction);
        const float fraction = fractionSlot;

        float level;
        if (!(wideFraction > Global<float>(NFS_LOCATION_ADDRESS(kZero)))) {
            level = Global<float>(NFS_LOCATION_ADDRESS(kZero));
        } else if (Global<float>(NFS_LOCATION_ADDRESS(kOne)) < fraction) {
            level = Global<float>(NFS_LOCATION_ADDRESS(kOne));
        } else {
            level = fraction;
        }

        Global<unsigned char>(NFS_LOCATION_ADDRESS(kTraceFlag)) = 0;

        const long double published =
            level * (Global<float>(NFS_LOCATION_ADDRESS(kOutHigh)) - Global<float>(NFS_LOCATION_ADDRESS(kOutLow))) +
            Global<float>(NFS_LOCATION_ADDRESS(kOutLow));
        Global<float>(NFS_LOCATION_ADDRESS(kTraceLevel)) = static_cast<float>(published);
        levels[index] = static_cast<float>(published);

        if (At<unsigned>(block, 0x10) != 0u) {
            if (index == 0u || index == 3u) {
                endPairTotals[0] = endPairTotals[0] + pair[0];
                endPairTotals[1] = pair[1] + endPairTotals[1];
            } else {
                middlePairTotals[0] = pair[0] + middlePairTotals[0];
                middlePairTotals[1] = pair[1] + middlePairTotals[1];
            }
        }

        const long double wideFirst = Global<float>(NFS_LOCATION_ADDRESS(kFirstScale)) * pair[0];
        volatile float firstSlot = static_cast<float>(wideFirst);
        const float firstRounded = firstSlot;
        if (!(wideFirst > Global<float>(NFS_LOCATION_ADDRESS(kLowBound)))) {
            forces[index].longitudinal = Global<float>(NFS_LOCATION_ADDRESS(kLowBound));
        } else if (Global<float>(NFS_LOCATION_ADDRESS(kHighBound)) < firstRounded) {
            forces[index].longitudinal = Global<float>(NFS_LOCATION_ADDRESS(kHighBound));
        } else {
            forces[index].longitudinal = firstRounded;
        }

        const long double wideSecond = Global<float>(NFS_LOCATION_ADDRESS(kSecondScale)) * pair[1];
        volatile float secondSlot = static_cast<float>(wideSecond);
        const float secondRounded = secondSlot;
        if (!(wideSecond > Global<float>(NFS_LOCATION_ADDRESS(kLowBound)))) {
            forces[index].lateral = Global<float>(NFS_LOCATION_ADDRESS(kLowBound));
        } else if (Global<float>(NFS_LOCATION_ADDRESS(kHighBound)) < secondRounded) {
            forces[index].lateral = Global<float>(NFS_LOCATION_ADDRESS(kHighBound));
        } else {
            forces[index].lateral = secondRounded;
        }
    }
}

namespace {
template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. A `const float` name is
// not a narrowing at -O3 when the expression is already made of floats, and a
// cast is not one either; the volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}

// 0x004bb580: the second owner/frame lookup remains a fresh read.
void WheelSoundController::UpdateEmitterPositions() {
    const void* frame = At<const void*>(base.owner, 0x34);
    if (At<int>(frame, 0x228) == 3) { return; }

    const void* again = At<const void*>(base.owner, 0x34);

    const long double leadAhead =
        Wide(Constant(NFS_AT_INT(data_008EE6A8))) * At<float>(again, 0x20);
    const float acrossAhead =
        Narrow(Constant(NFS_AT_INT(data_008EE6A8)) * At<float>(again, 0x24));
    const float throughAhead =
        Narrow(Constant(NFS_AT_INT(data_008EE6A8)) * At<float>(again, 0x28));

    const float leadUp = Narrow(Constant(NFS_AT_INT(data_008EE6AC)) * At<float>(frame, 0x10));
    const float acrossUp =
        Narrow(Constant(NFS_AT_INT(data_008EE6AC)) * At<float>(frame, 0x14));
    const float throughUp =
        Narrow(Constant(NFS_AT_INT(data_008EE6AC)) * At<float>(frame, 0x18));

    // Both points are worked out whole before either is published, and the
    // third component goes out first. What is published is then read back and
    // lifted; the read-back value is carried in a narrow name of its own,
    // because GCC forwards a stored value past memory with its excess
    // precision still on it and the original has none left by then.
    {
        const long double lead = At<float>(again, 0x40) - leadAhead;
        const long double across =
            At<float>(again, 0x44) - Wide(acrossAhead);
        const float through =
            Narrow(At<float>(again, 0x48) - Wide(throughAhead));
        const float placedLead = Narrow(lead);
        const float placedAcross = Narrow(across);
        trailPoint[2] = through;
        trailPoint[0] = placedLead;
        trailPoint[1] = placedAcross;

        trailPoint[0] = leadUp + Wide(placedLead);
        trailPoint[1] = acrossUp + Wide(placedAcross);
        trailPoint[2] = throughUp + Wide(through);
    }

    {
        const long double lead = leadAhead + At<float>(again, 0x40);
        const long double across = acrossAhead + Wide(At<float>(again, 0x44));
        const float through =
            Narrow(throughAhead + Wide(At<float>(again, 0x48)));
        const float placedLead = Narrow(lead);
        const float placedAcross = Narrow(across);
        leadPoint[2] = through;
        leadPoint[0] = placedLead;
        leadPoint[1] = placedAcross;

        leadPoint[0] = leadUp + Wide(placedLead);
        leadPoint[1] = acrossUp + Wide(placedAcross);
        leadPoint[2] = throughUp + Wide(through);
    }
}

void* WheelSoundController::GetWheelPosition(int first, int selector) {
    if (selector == 2) return first == 0 ? leadPoint : trailPoint;
    return reinterpret_cast<unsigned char*>(Records()) + 0x40;
}

VehicleSoundState* WheelSoundController::Records() const {
    return *reinterpret_cast<VehicleSoundState**>(static_cast<unsigned char*>(base.owner) + 0x34);
}
}  // namespace nfs::audio
#endif
