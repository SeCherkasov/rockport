#pragma once

#include <cstddef>

namespace nfs::attrib { struct CollectionHandle; }

namespace nfs::car {

// Native 66C610 overwrites its first incoming word with the F32 power range.
// The remaining words stay borrowed for the later count and geometry stages.
struct __attribute__((may_alias)) SpeedometerArguments {
    volatile unsigned transmissionOrRange;
    volatile unsigned engine;
    volatile unsigned tires;
    volatile unsigned rpm;
    volatile unsigned gear;
    volatile unsigned unused;
};
static_assert(offsetof(SpeedometerArguments, transmissionOrRange) == 0);
static_assert(offsetof(SpeedometerArguments, engine) == 4);
static_assert(offsetof(SpeedometerArguments, tires) == 8);
static_assert(offsetof(SpeedometerArguments, rpm) == 12);
static_assert(offsetof(SpeedometerArguments, gear) == 16);
static_assert(offsetof(SpeedometerArguments, unused) == 20);
static_assert(sizeof(SpeedometerArguments) == 24);

class DrivetrainSpeedometer {
public:
    // Cdecl/RET0. The sixth outgoing word remains unread. The capped result
    // stays wide on ST0; the uncapped result reloads the native F32 home.
    static long double Read(attrib::CollectionHandle* transmission,
                            attrib::CollectionHandle* engine,
                            attrib::CollectionHandle* tires,
                            unsigned rpmBits, unsigned gear, unsigned unused);

private:
    static long double ReadBorrowed(SpeedometerArguments& incoming);
};

}  // namespace nfs::car
