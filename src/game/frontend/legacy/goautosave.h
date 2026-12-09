#pragma once

#include <cstddef>

namespace nfs::frontend {

// GOAutoSave, as its methods read it (vtable 0x0089BEA4). Offsets are from
// the bodies at 0x0051C210, 0x00528EC0; the size is not known (no constructor read). A field is declared
// only where every body reads it as one type; the rest stay At<>.
struct GOAutoSave {
    unsigned char pad_0[0x2a];
    char field_2a;
    unsigned char pad_2b[0x1];
    void* field_2c;
    void* field_30;
};
static_assert(offsetof(GOAutoSave, field_2a) == 0x2a);
static_assert(offsetof(GOAutoSave, field_2c) == 0x2c);
static_assert(offsetof(GOAutoSave, field_30) == 0x30);

}  // namespace nfs::frontend
