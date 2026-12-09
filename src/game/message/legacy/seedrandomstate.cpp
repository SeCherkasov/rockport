#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/message/original_data/objects.h"

namespace nfs::sweep02 {

// 0x006E7980: cdecl, one argument. Reseeds the state pair at
// 0x00901ACC/0x00901AD0: the high word resets to a fixed constant, the low
// word starts from another fixed constant and is scrambled `seed % 500`
// times by a multiply-and-mask step. The division in the disassembly is
// unsigned (`div`, not `idiv`, with edx cleared first), so the parameter and
// the modulo are both taken as unsigned here.
void SeedRandomState(unsigned seed) {
    unsigned remainder = seed % 500u;
    unsigned state = 0x3ADE68B1u;
    *reinterpret_cast<unsigned*>(NFS_AT_INT(data_00901AD0)) = 0x075BCD15u;
    *reinterpret_cast<unsigned*>(NFS_AT_INT(data_00901ACC)) = state;
    if (remainder > 0) {
        for (unsigned i = 0; i < remainder; ++i) {
            state = (state * 0xFFFFCD15u) & 0xFFFFu;
        }
        *reinterpret_cast<unsigned*>(NFS_AT_INT(data_00901ACC)) = state;
    }
}

}  // namespace nfs::sweep02

NFS_BIND_CODE(0x006e7980, nfs::sweep02::SeedRandomState);
NFS_DIAGNOSTIC_CODE(0x006e7980, nfs::sweep02::SeedRandomState);
