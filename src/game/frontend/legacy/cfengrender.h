#pragma once

#include <cstddef>

namespace nfs::frontend {

// cFEngRender, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct cFEngRender {
    unsigned char pad_0[0x58];
    void* field_58;
};
static_assert(offsetof(cFEngRender, field_58) == 0x58);

}  // namespace nfs::frontend
