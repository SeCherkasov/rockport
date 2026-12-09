#include "core/hook.h"
#include "core/original.h"

// More of the EAGL "shape" run between 0x007E88F0 and 0x007EA5EC; belongs
// next to egami/shape.cpp.

namespace nfs::egami {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007E9740, 6 bytes. The top four bits of the word at +0x00 -- the
// reading side of SetTopNibble_7e9940 (egami/shape.cpp), which writes the
// same bits. No caller or table holds the address; placed by that pairing.
// Thiscall, bare `ret`.
unsigned NFS_THISCALL TopNibble_7e9740(void* self) {
    return At<unsigned>(self, 0x0) >> 28;
}

}  // namespace nfs::egami

NFS_BIND_CODE(0x007e9740, nfs::egami::TopNibble_7e9740);
NFS_DIAGNOSTIC_CODE(0x007e9740, nfs::egami::TopNibble_7e9740);
