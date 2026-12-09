#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "game/frontend/widgets/speedometer_group.h"
#include "game/frontend/widgets/festring.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned, unsigned);
void ClearSubtree(void*);
void MarkSubtree(void*);
namespace {
typedef float Float __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
const float& Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
// The profile pointer is held before FLDS; its unit byte is read between
// FLDS and FABS. The extended spill does not narrow the magnitude.
long double Magnitude(const volatile Float& speed, const volatile unsigned char& unit,
                      unsigned char& mode) {
    long double result;
    unsigned char loaded;
    asm volatile("flds %2\n\tmovb %3, %1\n\tfabs\n\tfstpt %0"
                 : "=m"(result), "=&q"(loaded) : "m"(speed), "m"(unit) : "st", "memory");
    mode = loaded;
    return result;
}
void ScaleSpeed(long double magnitude, const float& scale, volatile float& speed) {
    asm volatile("fldt %1\n\tfmuls %2\n\tfstps %0" : "=m"(speed)
                 : "m"(magnitude), "m"(scale) : "st", "memory");
}
long double Hundreds(const volatile float& speed) {
    long double result;
    const float& scale = Constant(NFS_AT(earlySharedFloat0p01));
    asm volatile("flds %1\n\tfmuls %2\n\tfstpt %0" : "=m"(result)
                 : "m"(speed), "m"(scale) : "st", "memory");
    return result;
}
long double Tens(int hundreds, const volatile float& speed, volatile float& remainder) {
    long double result;
    const float& hundred = Constant(NFS_AT(earlySharedFloatHundred));
    const float& tenth = Constant(NFS_AT(rdata_0089F24C));
    // FSTS rounds the units' remainder but keeps the original extended
    // remainder on the x87 stack for the tens' multiplication.
    asm volatile("fildl %2\n\tfmuls %4\n\tfsubrs %3\n\tfsts %1\n\t"
                 "fmuls %5\n\tfstpt %0" : "=m"(result), "=m"(remainder)
                 : "m"(hundreds), "m"(speed), "m"(hundred), "m"(tenth) : "st", "memory");
    return result;
}
long double Units(int tens, const volatile float& remainder) {
    long double result;
    const float& ten = Constant(NFS_AT(earlySharedFloatTen));
    asm volatile("fildl %1\n\tfmuls %3\n\tfsubrs %2\n\tfstpt %0" : "=m"(result)
                 : "m"(tens), "m"(remainder), "m"(ten) : "st", "memory");
    return result;
}
}
void SpeedometerGroup::Update() {
    auto* const fields = static_cast<volatile SpeedometerGroup*>(this);
    void* const session = *reinterpret_cast<Pointer volatile*>(NFS_AT(bss_0091CF90));
    void* const profile = At<Pointer>(session, 0x10);
    unsigned char mode;
    const long double magnitude = Magnitude(*reinterpret_cast<volatile Float*>(&fields->speedBits),
                                            At<unsigned char>(profile, 0x3b), mode);
    volatile float speed;
    unsigned wording;
    if (mode == 1) {
        ScaleSpeed(magnitude, Constant(NFS_AT(sharedKilometresPerHourPerMetrePerSecond)), speed);
        wording = FindByHash(0, 0x8569a25fu);
    } else {
        ScaleSpeed(magnitude, Constant(NFS_AT(sharedMilesPerHourPerMetrePerSecond)), speed);
        wording = FindByHash(0, 0x8569ab44u);
    }
    if (wording == 0) wording = FindByHash(0, 0x9bb9ccc3u);
    FEString::Format(fields->unitsCaption, reinterpret_cast<const char*>(wording));
    const int hundreds = math::IntegerConversion::ToInt32(Hundreds(speed));
    volatile float remainder;
    const int tens = math::IntegerConversion::ToInt32(Tens(hundreds, speed, remainder));
    const char* const format = reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c));
    FEString::Format(fields->hundredsDigit, format, hundreds);
    FEString::Format(fields->tensDigit, format, tens);
    const int units = math::IntegerConversion::ToInt32(Units(tens, remainder));
    FEString::Format(fields->unitsDigit, format, units);
    void* const hundredsLabel = fields->hundredsDigit;
    if (hundreds > 0) {
        ClearSubtree(hundredsLabel);
        ClearSubtree(fields->tensDigit);
    } else {
        MarkSubtree(hundredsLabel);
        const bool showTens = tens > 0;
        void* const tensLabel = fields->tensDigit;
        if (showTens) ClearSubtree(tensLabel);
        else MarkSubtree(tensLabel);
    }
    ClearSubtree(fields->unitsDigit);
}

void NFS_THISCALL SpeedometerGroup::UpdateStorage(SpeedometerGroup* self, unsigned) {
    self->Update();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057a540, nfs::frontend::SpeedometerGroup::UpdateStorage);
NFS_DIAGNOSTIC_CODE(0x0057a540, nfs::frontend::SpeedometerGroup::UpdateStorage);
