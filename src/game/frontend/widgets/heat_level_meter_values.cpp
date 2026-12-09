#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/heat_level_meter.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using Hash = unsigned(const char*, ...);

unsigned ReadWord(const float& value) {
    return *reinterpret_cast<const volatile Word*>(&value);
}
long double ReadFloat(const float& value) {
    return static_cast<const volatile float&>(value);
}
}  // namespace

void HeatLevelMeter::SetValue(float value) {
    SetValueArgument(value);
}
void HeatLevelMeter::SetValueArgument(float& valueArgument) {
    auto* const fields = static_cast<volatile HeatLevelMeter*>(this);
    long double selected = fields->minimum;
    const long double incoming = ReadFloat(valueArgument);
    if (incoming > selected) {
        selected = ReadFloat(valueArgument);
    }
    const unsigned upper = fields->maximumWord;
    *reinterpret_cast<volatile Word*>(&valueArgument) = upper;
    if (selected < ReadFloat(valueArgument)) {
        fields->value = selected;
    } else {
        fields->valueWord = ReadWord(valueArgument);
    }
}
void HeatLevelMeter::SetTarget(float target) {
    SetTargetArgument(target);
}
void HeatLevelMeter::SetTargetArgument(float& targetArgument) {
    auto* const fields = static_cast<volatile HeatLevelMeter*>(this);
    long double selected = fields->minimum;
    const unsigned previous = fields->targetWord;
    const long double incoming = ReadFloat(targetArgument);
    fields->previousTargetWord = previous;
    if (incoming > selected) {
        selected = ReadFloat(targetArgument);
    }
    const unsigned upper = fields->maximumWord;
    *reinterpret_cast<volatile Word*>(&targetArgument) = upper;
    if (selected < ReadFloat(targetArgument)) {
        fields->target = selected;
    } else {
        fields->targetWord = ReadWord(targetArgument);
    }
}
void HeatLevelMeter::Bind(const char* package, float minimum, float maximum,
                          float value, float target) {
    BindArguments(package, minimum, maximum, value, target);
}
void HeatLevelMeter::BindArguments(const char* const& packageArgument,
    const float& minimumArgument, const float& maximumArgument,
    const float& valueArgument, const float& targetArgument) {
    auto* const fields = static_cast<volatile HeatLevelMeter*>(this);
    const long double incoming = ReadFloat(valueArgument);
    const unsigned minimum = ReadWord(minimumArgument);
    volatile bool aboveMinimum = incoming > ReadFloat(minimumArgument);
    const unsigned maximum = ReadWord(maximumArgument);
    fields->minimumWord = minimum;
    fields->maximumWord = maximum;
    long double value = aboveMinimum ? ReadFloat(valueArgument) : ReadFloat(minimumArgument);
    if (!(value < ReadFloat(maximumArgument))) {
        value = ReadFloat(maximumArgument);
    }
    const unsigned previous = fields->targetWord;
    fields->value = value;
    const long double next = ReadFloat(targetArgument);
    fields->previousTargetWord = previous;
    volatile bool targetAboveMinimum = next > ReadFloat(minimumArgument);
    long double target = targetAboveMinimum ? ReadFloat(targetArgument) : ReadFloat(minimumArgument);
    if (!(target < ReadFloat(maximumArgument))) {
        target = ReadFloat(maximumArgument);
    }
    const char* const package = static_cast<const char* const volatile&>(packageArgument);
    fields->target = target;

    fields->levelImage = FEPackage::FindCurrentObjectByHash(package, 0x5ffee1d8u, FEObjectKind::Image);
    fields->overlayImage = FEPackage::FindCurrentObjectByHash(package, 0xe637955cu, FEObjectKind::Image);
    fields->indicatorObject = FEPackage::FindCurrentObjectByHash(package, 0xf2492598u);
    for (unsigned index = 0; index < 10; ++index) {
        const unsigned key = CodeAt<Hash>(0x00573140u)(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B79EC)), index + 1u);
        fields->leds[index] = FEPackage::FindCurrentObjectByHash(package, key, FEObjectKind::Image);
    }
}

void NFS_THISCALL HeatLevelMeter::SetValueStorage(HeatLevelMeter* self, float value) {
    self->SetValueArgument(value);
}
void NFS_THISCALL HeatLevelMeter::SetTargetStorage(HeatLevelMeter* self, float target) {
    self->SetTargetArgument(target);
}
void NFS_THISCALL HeatLevelMeter::BindStorage(HeatLevelMeter* self, const char* package, unsigned,
    float minimum, float maximum, float value, float target) {
    self->BindArguments(package, minimum, maximum, value, target);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a5a20, nfs::frontend::HeatLevelMeter::SetValueStorage);
NFS_DIAGNOSTIC_CODE(0x007a5a20, nfs::frontend::HeatLevelMeter::SetValueStorage);

NFS_BIND_CODE(0x007a5a60, nfs::frontend::HeatLevelMeter::SetTargetStorage);
NFS_DIAGNOSTIC_CODE(0x007a5a60, nfs::frontend::HeatLevelMeter::SetTargetStorage);

NFS_BIND_CODE(0x007aff10, nfs::frontend::HeatLevelMeter::BindStorage);
NFS_DIAGNOSTIC_CODE(0x007aff10, nfs::frontend::HeatLevelMeter::BindStorage);
