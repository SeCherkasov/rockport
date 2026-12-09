#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/slider_control.h"

#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementExtent_515520(void* element, float* across, float* down);
void ElementOrigin_514fd0(void* element, float* across, float* down);
void SetPair38_5155e0(void* element, unsigned first, unsigned second);

namespace {
long double Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

long double Load(const volatile float& value) {
    long double result;
    asm volatile("flds %1" : "=t"(result) : "m"(value) : "memory");
    return result;
}

unsigned Word(float value) {
    return __builtin_bit_cast(unsigned, value);
}

float Narrow(long double value) {
    volatile float result = static_cast<float>(value);
    return result;
}

void Place(void* element, unsigned across, unsigned down) {
    using PlaceOrigin = void(void*, unsigned, unsigned);
    CodeAt<PlaceOrigin>(0x00524cc0u)(element, across, down);
}
}  // namespace

void SliderControl::UpdateGeometry() {
    auto* const fields = static_cast<volatile SliderControl*>(this);
    const long double span = Load(fields->upper) - fields->lower;
    long double divisor = span;
    if (span == Constant(NFS_AT(sharedFloatZero))) {
        fields->upperWord = 0x3f800000u;
        divisor = Constant(NFS_AT(sharedUnitAndBaseInterface));
        fields->lowerWord = 0;
    }

    const long double current = Load(fields->value);
    void* const extentBar = fields->bar;
    const long double numerator = current - fields->lower;
    const float length = Narrow(numerator / divisor * fields->scale);
    float across;
    float down;
    float spare;
    ElementExtent_515520(extentBar, &down, &across);
    SetPair38_5155e0(extentBar, Word(length), Word(across));
    ElementOrigin_514fd0(fields->frame, &across, &down);
    ElementOrigin_514fd0(fields->frame, &spare, &down);

    const long double baselineValue = Load(down) - Constant(NFS_AT(sharedFloat12));
    void* const placedBar = fields->bar;
    down = Narrow(baselineValue);
    // The baseline word survives the later ScaleRead overwrite of down.
    const unsigned baselineWord = Word(down);
    const float barX = Narrow(Load(across) + Constant(NFS_AT(earlySharedFloatTwo)));
    Place(placedBar, Word(barX), baselineWord);

    void* const scaledBar = fields->bar;
    FEObject::ReadSurfaceScale(static_cast<FEObject*>(scaledBar), &spare, &down);
    FEObject::WriteSurfaceScale(
        static_cast<FEObject*>(scaledBar), Word(length), Word(down));

    const long double firstXValue = Load(across) - Constant(NFS_AT(sharedFrontendAndMathFloat1p5));
    void* const first = fields->firstMarker;
    const float firstX = Narrow(firstXValue);
    Place(first, Word(firstX), baselineWord);

    const long double secondSum = Load(across) + length;
    void* const second = fields->secondMarker;
    const float secondX = Narrow(secondSum - Constant(NFS_AT(sharedFloat7)));
    Place(second, Word(secondX), baselineWord);

    void* const output = fields->label;
    if (output != nullptr) {
        const int value = ::nfs::math::IntegerConversion::ToInt32(Load(fields->value));
        ::nfs::frontend::FEString::Format(
            output, reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089D748, 0x1c)),
            value);
    }
}

}  // namespace nfs::frontend
