#pragma once

#include <cstddef>

namespace nfs::string {

// StringToNumber, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct StringToNumber {
    int field_0;
    unsigned char* field_4;
    unsigned char pad_8[0x4];
    unsigned char* field_c;
};
static_assert(offsetof(StringToNumber, field_0) == 0x0);
static_assert(offsetof(StringToNumber, field_4) == 0x4);
static_assert(offsetof(StringToNumber, field_c) == 0xc);

}  // namespace nfs::string
