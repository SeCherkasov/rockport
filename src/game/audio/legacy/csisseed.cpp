#include "game/audio/device/device_draw_history.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// 0x00834846 -- the seeding of the CSIS scramble tables. cdecl, one stack
// argument, bare `ret`, no frame.
//
// Three things happen here and they are unrelated to one another except by
// order: a table of sixty-four words is set to all ones, six words derived
// from the argument are published, and a call is repeated as many times as the
// argument leaves the thirty-two it is divided by.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using StepFn = short(int first, int second);

// The table at 0x009C3128, sixty-four words of it, written out rather than
// looped. At -O3 a loop over a constant fill becomes a call to memset and
// the original makes no call there; GCC is free to merge these stores into
// wider ones of its own accord, which is what the original's two-words-a-turn
// loop amounts to anyway.
inline void FillScrambleTable() {
    DeviceDrawHistory::AtByteOffset(0x0u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x0u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x4u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x4u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x8u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x8u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0xcu).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0xcu).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x10u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x10u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x14u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x14u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x18u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x18u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x1cu).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x1cu).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x20u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x20u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x24u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x24u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x28u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x28u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x2cu).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x2cu).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x30u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x30u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x34u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x34u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x38u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x38u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x3cu).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x3cu).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x40u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x40u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x44u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x44u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x48u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x48u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x4cu).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x4cu).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x50u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x50u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x54u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x54u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x58u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x58u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x5cu).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x5cu).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x60u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x60u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x64u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x64u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x68u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x68u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x6cu).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x6cu).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x70u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x70u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x74u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x74u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x78u).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x78u).tag |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x7cu).value |= 0xffffu;
    DeviceDrawHistory::AtByteOffset(0x7cu).tag |= 0xffffu;
}

}  // namespace

// The six published words are a chain: each is the one before it plus or minus
// a constant, and the first is the argument multiplied by 0x10001 less
// 0x0DD2F1AA. They are written in the order the original writes them, because
// the chain is carried in one register and the order is the whole of it.
//
// The repeat count is `0x20 - (scrambled % 32)` computed signed -- the original
// divides with `idiv`, so the remainder carries the sign of the dividend and a
// negative one makes the count larger, not smaller. Nothing is done at all when
// the count comes out at zero or below.
void SeedScrambleTables_834846(int value) {
    FillScrambleTable();

    const int scrambled = value * 0x10001;

    unsigned carried = static_cast<unsigned>(scrambled) - 0x0dd2f1aau;
    NFS_OBJ(data_0090D270) = carried;
    carried -= 0x69fbe76du;
    NFS_OBJ(data_0090D274) = carried;
    carried += 0x3df3b646u;
    NFS_OBJ(data_0090D278) = carried;
    carried += 0x40dde76du;
    NFS_OBJ(data_0090D27C) = carried;
    carried -= 0x68cd851fu;
    NFS_OBJ(data_0090D280) = carried;
    carried += 0xd1a9fbe7u;
    Global<unsigned>(NFS_AT(data_0090D284)) = carried;

    DeviceDrawHistory::Head() = 0;

    int left = 0x20 - (scrambled % 0x20);
    if (left <= 0) return;
    do {
        DeviceDrawHistory::DrawUnrepeated(0xa, -1);
        --left;
    } while (left != 0);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00834846, nfs::audio::SeedScrambleTables_834846);
NFS_DIAGNOSTIC_CODE(0x00834846, nfs::audio::SeedScrambleTables_834846);
