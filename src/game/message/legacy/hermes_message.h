#pragma once

#include <cstddef>

namespace nfs::message {

// Hermes::Message, as its methods read it. Offsets are from the bodies at
// 0x0065FAF0; the size is not known (no constructor read).
struct Hermes_Message {
    unsigned field_0;
    unsigned field_4;
};

static_assert(offsetof(Hermes_Message, field_0) == 0x0);
static_assert(offsetof(Hermes_Message, field_4) == 0x4);

}  // namespace nfs::message
