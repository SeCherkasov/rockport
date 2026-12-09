#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape13 {

// A number is divided by a hundred, the quotient's low byte is turned into a
// letter, and two letters are accepted. The division is written the way MSVC
// wrote it -- multiply high, shift, add back the sign -- and not as `/ 100`:
// the pair of constants is what the bytes say, and asking today's compiler for
// a division would be asking it to arrive at the same pair again. Only the two
// letters differ between the copies.
template <unsigned First, unsigned Second>
unsigned IsOneOfTwo(int value) {
    const int high = static_cast<int>(
        (static_cast<long long>(value) * 0x51eb851f) >> 32);
    const int quotient = high >> 5;
    const unsigned char code = static_cast<unsigned char>(
        static_cast<unsigned>(quotient)
        + (static_cast<unsigned>(quotient) >> 31)) + 0x40u;
    return code == First || code == Second ? 1u : 0u;
}

}  // namespace nfs::shape13

namespace {

NFS_BIND_CODE(0x007218e0, nfs::shape13::IsOneOfTwo<0x59u, 0x57u>);
NFS_DIAGNOSTIC_CODE(0x007218e0, nfs::shape13::IsOneOfTwo<0x59u, 0x57u>);
NFS_BIND_CODE(0x00721910, nfs::shape13::IsOneOfTwo<0x58u, 0x55u>);
NFS_DIAGNOSTIC_CODE(0x00721910, nfs::shape13::IsOneOfTwo<0x58u, 0x55u>);

}  // namespace
