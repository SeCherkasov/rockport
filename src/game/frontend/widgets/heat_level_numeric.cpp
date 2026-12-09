#include "game/frontend/widgets/heat_level_numeric.h"
#include "game/math/precision_arithmetic.h"
#include <cstdio>

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::frontend {
namespace {
using Word = unsigned __attribute__((may_alias));
using Number = math::Calculation;
Number Load(const volatile float& value) { return static_cast<Number>(value); }
unsigned ReadWord(const float& value) { return *reinterpret_cast<const volatile Word*>(&value); }
unsigned NumberKey(const char* format, double value) {
    char text[0x100];
    std::sprintf(text, format, value);
    return str::Hash(text);
}
unsigned LedKey(const char* format, unsigned value) {
    char text[0x100];
    std::sprintf(text, format, value);
    return str::Hash(text);
}
}
void HeatLevelMeterState::Initialize() {
    minimumWord = 0; valueWord = 0; targetWord = 0; previousTargetWord = 0;
    maximumWord = 0x3f800000u;
    levelImage = nullptr; indicatorObject = nullptr;
    for (auto& led : leds) led = nullptr;
    // As in 7A59D0, the overlay reference is acquired only by Bind.
}
void HeatLevelMeterState::SetValue(float incoming) { SetValueArgument(incoming); }
void HeatLevelMeterState::SetTarget(float incoming) { SetTargetArgument(incoming); }
void HeatLevelMeterState::SetValueArgument(float& incoming) {
    Number selected = Load(minimum);
    if (Load(incoming) > selected) selected = Load(incoming);
    *reinterpret_cast<volatile Word*>(&incoming) = maximumWord;
    if (selected < Load(incoming)) value = math::StoreCalculation32(selected);
    else valueWord = ReadWord(incoming);
}
void HeatLevelMeterState::SetTargetArgument(float& incoming) {
    Number selected = Load(minimum);
    const unsigned previous = targetWord;
    const Number next = Load(incoming);
    previousTargetWord = previous;
    if (next > selected) selected = Load(incoming);
    *reinterpret_cast<volatile Word*>(&incoming) = maximumWord;
    if (selected < Load(incoming)) target = math::StoreCalculation32(selected);
    else targetWord = ReadWord(incoming);
}
void HeatLevelMeterState::Bind(const char* package, float low, float high, float current, float next) {
    BindArguments(package, low, high, current, next);
}
void HeatLevelMeterState::BindArguments(const char* const& packageArgument,
    const float& low, const float& high, const float& current, const float& next) {
    const Number incoming = Load(current);
    const unsigned minimum = ReadWord(low);
    volatile bool aboveMinimum = incoming > Load(low);
    const unsigned maximum = ReadWord(high);
    minimumWord = minimum;
    maximumWord = maximum;
    Number selected = aboveMinimum ? Load(current) : Load(low);
    if (!(selected < Load(high))) selected = Load(high);
    const unsigned previous = targetWord;
    value = math::StoreCalculation32(selected);
    const Number incomingTarget = Load(next);
    previousTargetWord = previous;
    volatile bool targetAboveMinimum = incomingTarget > Load(low);
    Number selectedTarget = targetAboveMinimum ? Load(next) : Load(low);
    if (!(selectedTarget < Load(high))) selectedTarget = Load(high);
    const char* const package = static_cast<const char* const volatile&>(packageArgument);
    target = math::StoreCalculation32(selectedTarget);
    levelImage = publication->Find(package, 0x5ffee1d8u, 1);
    overlayImage = publication->Find(package, 0xe637955cu, 1);
    indicatorObject = publication->Find(package, 0xf2492598u, 0);
    for (unsigned index = 0; index != 10; ++index)
        leds[index] = publication->Find(package, LedKey(data->ledFormat, index + 1), 1);
}
void HeatLevelMeterState::Refresh() {
    math::WithPrecision([&]<class Real>() {
        const auto round = [](Number value) { return math::RoundCalculation<Real>(value); };
        const float one = *data->one;
        volatile float level = one;
        const Number initialFloor = Load(minimum);
        volatile float floor = math::StoreCalculation32(initialFloor);
        const Number heat = Load(target);
        Number shown = Load(one);
        if (round(heat - initialFloor) >= Load(one)) {
            Number low = initialFloor;
            Number counted = Load(one);
            do {
                low = round(low + Load(*data->one));
                counted = round(counted + Load(*data->one));
            } while (round(heat - low) >= Load(*data->one));
            level = math::StoreCalculation32(counted);
            floor = math::StoreCalculation32(low);
            if (counted < Load(*data->five)) shown = counted;
            else { shown = Load(*data->five); level = *data->five; }
        }
        const char* const format = data->levelFormat;
        const unsigned levelKey = NumberKey(format, static_cast<double>(shown));
        publication->Texture(levelImage, levelKey);
        const unsigned overlayKey = NumberKey(format, static_cast<double>(level));
        publication->Texture(overlayImage, overlayKey);
        const Number previous = Load(previousTarget);
        const Number current = Load(target);
        if (!(current == previous)) publication->Script(overlayImage, 0x209c24u);
        const Number next = round(Load(floor) + Load(*data->one));
        level = math::StoreCalculation32(next);
        if (!(next >= Load(floor))) return;
        for (int remaining = 10; remaining >= 0;) {
            --remaining;
            level = math::StoreCalculation32(round(Load(level) - Load(*data->tenth)));
            const Number test = round(Load(level) + Load(*data->epsilon));
            const unsigned script = test >= Load(value) ? 0xccfau :
                test >= Load(target) ? 0x13ff6cu : 0x63cu;
            publication->Script(remaining >= 0 ? leds[remaining] : overlayImage, script);
            if (!(Load(level) >= Load(floor))) break;
        }
    });
}
} // namespace nfs::frontend
