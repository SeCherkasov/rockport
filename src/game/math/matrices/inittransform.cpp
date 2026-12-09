#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include <cstdarg>

namespace nfs::sweep12 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006BDDF0, cdecl. Sets up a 0x40-byte transform block: three 1.0f
// diagonal entries at +0x00, +0x14, +0x28 (stride 0x14, three rows), the rest
// of the block zeroed, the three words of `source` copied into +0x30/+0x34/
// +0x38, and a trailing 1.0f at +0x3C.
void InitTransform_bddf0(void* out, const unsigned* source) {
    At<float>(out, 0x00u) = 1.0f;
    At<unsigned>(out, 0x04u) = 0u;
    At<unsigned>(out, 0x08u) = 0u;
    At<unsigned>(out, 0x0cu) = 0u;
    At<unsigned>(out, 0x10u) = 0u;
    At<float>(out, 0x14u) = 1.0f;
    At<unsigned>(out, 0x18u) = 0u;
    At<unsigned>(out, 0x1cu) = 0u;
    At<unsigned>(out, 0x20u) = 0u;
    At<unsigned>(out, 0x24u) = 0u;
    At<float>(out, 0x28u) = 1.0f;
    At<unsigned>(out, 0x2cu) = 0u;
    At<unsigned>(out, 0x30u) = source[0];
    At<unsigned>(out, 0x34u) = source[1];
    At<unsigned>(out, 0x38u) = source[2];
    At<float>(out, 0x3cu) = 1.0f;
}

}  // namespace nfs::sweep12

NFS_BIND_CODE(0x006bddf0, nfs::sweep12::InitTransform_bddf0);
NFS_DIAGNOSTIC_CODE(0x006bddf0, nfs::sweep12::InitTransform_bddf0);
