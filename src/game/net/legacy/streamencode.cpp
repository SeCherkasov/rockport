#include "game/file/archives/huffman_encoder.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0064ECA0. Writes one value to a bit stream as a bucket number followed by
// the offset inside the bucket.
//
// The value arrives in eax, outside any convention MSVC names; both callers
// load it there right before the call and put the two other arguments on the
// stack, so the declaration is `regparm(3)` with the edx and ecx slots taken by
// dummies nothing fills in or reads.
//
// Values below 0xFC have their own entry in two tables the context carries --
// a code at +0xD44 and a bucket base at +0x1134, both arrays of 0xFC words --
// and everything above walks a fixed ladder whose steps double: 0xFC, 0x1FC,
// 0x3FC ... 0x3FFFC, and then two flat steps at 0x80000 and 0x100000. Every
// comparison is unsigned.
//
// The two writes are then the same in both cases: the code plus one carries the
// single bit 1, and the code plus two carries how far into the bucket the value
// sits. 0x0064E940 is the bit writer, cdecl with four arguments.
//
// cdecl for the stack half, `ret`, and neither caller looks at eax.
void NFS_REGPARM3 HUFF_writenum(unsigned value, unsigned, unsigned,
                                        void* context, unsigned writer) {
    unsigned code;
    unsigned base;

    if (value < 0xfcu) {
        code = At<unsigned>(context, 0xd44u + value * 4u);
        base = At<unsigned>(context, 0x1134u + value * 4u);
    } else if (value < 0x1fcu) {
        code = 6u;  base = 0xfcu;
    } else if (value < 0x3fcu) {
        code = 7u;  base = 0x1fcu;
    } else if (value < 0x7fcu) {
        code = 8u;  base = 0x3fcu;
    } else if (value < 0xffcu) {
        code = 9u;  base = 0x7fcu;
    } else if (value < 0x1ffcu) {
        code = 10u; base = 0xffcu;
    } else if (value < 0x3ffcu) {
        code = 11u; base = 0x1ffcu;
    } else if (value < 0x7ffcu) {
        code = 12u; base = 0x3ffcu;
    } else if (value < 0xfffcu) {
        code = 13u; base = 0x7ffcu;
    } else if (value < 0x1fffcu) {
        code = 14u; base = 0xfffcu;
    } else if (value < 0x3fffcu) {
        code = 15u; base = 0x1fffcu;
    } else if (value < 0x80000u) {
        code = 16u; base = 0x3fffcu;
    } else if (value < 0x100000u) {
        code = 17u; base = 0x80000u;
    } else {
        code = 18u; base = 0x100000u;
    }

    ::nfs::file::HuffmanEncoder::WriteBits(context, reinterpret_cast<void*>(writer), 1u, code + 1u);
    ::nfs::file::HuffmanEncoder::WriteBits(context, reinterpret_cast<void*>(writer), value - base,
                                        code + 2u);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0064eca0, nfs::net::HUFF_writenum);
NFS_DIAGNOSTIC_CODE(0x0064eca0, nfs::net::HUFF_writenum);
