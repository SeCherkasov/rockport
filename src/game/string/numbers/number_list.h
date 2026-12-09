#pragma once
#include "game/math/calculation.h"
namespace nfs::str::numbers {
class NumberList {
public:
    using Separator = int(int byte);
    // Splits a mutable buffer; caller owns the allocated array of run pointers.
    static int Split(char* text, char*** runs, Separator* separator);
    static int IsOutside(int byte);
    // Numeric-list format intentionally ignores a leading minus and clamps digits.
    static math::Calculation ParseScalar(const char* text);
    static int Parse(const char* text, float* into, int room);
};
}  // namespace nfs::str::numbers
