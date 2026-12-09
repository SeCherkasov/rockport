#pragma once
#include "game/attrib/images/native_attribute_access.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
namespace nfs::audio {
// SpeechController::StartRequest714720 reads the authored byte, not float.
// Its FILD, FMUL0.1 and FMUL32767 precede _ftol; no additional clamp is made.
inline int NativeSpeechRequestLevel(const attrib::NativeAttributeAccess& attributes,
                                   const attrib::NativeAttributeAccess::Collection& collection) {
    const auto at=attributes.Value(collection,0xfe3254eau);
    const unsigned byte=attributes.image.Range(at,1)?attributes.image.bytes[at]:0;
    return math::WithPrecision([&]<class Real> {
        return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(
            math::IntegerFloatProduct<Real>(int(byte),.1f)*32767.f));
    });
}
}
