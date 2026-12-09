#pragma once

#include <cstddef>

namespace nfs::video {

// The class whose vtable is at 0x008C2850, as its methods read it. The
// table is stored at +0x0 by 0x007F9ED3, 0x007F9F29. 0x007FA092 is in its
// slots. 0x007FA092 passes its `this` to 0x007F9D86 unchanged. 0x007FA092
// passes its `this` to 0x007F9DA1 unchanged. 0x007FA092 passes its `this`
// to 0x007F9FC2 unchanged. Offsets are from the bodies at 0x007F9ED3,
// 0x007F9F29, 0x007FA092; the size is not known (no allocation read).
struct Class_008C2850 {
    unsigned field_0;
    unsigned char pad_4[0x14];
    float field_18;
    unsigned field_1c;
    unsigned char pad_20[0x4];
    void* field_24;
    void* field_28;
    void* field_2c;
    void* field_30;
    void* field_34;
};
static_assert(offsetof(Class_008C2850, field_0) == 0x0);
static_assert(offsetof(Class_008C2850, field_18) == 0x18);
static_assert(offsetof(Class_008C2850, field_1c) == 0x1c);
static_assert(offsetof(Class_008C2850, field_24) == 0x24);
static_assert(offsetof(Class_008C2850, field_28) == 0x28);
static_assert(offsetof(Class_008C2850, field_2c) == 0x2c);
static_assert(offsetof(Class_008C2850, field_30) == 0x30);
static_assert(offsetof(Class_008C2850, field_34) == 0x34);

}  // namespace nfs::video
