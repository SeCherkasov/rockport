#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/widgets/tuning_slider.h"

#include "core/original.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {

long double Wide(unsigned word) {
    return __builtin_bit_cast(float, word);
}

long double Half() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
}

float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// The native FST publishes a float while keeping the wide value for arithmetic.
void StoreAndKeep(volatile float& destination, long double value) {
    asm volatile("fsts %0" : "=m"(destination) : "t"(value) : "memory");
}

template <class Function>
Function* Entry(unsigned table, unsigned offset) {
    return *reinterpret_cast<Function* const volatile*>(table + offset);
}

}  // namespace

void TuningSlider::Act(unsigned, unsigned action) {
    ActBorrowed(&action);
}

void NFS_THISCALL TuningSlider::ActStorage(
    TuningSlider* slider, unsigned, unsigned action) {
    slider->ActBorrowed(&action);
}

void TuningSlider::ActBorrowed(volatile unsigned* actionCell) {
    auto* const fields = static_cast<volatile TuningSlider*>(this);
    if (fields->enabled == 0) {
        return;
    }
    const unsigned action = *actionCell;
    if (action == 0xb5971bf1u) {
        const long double increment = fields->step;
        fields->value = Narrow(increment + fields->value);
    } else if (action == 0x9120409eu) {
        const long double current = fields->value;
        fields->value = Narrow(current - fields->step);
    }
    const long double lower = fields->minimum;
    long double selected = fields->value;
    StoreAndKeep(*reinterpret_cast<volatile float*>(actionCell), selected);
    // Native TEST 0x41 / TEST 0x05 select the bound on unordered comparisons.
    if (!(selected > lower)) {
        selected = lower;
    } else {
        selected = Wide(*actionCell);
    }
    const unsigned upperWord = fields->maximumWord;
    *actionCell = upperWord;
    if (!(selected < Wide(*actionCell))) {
        selected = Wide(*actionCell);
    }
    StoreAndKeep(fields->value, selected);

    const unsigned leftLowerWord = fields->left.lowerWord;
    const long double high = fields->maximum;
    const unsigned previousLeft = fields->left.valueWord;
    const long double leftSum = high + fields->minimum;
    *actionCell = leftLowerWord;
    const long double centre = leftSum * Half() + fields->minimum;
    fields->left.previousWord = previousLeft;
    long double leftValue = centre - selected;
    if (!(leftValue > Wide(*actionCell))) {
        leftValue = Wide(*actionCell);
    }
    const unsigned leftUpperWord = fields->left.upperWord;
    *actionCell = leftUpperWord;
    if (!(leftValue < Wide(*actionCell))) {
        leftValue = Wide(*actionCell);
    }
    fields->left.value = Narrow(leftValue);

    const unsigned rightLowerWord = fields->right.lowerWord;
    long double rightValue = fields->value;
    const unsigned previousRight = fields->right.valueWord;
    *actionCell = rightLowerWord;
    const bool aboveLower = rightValue > Wide(*actionCell);
    fields->right.previousWord = previousRight;
    if (!aboveLower) {
        rightValue = Wide(*actionCell);
    }
    const unsigned rightUpperWord = fields->right.upperWord;
    *actionCell = rightUpperWord;
    if (!(rightValue < Wide(*actionCell))) {
        rightValue = Wide(*actionCell);
    }
    fields->right.value = Narrow(rightValue);

    using Notify = void NFS_THISCALL(void*, unsigned);
    using Refresh = void NFS_THISCALL(void*);
    const unsigned notifyTable = fields->table;
    fields->accepted = 1;
    Entry<Notify>(notifyTable, 0x38)(this, action);
    Entry<Refresh>(fields->table, 0xc)(this);
}

void TuningSlider::SetRange(unsigned lowWord, unsigned highWord,
                            unsigned incrementWord, unsigned currentWord) {
    SetRangeBorrowed(&lowWord, &highWord, &incrementWord, &currentWord);
}

void NFS_THISCALL TuningSlider::SetRangeStorage(
    TuningSlider* slider, unsigned lowWord, unsigned highWord,
    unsigned incrementWord, unsigned currentWord) {
    slider->SetRangeBorrowed(&lowWord, &highWord, &incrementWord, &currentWord);
}

void TuningSlider::SetRangeBorrowed(
    const volatile unsigned* lowCell, volatile unsigned* highCell,
    const volatile unsigned* incrementCell,
    const volatile unsigned* currentCell) {
    auto* const fields = static_cast<volatile TuningSlider*>(this);
    const long double low = Wide(*lowCell);
    const unsigned lowWord = *lowCell;
    const long double sum = low + Wide(*highCell);
    const unsigned incrementWord = *incrementCell;
    const unsigned highWord = *highCell;
    const long double midpoint = sum * Half();
    fields->minimumWord = lowWord;
    const unsigned currentWord = *currentCell;
    *highCell = __builtin_bit_cast(unsigned, Narrow(midpoint));
    const long double roundedMidpoint = Wide(*highCell);
    fields->maximumWord = highWord;
    const long double leftSum = roundedMidpoint + Wide(*lowCell);
    fields->valueWord = currentWord;
    const long double leftReach = leftSum - Wide(*currentCell);
    const unsigned midpointWord = *highCell;
    fields->stepWord = incrementWord;
    const unsigned leftTable = fields->left.table;
    const float roundedReach = Narrow(leftReach);
    const auto* const leftOperations =
        reinterpret_cast<const volatile SliderControl::Table*>(leftTable);
    const unsigned configuredLowWord = *lowCell;
    leftOperations->configure(
        &left, configuredLowWord, midpointWord, 0,
        __builtin_bit_cast(unsigned, roundedReach), 0xc2a40000u);

    const long double freshHigh = fields->maximum;
    const unsigned freshValueWord = fields->valueWord;
    const long double rightSum = freshHigh + fields->minimum;
    const unsigned rightTable = fields->right.table;
    const unsigned freshHighWord = fields->maximumWord;
    const float roundedCentre = Narrow(rightSum * Half());
    const auto* const rightOperations =
        reinterpret_cast<const volatile SliderControl::Table*>(rightTable);
    rightOperations->configure(
        &right, __builtin_bit_cast(unsigned, roundedCentre), freshHighWord, 0,
        freshValueWord, 0x42a40000u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00575B60, nfs::frontend::TuningSlider::ActStorage);
NFS_DIAGNOSTIC_CODE(0x00575B60, nfs::frontend::TuningSlider::ActStorage);
NFS_BIND_CODE(0x00575EC0, nfs::frontend::TuningSlider::SetRangeStorage);
NFS_DIAGNOSTIC_CODE(0x00575EC0, nfs::frontend::TuningSlider::SetRangeStorage);
