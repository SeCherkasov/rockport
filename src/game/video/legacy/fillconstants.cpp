#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// FillConstants, EA library unit 18.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0081455F, 55 bytes. Fills the 32-byte aligned block that starts
// 0x400 past the buffer at +0x34 of the context (rounded down to 32):
// the first two words get the argument times 0x10001, the next two
// 0x10001 and the two after 0x40004. Answers the block. cdecl, ret.
unsigned* FillConstants_81455f(void* context, unsigned value) {
    unsigned* const block = reinterpret_cast<unsigned*>(
        (At<unsigned>(context, 0x34) + 0x400u) & 0xffffffe0u);
    const unsigned spread = value * 0x10001u;
    block[1] = spread;
    block[0] = spread;
    block[3] = 0x10001u;
    block[2] = 0x10001u;
    block[5] = 0x40004u;
    block[4] = 0x40004u;
    return block;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0081455f, nfs::video::FillConstants_81455f);
NFS_DIAGNOSTIC_CODE(0x0081455f, nfs::video::FillConstants_81455f);
