#pragma once

#include <cstddef>

namespace nfs::message {

// EFadeScreenOff, as its methods read it (constructor 0x00621E80). Offsets
// written with two types stay At<> in the bodies and are not fields here.
// The size is not known here.
struct EFadeScreenOff {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
};

static_assert(offsetof(EFadeScreenOff, field_0) == 0x0);
static_assert(offsetof(EFadeScreenOff, field_4) == 0x4);
static_assert(offsetof(EFadeScreenOff, field_8) == 0x8);

}  // namespace nfs::message
