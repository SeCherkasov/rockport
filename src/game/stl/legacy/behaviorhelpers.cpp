#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::stl {

namespace {

inline void CopyWords(void* to, const void* from, unsigned words) {
    void* destination = to;
    const void* source = from;
    unsigned left = words;
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(left)
                     :
                     : "memory");
}

}  // namespace

// 0x00695F50. The range turned in place by as many forty-eight byte records
// as lie between the first and the middle.
//
// The number of cycles is the greatest common divisor of the length and the
// turn; nothing is done when that divisor is the whole length -- the turn is
// then either none at all or the whole range -- nor when it is not positive.
//
// The cycles are walked from the divisor down to one rather than from nought
// up. It comes to the same thing: the record at the divisor sits in the same
// cycle as the record at nought, so the same records move, only starting one
// step along.
void Rotate_695f50(void* first, void* middle, void* last) {
    unsigned char* const front = static_cast<unsigned char*>(first);
    unsigned char* const back = static_cast<unsigned char*>(last);

    const int turn =
        static_cast<int>(static_cast<unsigned char*>(middle) - front) / 48;
    const int length = static_cast<int>(back - front) / 48;

    int wide = length;
    int narrow = turn;
    while (narrow != 0) {
        const int rest = wide % narrow;
        wide = narrow;
        narrow = rest;
    }
    const int cycles = wide;

    if (cycles >= length || cycles <= 0) {
        return;
    }

    const int step = turn * 48;
    unsigned char* cursor = front + cycles * 48;
    alignas(4) unsigned char held[48];

    for (int left = cycles; left != 0; --left) {
        CopyWords(held, cursor, 12u);

        unsigned char* hole = cursor;
        unsigned char* source = (cursor + step == back) ? front : cursor + step;

        while (source != cursor) {
            CopyWords(hole, source, 12u);

            const int behind = static_cast<int>(back - source) / 48;
            unsigned char* const next = (turn >= behind)
                                            ? front + (turn - behind) * 48
                                            : source + step;
            hole = source;
            source = next;
        }

        CopyWords(hole, held, 12u);
        cursor -= 48;
    }
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00695f50, nfs::stl::Rotate_695f50);
NFS_DIAGNOSTIC_CODE(0x00695f50, nfs::stl::Rotate_695f50);
