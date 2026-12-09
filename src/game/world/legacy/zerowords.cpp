#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// ZeroWords, zWorld2.obj.

namespace nfs::leaf {

// rep stos over Words dwords from this, answering this. A plain loop here
// does not survive -O3: GCC turns it into a call to memset, which the
// original does not make. See core/fill.h.
template <unsigned Words>
void* NFS_THISCALL ZeroWords(void* self) {
    ::nfs::ZeroWordsBlock(self, Words);
    return self;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00766810, nfs::leaf::ZeroWords<0x10u>);
NFS_DIAGNOSTIC_CODE(0x00766810, nfs::leaf::ZeroWords<0x10u>);
