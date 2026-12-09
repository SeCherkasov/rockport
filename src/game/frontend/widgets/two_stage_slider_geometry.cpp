#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/two_stage_slider.h"

#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementExtent_515520(void* element, float* across, float* down);
void ElementOrigin_514fd0(void* element, float* across, float* down);
void SetPair38_5155e0(void* element, unsigned first, unsigned second);

namespace {
long double Load(const volatile float& value) {
    long double result;
    asm volatile("flds %1" : "=t"(result) : "m"(value) : "memory");
    return result;
}

long double Constant(unsigned address) {
    return Load(*reinterpret_cast<const volatile float*>(address));
}

float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

unsigned Word(const float& value) {
    unsigned result;
    __builtin_memcpy(&result, &value, sizeof result);
    return result;
}

void CopyWord(float& destination, const float& source) {
    __builtin_memcpy(&destination, &source, sizeof destination);
}

void Place(void* element, unsigned across, unsigned down) {
    using PlaceOrigin = void(void*, unsigned, unsigned);
    CodeAt<PlaceOrigin>(0x00524cc0u)(element, across, down);
}

void Scale(void* element, float* across, float* down) {
    FEObject::ReadSurfaceScale(static_cast<FEObject*>(element), across, down);
}

void StoreScale(void* element, unsigned across, unsigned down) {
    FEObject::WriteSurfaceScale(static_cast<FEObject*>(element), across, down);
}
}  // namespace

void TwoStageSlider::UpdateGeometry() {
    auto* const fields = static_cast<volatile TwoStageSlider*>(this);
    long double span = Load(fields->control.upper) - fields->control.lower;
    if (span == Constant(NFS_AT(sharedFloatZero))) {
        fields->control.upperWord = 0x3f800000u;
        span = Constant(NFS_AT(sharedUnitAndBaseInterface));
        fields->control.lowerWord = 0;
    }

    const long double reciprocalValue = Constant(NFS_AT(sharedUnitAndBaseInterface)) / span;
    void* const bar = fields->control.bar;
    const float reciprocal = Narrow(reciprocalValue);
    const float fraction = Narrow(
        (Load(fields->control.value) - fields->control.lower) *
        Load(reciprocal) * fields->control.scale);

    // Retain the existing C++ zero seed: native leaves these first two scratch
    // words unspecified. Later callbacks receive the words last held there.
    float extentAcross = 0.0f;
    float extentDown = 0.0f;
    ElementExtent_515520(bar, &extentAcross, &extentDown);
    SetPair38_5155e0(bar, Word(fraction), Word(extentDown));

    float originAcross;
    float originDown;
    CopyWord(originAcross, extentDown);
    CopyWord(originDown, extentAcross);
    ElementOrigin_514fd0(fields->control.frame, &originAcross, &originDown);

    float secondAcross;
    float secondDown;
    CopyWord(secondAcross, originDown);
    CopyWord(secondDown, fraction);
    ElementOrigin_514fd0(fields->control.frame, &secondAcross, &secondDown);
    const unsigned baselineWord = Word(secondDown);
    Place(fields->control.bar, Word(originAcross), baselineWord);

    void* const scaledBar = fields->control.bar;
    float scaledAcross;
    float scaledDown;
    CopyWord(scaledAcross, secondAcross);
    CopyWord(scaledDown, secondDown);
    Scale(scaledBar, &scaledAcross, &scaledDown);
    StoreScale(scaledBar, Word(fraction), Word(scaledDown));

    const long double secondaryValue =
        Load(fields->secondaryValue) - fields->control.lower;
    void* const marker = fields->control.unkC;
    const float secondaryFraction = Narrow(secondaryValue * Load(reciprocal));
    const float markerX = Narrow(
        Load(secondaryFraction) * fields->control.scale + Load(originAcross));
    Place(marker, Word(markerX), baselineWord);

    void* const caption = fields->control.label;
    if (caption != nullptr) {
        const int value = ::nfs::math::IntegerConversion::ToInt32(
            Load(fields->control.value));
        ::nfs::frontend::FEString::Format(
            caption, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
            value);
    }

    void* const second = fields->secondBar;
    if (second == nullptr) {
        return;
    }
    const float secondLength = Narrow(
        Load(secondaryFraction) * fields->control.scale);
    float secondExtentAcross;
    float secondExtentDown;
    CopyWord(secondExtentAcross, scaledAcross);
    CopyWord(secondExtentDown, secondaryFraction);
    ElementExtent_515520(second, &secondExtentAcross, &secondExtentDown);
    SetPair38_5155e0(second, Word(secondLength), Word(secondExtentDown));

    void* const scaledSecond = fields->secondBar;
    float secondScaledAcross;
    float secondScaledDown;
    CopyWord(secondScaledAcross, secondExtentAcross);
    CopyWord(secondScaledDown, secondExtentDown);
    Scale(scaledSecond, &secondScaledAcross, &secondScaledDown);
    StoreScale(scaledSecond, Word(secondLength), Word(secondScaledDown));
    Place(fields->secondBar, Word(originAcross), baselineWord);
}

}  // namespace nfs::frontend
