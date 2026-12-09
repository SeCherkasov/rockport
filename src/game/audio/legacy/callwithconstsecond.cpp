#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaledFrom_45d9e0(float scale, unsigned* state);
}  // namespace nfs::math



namespace nfs::shape20 {

// The answer is the target's own: 0x0045d9a0 and its neighbour are the
// scrambling pair, and every caller of 0x004aecf0 reads what they left in eax.
template <unsigned Second, unsigned Target>
unsigned NFS_STDCALL CallWithConstSecond(void* value) {
    return CodeAt<unsigned(void*, unsigned)>(Target)(value, []() -> unsigned {
        {
            static_assert(Second == 0x00911fe0u);
            return NFS_AT(bss_00911FE0);
        }
    }());
}

// 0x004AED10 wears the same six bytes as 0x004AECF0 and is not its twin. The
// target of the first, 0x0045D9E0, ends on `fmul ds:0x894158; ret`: what it
// answers is left in st(0) at full width and eax is never written. Handed to
// the template above, that says `unsigned` twice over -- once at the call into
// the target, where it leaves the x87 stack unpopped one register per call,
// and once at our own answer, where it hands the caller a register the
// original does not write. The target of the second, 0x0045D9A0, really does
// answer in eax (`mov eax,edx` at 0x0045D9C7), which is why only this one is
// written out.
long double NFS_THISCALL ScaleRandom_4aed10(void* /*self*/, float value) {
    return ::nfs::Named<long double(float, unsigned*)>(&::nfs::math::RandomScaledFrom_45d9e0)(
        value, reinterpret_cast<unsigned*>(NFS_AT(bss_00911FE0)));
}

}  // namespace nfs::shape20

namespace {

NFS_BIND_CODE(0x004aecf0, nfs::shape20::CallWithConstSecond<0x911fe0u, 0x45d9a0u>);
NFS_DIAGNOSTIC_CODE(0x004aecf0, nfs::shape20::CallWithConstSecond<0x911fe0u, 0x45d9a0u>);
NFS_BIND_CODE(0x004aed10, nfs::shape20::ScaleRandom_4aed10);
NFS_DIAGNOSTIC_CODE(0x004aed10, nfs::shape20::ScaleRandom_4aed10);

}  // namespace
