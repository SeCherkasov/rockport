#include "core/hook.h"
#include "core/preserve.h"

// A byte sum over a block. No caller or pointer is left in the image and
// nothing around it names a subsystem; placed by content.

namespace nfs::math {
namespace {

// 0x0045D0A0, 33 bytes. Adds `count` bytes of `data` (none for a count
// not above zero) and answers the sum. Each byte is widened by `movzx
// di,byte` -- only the low half of edi is written -- and then all of edi
// is added, so the high half edi held on entry is added once per byte;
// edi is taken in to keep that. cdecl, two words, bare `ret`.
unsigned SumBytesBody_45d0a0(unsigned high, const unsigned char* data,
                             int count) {
    unsigned sum = 0;
    const unsigned upper = high & 0xffff0000u;
    for (int index = 0; index < count; ++index) {
        sum += upper | data[index];
    }
    return sum;
}

}  // namespace

NFS_TAKE_EDI_CDECL_R(2, unsigned, SumBytes_45d0a0,
                     ([[maybe_unused]] const unsigned char* data,
                      [[maybe_unused]] int count),
                     SumBytesBody_45d0a0)

}  // namespace nfs::math

NFS_BIND_CODE(0x0045d0a0, nfs::math::SumBytes_45d0a0);
NFS_DIAGNOSTIC_CODE(0x0045d0a0, nfs::math::SumBytes_45d0a0);
