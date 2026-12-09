#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape27 {

// Four arguments handed straight on, the caller's own four taken off here.
template <unsigned Target>
void* NFS_STDCALL ForwardFour(void* first, void* second, void* third,
                              void* fourth) {
    return CodeAt<void*(void*, void*, void*, void*)>(Target)(
        first, second, third, fourth);
}

// The same, but the shape is given five and passes on the first four.
template <unsigned Target>
void* NFS_STDCALL ForwardFourOfFive(void* first, void* second, void* third,
                                    void* fourth, void*) {
    return CodeAt<void*(void*, void*, void*, void*)>(Target)(
        first, second, third, fourth);
}

}  // namespace nfs::shape27

NFS_BIND_CODE(0x006be720, nfs::shape27::ForwardFour<0x6d1930u>);
NFS_DIAGNOSTIC_CODE(0x006be720, nfs::shape27::ForwardFour<0x6d1930u>);
NFS_BIND_CODE(0x006be750, nfs::shape27::ForwardFourOfFive<0x6d1a40u>);
NFS_DIAGNOSTIC_CODE(0x006be750, nfs::shape27::ForwardFourOfFive<0x6d1a40u>);
