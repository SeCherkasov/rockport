#include "game/frontend/widgets/hud_numeric.h"
#if defined(__x86_64__)
#include "game/frontend/animation/elapsed_time.h"
#include "game/race/parameters/race_type_view.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cmath>

namespace nfs::frontend {
namespace {
using Number = math::Calculation;
Number Wide(unsigned bits) { return static_cast<Number>(std::bit_cast<float>(bits)); }
Number Load(float value) { return static_cast<Number>(value); }
unsigned Bits(float value) { return std::bit_cast<unsigned>(value); }
}
unsigned SpeedometerGroup::SetSpeed(unsigned bits) { speedBits = bits; return bits; }
void SpeedometerGroup::Update() {
    const volatile unsigned char& unit = runtime->SpeedUnits();
    const Number loaded = Wide(speedBits);
    const unsigned char mode = unit;
    const Number magnitude = std::fabs(loaded);
    const float speed = math::WithPrecision([&]<class Real>() {
        return math::StoreCalculation32(math::RoundCalculation<Real>(
            magnitude * Load(mode == 1 ? 3.6f : 2.23699f)));
    });
    const char* wording = runtime->FindText(mode == 1 ? 0x8569a25f : 0x8569ab44);
    if (!wording) wording = runtime->FindText(0x9bb9ccc3);
    publication->Format(unitsCaption, wording);
    math::WithPrecision([&]<class Real>() {
        const Number scaled = math::RoundCalculation<Real>(Load(speed) * Load(0.01f));
        const int hundreds = math::IntegerConversion::ToInt32(scaled);
        const Number product = math::IntegerFloatProduct<Real>(hundreds, 100);
        const Number remainder = math::RoundCalculation<Real>(Load(speed) - product);
        const float roundedRemainder = math::StoreCalculation32(remainder);
        const Number tensValue = math::RoundCalculation<Real>(remainder * Load(0.1f));
        const int tens = math::IntegerConversion::ToInt32(tensValue);
        publication->Integer(hundredsDigit, hundreds);
        publication->Integer(tensDigit, tens);
        const Number tensProduct = math::IntegerFloatProduct<Real>(tens, 10);
        const Number units = math::RoundCalculation<Real>(Load(roundedRemainder) - tensProduct);
        publication->Integer(unitsDigit, math::IntegerConversion::ToInt32(units));
        void* const hundredsLabel = hundredsDigit;
        if (hundreds > 0) {
            publication->Visibility(hundredsLabel, true);
            publication->Visibility(tensDigit, true);
        } else {
            publication->Visibility(hundredsLabel, false);
            const bool showTens = tens > 0;
            void* const tensLabel = tensDigit;
            publication->Visibility(tensLabel, showTens);
        }
        publication->Visibility(unitsDigit, true);
    });
}
void RaceInformation::SetNumberOfRacers(unsigned value) { racers = std::bit_cast<int>(value); }
void RaceInformation::SetNumberOfLaps(unsigned value) { laps = std::bit_cast<int>(value); }
void RaceInformation::SetPlayerPosition(unsigned value) { position = std::bit_cast<int>(value); }
void RaceInformation::SetPlayerLapNumber(const volatile int& value) {
    const int limit = laps, incoming = value;
    lap = incoming > limit ? limit : incoming;
}
void RaceInformation::SetPlayerLapTime(unsigned bits) { lapTimeBits = bits; }
void RaceInformation::SetSuddenDeathMode(unsigned char value) { suddenDeath = value; }
void RaceInformation::SetPlayerPercentComplete(unsigned bits) { percentBits = bits; }
void RaceInformation::SetPlayerTollboothsCrossed(unsigned value) { tollboothsCrossed = std::bit_cast<int>(value); }
void RaceInformation::SetNumberOfTollbooths(unsigned value) { tollbooths = std::bit_cast<int>(value); }
void RaceInformation::Update() {
    const auto* const initial = runtime->CurrentRace(true);
    const bool tally = initial && initial->RaceType() == 4;
    const auto select = [&](void* const volatile& element, unsigned key) {
        if (!publication->Matches(element, key)) publication->Select(element, key);
    };
    if (tally) {
        select(firstCaption, 0x16a259);
        select(secondCaption, 0x5079c8f8);
        const int crossed = tollboothsCrossed;
        void* const crossedOutput = crossedLabel;
        publication->Counter(screen, crossedOutput, crossed);
        const int total = tollbooths;
        void* const totalOutput = tollboothsLabel;
        publication->Counter(screen, totalOutput, total);
    } else {
        select(firstCaption, 0x1744b3);
        select(secondCaption, 0x16a259);
        const int place = position;
        void* const placeOutput = positionLabel;
        publication->Counter(screen, placeOutput, place);
        const int total = racers;
        void* const totalOutput = racersLabel;
        publication->Counter(screen, totalOutput, total);
    }
    const auto* const race = runtime->CurrentRace(false);
    bool fraction = true;
    if (race) {
        const int kind = race->RaceType();
        if (kind == 0) fraction = false;
        else if (kind <= 3) fraction = true;
        else if (kind <= 5) fraction = false;
    }
    if (fraction) {
        publication->Caption(progressCaption, 0xbf9c);
        const int limit = laps, current = lap;
        void* const output = progressLabel;
        publication->Fraction(screen, output, current, limit);
    } else {
        publication->Caption(progressCaption, 0x59bb1918);
        const int value = math::IntegerConversion::ToInt32(Load(percent));
        const void* const currentScreen = screen;
        void* const output = progressLabel;
        publication->Percent(currentScreen, output, value);
    }
    if (suddenDeath) {
        publication->Caption(elapsedLabel, 0x733c8147);
        return;
    }
    int ticks = math::WithPrecision([&]<class Real>() {
        const Number product = math::RoundCalculation<Real>(Load(lapTime) * 4000);
        return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(product + 0.5));
    });
    char text[0x10];
    FormatElapsedTimeText(ticks, text, 4);
    publication->Text(elapsedLabel, text);
}
void HeatMeter::UpdateMultiplierDisplay() {
    const Number initial = Load(overrideMultiplier);
    unsigned multiplierWord = multiplierBits;
    updateRequested = 0;
    if (initial > 0) multiplierWord = overrideBits;
    const int whole = math::IntegerConversion::ToInt32(Wide(multiplierWord));
    math::WithPrecision([&]<class Real>() {
        const Number difference = math::RoundCalculation<Real>(Wide(multiplierWord) - Number(whole));
        const float fraction = math::StoreCalculation32(difference);
        const auto bar = [&](float source, bool subtractHalf) {
            // Keep the selected half as a live operand: folding 175-175 to
            // +0 would discard the downward-rounding -0 of the native FSUBR.
            const volatile Number heldSource = Load(source);
            Number value = heldSource;
            if (subtractHalf) value = math::RoundCalculation<Real>(value - 0.5);
            value = math::RoundCalculation<Real>(value + value);
            value = math::RoundCalculation<Real>(value * 175);
            return Bits(math::StoreCalculation32(math::RoundCalculation<Real>(175 - value)));
        };
        const float first = difference > 0.5 ? 0.5f : fraction;
        const unsigned firstBar = bar(first, false);
        publication->Offset(firstHalfBar, firstBar);
        const bool upperStarted = Load(fraction) > 0.5;
        const unsigned secondBar = bar(upperStarted ? fraction : 0, upperStarted);
        publication->Offset(secondHalfBar, secondBar);
        if (!(Wide(multiplierWord) >= 1)) publication->Visibility(multiplierCaption, false);
        else {
            const unsigned key = Load(fraction) < 0.5 ? 0x41e1fedc : 0x1744b3;
            if (!publication->Matches(multiplierCaption, key)) publication->Select(multiplierCaption, key);
            publication->Multiplier(packageName, static_cast<unsigned>(whole));
            publication->Visibility(multiplierCaption, true);
        }
        const bool noMultiplier = !(Wide(multiplierWord) > 0);
        const unsigned key = noMultiplier ? 0x1744b3 : Load(fraction) > 0.75 ? 0xda600155 : 0x77031c70;
        if (!publication->Matches(progressCaption, key)) publication->Select(progressCaption, key);
    });
}
} // namespace nfs::frontend
#endif
