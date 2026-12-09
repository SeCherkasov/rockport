#pragma once
#include "game/attrib/collections/array.h"
#include "game/attrib/instances/default_value.h"
#include "game/math/calculation.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
namespace nfs::car::detail {
using math::Calculation;
struct __attribute__((may_alias)) BrakeRecord {
    unsigned char unk_00[0x3c];
    attrib::Array samples;
    unsigned char unk_44[0x10];
    volatile float right;
    volatile float upper;
    volatile float lower;
};
inline float Read(const volatile unsigned& word) { return std::bit_cast<float>(unsigned(word)); }
template <class Real> float Narrow(Real value) {
    volatile float rounded = value;
    return rounded;
}
template <class Real> void Publish(volatile unsigned& word, Real value) {
    word = std::bit_cast<unsigned>(Narrow(value));
}
inline const volatile float* Sample(attrib::Array* held, unsigned index) {
    const unsigned count = held->count;
    return index < count ? reinterpret_cast<const volatile float*>(held + 1) + index
                         : static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
}
template <class Operation, class Arguments>
math::Calculation BrakeTorque(Operation&& currentRecord, Arguments& incoming) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        auto* initial = currentRecord();
        const unsigned count = initial->samples.count;
        if (count <= 1u) {
            auto* current = currentRecord();
            const volatile float* sample = Sample(&current->samples, 0);
            const Real scale = Read(incoming.scale);
            const Real answer = scale * *sample;
            return -answer;
        }
        const unsigned last = count - 1u;
        auto* record = currentRecord();
        const Real lower = record->lower;
        const Real top = record->right;
        const Real middle = record->upper;
        const float lowerWord = record->lower;
        const float probe = Read(incoming.position);
        Real placed = probe < middle ? Real(Read(incoming.position)) : middle;
        if (lowerWord > placed)
            placed = lowerWord;
        const Real distance = placed - lower;
        const Real span = top - lower;
        const Real ratio = distance / span;
        incoming.position = last;
        const Real product = ratio * Real(unsigned(incoming.position));
        const unsigned index = static_cast<unsigned>(math::IntegerConversion::ToInt64(product));
        incoming.position = index;
        const Real integral = Real(unsigned(incoming.position));
        auto* held = currentRecord();
        const float fraction = Narrow(product - integral);
        const float first = *Sample(&held->samples, index);
        incoming.position = std::bit_cast<unsigned>(first);
        const unsigned next = index + 1u;
        const unsigned neighbour = next < last ? next : last;
        auto* current = currentRecord();
        const float second = *Sample(&current->samples, neighbour);
        Real blended = Real(second) - Read(incoming.position);
        blended *= Real(fraction);
        blended += Read(incoming.position);
        Publish(incoming.position, blended);
        const bool below = blended < Real(1);
        Real selected;
        if (!below)
            selected = Real(1);
        else
            selected = 0.0f > Read(incoming.position) ? Real(0) : Real(Read(incoming.position));
        const Real answer = selected * Read(incoming.scale);
        return -answer;
    });
}
} // namespace nfs::car::detail
