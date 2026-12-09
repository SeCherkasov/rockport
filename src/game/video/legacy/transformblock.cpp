#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/video/original_data/objects.h"

// The driver of one transform block in the decoder at the top of the image.
// It does nothing itself: it sets two globals that stand in for the arguments
// of the two workers, and calls each of them eight times.

namespace nfs::video {

namespace {

// `mov eax,ds:0x909E84; mov edx,ds:0x909E80; add eax,edx; mov ds:0x909E84,eax`
// -- the step between two rows of the destination, taken the way the original
// takes it: both words read back out of memory every time.
inline void AdvanceRow() {
    unsigned where;
    unsigned step;
    __builtin_memcpy(&where, reinterpret_cast<const void*>(NFS_AT(data_00909E84)),
                     sizeof where);
    __builtin_memcpy(&step, reinterpret_cast<const void*>(NFS_AT(data_00909E80)),
                     sizeof step);
    where += step;
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(data_00909E84)), &where,
                     sizeof where);
}

}  // namespace

// Both workers take their one argument in esi and take nothing off the stack,
// so both are reached through the thunk that puts the first stack argument
// there. Neither answers anything: 0x007FB350 ends on a bare `ret` after eight
// stores, and so does 0x007FB4AD.
//
// 0x007FB350 is itself replaced now, in `transformcolumn.cpp`. The call below is left
// going through the address rather than through the name on purpose: that is
// how the original reaches it, and an address call is the only kind a
// neighbouring plugin's own hook can still stand in front of.
NFS_PASS_ESI_CDECL_R(0, void, CallTransformColumn_7fb350,
                     ([[maybe_unused]] const void* input),
                     0x007fb350u)
NFS_PASS_ESI_CDECL_R(0, void, CallTransformRow_7fb4ad,
                     ([[maybe_unused]] const void* input),
                     0x007fb4adu)

// 0x007FB5B7. cdecl, two stack arguments, no answer -- both of its six call
// sites drop straight into `pop ecx` twice and never look at eax.
//
// The two arguments are the destination and its stride in units of four bytes.
// The stride goes to 0x00909E80 already multiplied by four, because that is the
// step the second pass adds to the destination between rows; the destination
// itself goes to 0x00909E84, which is where both workers read the place to
// write. Neither worker takes an argument for it -- 0x00909E84 *is* the
// argument, rewritten before every call.
//
// The first pass walks eight input blocks 0x20 bytes apart from 0x00909FCC and
// writes eight words four bytes apart from 0x00909EAC. The second pass walks
// those eight words as its input, 0x24 bytes apart from 0x00909EAC, and writes
// eight rows of the destination one stride apart.
//
// Both walks are written out here rather than looped: every address the
// original names has to appear in ours, and a loop would leave a base and an
// index where the original has sixteen literals.
void TransformBlock_7fb5b7(void* destination, unsigned stride) {
    const unsigned step = stride << 2;
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(data_00909E80)), &step, sizeof step);

    const unsigned first = NFS_AT(data_00909EA8, 0x4);
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(data_00909E84)), &first,
                     sizeof first);
    CallTransformColumn_7fb350(reinterpret_cast<const void*>(NFS_AT(data_00909FCC)));

    const unsigned second = NFS_AT(data_00909EA8, 0x8);
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(data_00909E84)), &second,
                     sizeof second);
    CallTransformColumn_7fb350(reinterpret_cast<const void*>(NFS_AT(data_00909FCC, 0x20)));

    const unsigned third = NFS_AT(data_00909EA8, 0xc);
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(data_00909E84)), &third,
                     sizeof third);
    CallTransformColumn_7fb350(reinterpret_cast<const void*>(NFS_AT(data_00909FCC, 0x40)));

    const unsigned fourth = NFS_AT(data_00909EA8, 0x10);
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(data_00909E84)), &fourth,
                     sizeof fourth);
    CallTransformColumn_7fb350(reinterpret_cast<const void*>(NFS_AT(data_00909FCC, 0x60)));

    const unsigned fifth = NFS_AT(data_00909EA8, 0x14);
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(data_00909E84)), &fifth,
                     sizeof fifth);
    CallTransformColumn_7fb350(reinterpret_cast<const void*>(NFS_AT(data_00909FCC, 0x80)));

    const unsigned sixth = NFS_AT(data_00909EA8, 0x18);
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(data_00909E84)), &sixth,
                     sizeof sixth);
    CallTransformColumn_7fb350(reinterpret_cast<const void*>(NFS_AT(data_00909FCC, 0xa0)));

    const unsigned seventh = NFS_AT(data_00909EA8, 0x1c);
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(data_00909E84)), &seventh,
                     sizeof seventh);
    CallTransformColumn_7fb350(reinterpret_cast<const void*>(NFS_AT(data_00909FCC, 0xc0)));

    const unsigned eighth = NFS_AT(data_00909EA8, 0x20);
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(data_00909E84)), &eighth,
                     sizeof eighth);
    CallTransformColumn_7fb350(reinterpret_cast<const void*>(NFS_AT(data_00909FCC, 0xe0)));

    // The second pass starts at the destination the caller handed over -- the
    // original keeps it on the stack across the whole first pass and pops it
    // here -- and steps it by 0x00909E80 between rows. The step is read back
    // out of the global on every row, exactly as the original does, because
    // the workers above are free to have written there.
    unsigned row;
    __builtin_memcpy(&row, &destination, sizeof row);
    __builtin_memcpy(reinterpret_cast<void*>(NFS_AT(data_00909E84)), &row, sizeof row);
    CallTransformRow_7fb4ad(reinterpret_cast<const void*>(NFS_AT(data_00909EA8, 0x4)));

    AdvanceRow();
    CallTransformRow_7fb4ad(reinterpret_cast<const void*>(NFS_AT(data_00909EA8, 0x28)));

    AdvanceRow();
    CallTransformRow_7fb4ad(reinterpret_cast<const void*>(NFS_AT(data_00909EA8, 0x4c)));

    AdvanceRow();
    CallTransformRow_7fb4ad(reinterpret_cast<const void*>(NFS_AT(data_00909EA8, 0x70)));

    AdvanceRow();
    CallTransformRow_7fb4ad(reinterpret_cast<const void*>(NFS_AT(data_00909EA8, 0x94)));

    AdvanceRow();
    CallTransformRow_7fb4ad(reinterpret_cast<const void*>(NFS_AT(data_00909EA8, 0xb8)));

    AdvanceRow();
    CallTransformRow_7fb4ad(reinterpret_cast<const void*>(NFS_AT(data_00909EA8, 0xdc)));

    AdvanceRow();
    CallTransformRow_7fb4ad(reinterpret_cast<const void*>(NFS_AT(data_00909EA8, 0x100)));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fb5b7, nfs::video::TransformBlock_7fb5b7);
NFS_DIAGNOSTIC_CODE(0x007fb5b7, nfs::video::TransformBlock_7fb5b7);
