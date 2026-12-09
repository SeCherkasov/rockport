#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::leaf {

// mov eax,[esp+Slot] / ret 8 -- answers one of the two arguments
template <unsigned Slot>
unsigned NFS_STDCALL PickArg(unsigned first, unsigned second) {
    return Slot == 4u ? first : second;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x0050de70, nfs::leaf::PickArg<8u>);
NFS_DIAGNOSTIC_CODE(0x0050de70, nfs::leaf::PickArg<8u>);
