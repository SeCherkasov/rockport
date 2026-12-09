#pragma once

#include "game/attrib/collections/array.h"

#include <cstddef>

namespace nfs::attrib {

// The pursuit's car choices are fixed-size attribute records, independent of
// Array's general stride/shift interpretation (419B20 and 419BB2).
struct __attribute__((may_alias)) PursuitCarChoice {
    unsigned char unknown_00[0x0c];
    const char* name;
    int weight;
    unsigned unknown_14;

    const char* Name() const;
    bool IsEligible() const;
};

struct __attribute__((may_alias)) PursuitCarAttributes {
    unsigned char unknown_00[8];
    Array* cars;
};

// Owns the two-pass selection operation, while the pursuit retains its
// attribute storage. Neither pass snapshots the array or its changing count.
class PursuitCarSelection {
public:
    static const char* ChooseFromCurrentPursuit();

private:
    explicit PursuitCarSelection(PursuitCarAttributes* attributes)
        : attributes_(attributes) {}

    unsigned Count() const;
    const PursuitCarChoice& RecordAt(unsigned index, unsigned byteOffset) const;
    unsigned EligibleWeight() const;
    const char* Choose(unsigned remaining) const;

    PursuitCarAttributes* attributes_;
};

static_assert(offsetof(PursuitCarChoice, name) == 0x0c);
static_assert(offsetof(PursuitCarChoice, weight) == 0x10);
static_assert(sizeof(PursuitCarChoice) == 0x18);
static_assert(offsetof(PursuitCarAttributes, cars) == 8);

}  // namespace nfs::attrib
