#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// ArcCosine, zFEng.obj.

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005B0F90, 39 bytes. Arc cosine through the arc sine: 0x4000 minus
// 0x45DD10 (cdecl, one word), its low sixteen bits loaded by `fild DWORD`
// and scaled by the float at 0x8941F4. The product is left wide in st(0).
// The float argument is carried as its bits: the original only copies
// the word (`mov eax,[esp+0x8]; push eax`), and a pass through the FPU
// would quiet a signalling NaN. Cdecl, one argument, `ret`.
long double ArcCosine_5b0f90(unsigned value) {
    using ArcSineFn = int(unsigned sineBits);
    const int angle = ::nfs::CodeAt<ArcSineFn>(0x0045dd10u)(value);
    const int turned = static_cast<int>(
        static_cast<unsigned>(0x4000 - angle) & 0xffffu);
    return static_cast<long double>(turned) * NFS_OBJ(sharedRadiansPerAngleUnit);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b0f90, nfs::frontend::ArcCosine_5b0f90);
NFS_DIAGNOSTIC_CODE(0x005b0f90, nfs::frontend::ArcCosine_5b0f90);
