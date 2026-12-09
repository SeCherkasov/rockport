#include "core/hook.h"

namespace nfs::audio {
namespace {
template <class T>
inline T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

// Twelve integer handlers reached through the table of function pointers at
// 0x0090BC60.  Nothing calls any of them directly -- the table is the only
// reference in the image -- which is why the analyser glued the whole band
// 0x00819995..0x0081A801 into nine bodies until the table was read; the
// boundaries and the proof are written up in data/symbols.txt.
//
// The argument is one pointer, and its shape is the handler's own business,
// not the table's.  Two shapes appear here and they must not be mixed up: the
// fixed handlers read two words at +0x00 and +0x04, while the counted ones
// read a length byte at +0x00 and their operands from +0x04 upwards.  Both are
// read straight off the disassembly, one handler at a time.
//
// Every one of them is cdecl with a bare `ret` and one stack word.

// 0x00819F73.  `mov eax,[ecx+4]; add eax,[ecx]`.
int SNDAEMSI_updateadd2(void* pair) { return At<int>(pair, 0x04) + At<int>(pair, 0x00); }

// 0x00819F7D.  `mov eax,[ecx]; sub eax,[ecx+4]` -- the order matters here.
int SNDAEMSI_updatesubtract(void* pair) {
    return At<int>(pair, 0x00) - At<int>(pair, 0x04);
}

// 0x00819F87.  `mov eax,[ecx+4]; imul eax,[ecx]`.
int SNDAEMSI_updatemultiply(void* pair) {
    return At<int>(pair, 0x04) * At<int>(pair, 0x00);
}

// 0x00819F92.  A zero divisor answers zero rather than trapping; that guard is
// the original's (`test ecx,ecx; je`), and it is the only one -- dividing the
// smallest negative word by -1 still traps, in the original and here alike.
int SNDAEMSI_updatedivide(void* pair) {
    const int divisor = At<int>(pair, 0x04);
    if (divisor == 0) {
        return 0;
    }
    return At<int>(pair, 0x00) / divisor;
}

// 0x00819FA6.  The same division, answering the remainder `idiv` leaves in edx.
int RemainderPair_819fa6(void* pair) {
    const int divisor = At<int>(pair, 0x04);
    if (divisor == 0) {
        return 0;
    }
    return At<int>(pair, 0x00) % divisor;
}

// 0x00819EC5.  `cmp eax,ecx; jl` keeps the first when it is the smaller.
int SNDAEMSI_updatemin2(void* pair) {
    const int first = At<int>(pair, 0x00);
    const int second = At<int>(pair, 0x04);
    return first < second ? first : second;
}

// 0x00819EFB.  The mirror of it, `jg`.
int SNDAEMSI_updatemax2(void* pair) {
    const int first = At<int>(pair, 0x00);
    const int second = At<int>(pair, 0x04);
    return first > second ? first : second;
}

// 0x00819F57.  Sum of the counted operands.  The count is a byte, compared
// against one with a *signed* `jle`, so a count of zero answers the first
// operand rather than nothing -- the original reads it before it looks at the
// count at all.
int SNDAEMSI_updateadd(void* record) {
    const int count = At<unsigned char>(record, 0x00);
    int total = At<int>(record, 0x04);
    for (int index = 1; index < count; ++index) {
        total += At<int>(record, 0x04 + index * 4);
    }
    return total;
}

// 0x00819E9F.  Smallest of the counted operands, same shape and same treatment
// of a count below two.
int SNDAEMSI_updatemin(void* record) {
    const int count = At<unsigned char>(record, 0x00);
    int best = At<int>(record, 0x04);
    for (int index = 1; index < count; ++index) {
        const int value = At<int>(record, 0x04 + index * 4);
        if (value < best) {
            best = value;
        }
    }
    return best;
}

// 0x00819ED5.  Largest of them.
int SNDAEMSI_updatemax(void* record) {
    const int count = At<unsigned char>(record, 0x00);
    int best = At<int>(record, 0x04);
    for (int index = 1; index < count; ++index) {
        const int value = At<int>(record, 0x04 + index * 4);
        if (value > best) {
            best = value;
        }
    }
    return best;
}

// 0x00819E57.  Pick by index.  The index is the first operand and it counts
// from one: `mov eax,[eax+ecx*4+0x4]` at index one reaches +0x08, the operand
// after it.  Out of range -- not positive, or past the count -- answers zero.
int SNDAEMSI_updatemux(void* record) {
    const int index = At<int>(record, 0x04);
    if (index <= 0) {
        return 0;
    }
    if (index > static_cast<int>(At<unsigned char>(record, 0x00))) {
        return 0;
    }
    return At<int>(record, 0x04 + index * 4);
}

// 0x00819E71.  The same pick, but it remembers where it last wrote.
//
// The slot named by the half-word at +0x02 is cleared first, unconditionally
// and before anything is checked -- so a call that then falls out of range
// still leaves that slot at zero.  Only when the index is in range does the
// operand at +0x08 travel into the slot the index names and the half-word take
// the low half of the index.  The answer is always the word at +0x0C, whatever
// happened above.
int SNDAEMSI_updatedemux(void* record) {
    const int previous = At<short>(record, 0x02);
    At<int>(record, 0x08 + previous * 4) = 0;

    const int index = At<int>(record, 0x04);
    if (index > 0 && index <= static_cast<int>(At<unsigned char>(record, 0x00))) {
        At<int>(record, 0x08 + index * 4) = At<int>(record, 0x08);
        // The original copies the low half-word of the index (`mov cx,
        // WORD PTR [eax+0x4]`). Written as a truncation of the index already
        // read, rather than as a second, narrower reading of the same place:
        // the bits are the same and there is no one place with two access
        // types for `make types` to argue about.
        At<short>(record, 0x02) = static_cast<short>(index);
    }
    return At<int>(record, 0x0c);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00819e57, nfs::audio::SNDAEMSI_updatemux);
NFS_DIAGNOSTIC_CODE(0x00819e57, nfs::audio::SNDAEMSI_updatemux);
NFS_BIND_CODE(0x00819e71, nfs::audio::SNDAEMSI_updatedemux);
NFS_DIAGNOSTIC_CODE(0x00819e71, nfs::audio::SNDAEMSI_updatedemux);
NFS_BIND_CODE(0x00819e9f, nfs::audio::SNDAEMSI_updatemin);
NFS_DIAGNOSTIC_CODE(0x00819e9f, nfs::audio::SNDAEMSI_updatemin);
NFS_BIND_CODE(0x00819ec5, nfs::audio::SNDAEMSI_updatemin2);
NFS_DIAGNOSTIC_CODE(0x00819ec5, nfs::audio::SNDAEMSI_updatemin2);
NFS_BIND_CODE(0x00819ed5, nfs::audio::SNDAEMSI_updatemax);
NFS_DIAGNOSTIC_CODE(0x00819ed5, nfs::audio::SNDAEMSI_updatemax);
NFS_BIND_CODE(0x00819efb, nfs::audio::SNDAEMSI_updatemax2);
NFS_DIAGNOSTIC_CODE(0x00819efb, nfs::audio::SNDAEMSI_updatemax2);
NFS_BIND_CODE(0x00819f57, nfs::audio::SNDAEMSI_updateadd);
NFS_DIAGNOSTIC_CODE(0x00819f57, nfs::audio::SNDAEMSI_updateadd);
NFS_BIND_CODE(0x00819f73, nfs::audio::SNDAEMSI_updateadd2);
NFS_DIAGNOSTIC_CODE(0x00819f73, nfs::audio::SNDAEMSI_updateadd2);
NFS_BIND_CODE(0x00819f7d, nfs::audio::SNDAEMSI_updatesubtract);
NFS_DIAGNOSTIC_CODE(0x00819f7d, nfs::audio::SNDAEMSI_updatesubtract);
NFS_BIND_CODE(0x00819f87, nfs::audio::SNDAEMSI_updatemultiply);
NFS_DIAGNOSTIC_CODE(0x00819f87, nfs::audio::SNDAEMSI_updatemultiply);
NFS_BIND_CODE(0x00819f92, nfs::audio::SNDAEMSI_updatedivide);
NFS_DIAGNOSTIC_CODE(0x00819f92, nfs::audio::SNDAEMSI_updatedivide);
NFS_BIND_CODE(0x00819fa6, nfs::audio::RemainderPair_819fa6);
NFS_DIAGNOSTIC_CODE(0x00819fa6, nfs::audio::RemainderPair_819fa6);
