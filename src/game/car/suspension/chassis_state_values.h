#pragma once

namespace nfs::car {
union __attribute__((may_alias)) ChassisStateScalar {
    volatile float value;
    volatile unsigned bits;
    volatile int integer;
};
union __attribute__((may_alias)) ChassisStateVector {
    volatile float value[3];
    volatile unsigned bits[3];
};
static_assert(sizeof(ChassisStateScalar) == 4);
static_assert(sizeof(ChassisStateVector) == 12);
} // namespace nfs::car
