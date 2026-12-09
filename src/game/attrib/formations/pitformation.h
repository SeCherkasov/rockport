#pragma once

#include <cstddef>

namespace nfs::attrib {

// PitFormation, as its methods read it. Offsets are from the bodies at
// 0x0043FE90; the size is not known (no constructor read). A field is declared
// only where every body reads it as one type; the rest stay At<>.
struct PitFormation {
    unsigned field_0;
    unsigned field_4;
    unsigned char pad_8[0x4];
    unsigned char field_c;
};
static_assert(offsetof(PitFormation, field_0) == 0x0);
static_assert(offsetof(PitFormation, field_4) == 0x4);
static_assert(offsetof(PitFormation, field_c) == 0xc);

}  // namespace nfs::attrib
