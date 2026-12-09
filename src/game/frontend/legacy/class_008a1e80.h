#pragma once

#include <cstddef>

namespace nfs::frontend {

// The base part behind the table 0x008A1E80. The constructors of
// RaceOverMessage (0x0059E0F0) and Infractions (0x005A1380) plant it first;
// the destructor bodies at 0x0059C930 and 0x0059D4A0 plant it again
// (0x0059C934, 0x0059D4A4) before draining the list at +0x08. The size is
// not known.
struct Class_008A1E80 {
    unsigned field_0;
};
static_assert(offsetof(Class_008A1E80, field_0) == 0x0);

}  // namespace nfs::frontend
