#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::string {
namespace {

// 0x004529C0, 15 bytes: the lower-case hex digit of the value in al --
// `cmp al,9; movzx eax,al; jbe`: '0' + v (0x30) up to nine, 'a' - 10 + v
// (0x57) above. The value arrives in eax, outside any convention; no call
// site and no pointer to it remain in the image. cdecl, bare `ret`, the
// answer in eax. The inverse of 0x00452990 (HexDigitValue_452990).
unsigned HexDigitBody_4529c0(unsigned value) {
    const unsigned low = value & 0xffu;
    if (low <= 9u) {
        return low + 0x30u;
    }
    return low + 0x57u;
}

}  // namespace

// Outside the unnamed namespace: a replacement declared inside one has no
// external symbol and `make abi` reports it missing from the module.
NFS_TAKE_EAX_CDECL_R(0, unsigned, HexDigit_4529c0,
                     ([[maybe_unused]] unsigned value),
                     HexDigitBody_4529c0)

}  // namespace nfs::string

NFS_BIND_CODE(0x004529c0, nfs::string::HexDigit_4529c0);
NFS_DIAGNOSTIC_CODE(0x004529c0, nfs::string::HexDigit_4529c0);
