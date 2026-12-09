#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089CAA0, as its methods read it. Offsets
// are from the bodies at 0x00523D10, 0x00523DF0, 0x00523E40, 0x0054D6D0;
// the size is not known (no constructor read). The words at +0x10 and +0x30
// are read with different types by different methods of the table and stay
// At<> there.
struct Class_0089CAA0 {
    unsigned char pad_0[0x2a];
    unsigned char field_2a;
    unsigned char pad_2b[0x1];
    void* field_2c;
    unsigned char pad_30[0x118];
    void* field_148;
    unsigned char field_14c;
    unsigned char pad_14d[0x1];
    unsigned char field_14e;
    unsigned char field_14f;
};
static_assert(offsetof(Class_0089CAA0, field_2a) == 0x2a);
static_assert(offsetof(Class_0089CAA0, field_2c) == 0x2c);
static_assert(offsetof(Class_0089CAA0, field_148) == 0x148);
static_assert(offsetof(Class_0089CAA0, field_14c) == 0x14c);
static_assert(offsetof(Class_0089CAA0, field_14e) == 0x14e);
static_assert(offsetof(Class_0089CAA0, field_14f) == 0x14f);

}  // namespace nfs::frontend
