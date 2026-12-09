#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
int DecodeBit_806f24(void* coder, unsigned probability);
}  // namespace nfs::video



namespace nfs::video {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00807371 -- read one stick of a device out of its raw report and write the
// pair of axes it produces.
//
// cdecl, bare `ret`, three stack arguments. The only caller does not read eax
// after the call -- it reloads its own second argument -- so the answer is
// nothing and the signature says so.
//
// The report is decoded a bit at a time by 0x00806F24, which takes the
// device's bit map at +0x150 and the number of the bit to read. Which bits
// belong to this stick is written in two byte tables inside the device:
//   +0x708, +0x709   the sign bit of each of the two axes
//   +0x70A, +0x70B   whether this axis is reported as a value or as a hat
//   +0x70C + i*7     the seven bits of the hat form, i being the axis
//   +0x720 + i*8     the eight bits of the value form
//
// The two forms produce the same thing -- a displacement to add to the axis
// centre -- but reach it differently. The hat form is a decision tree: the
// first bit chooses a half, the next two the quadrant, and the last one the
// step inside it, so only three of the seven bits are ever read. The value
// form is a plain number, low bits first, except that the eighth bit is worth
// eight only when the four bits above the low nibble are already clear --
// which is what `test bl,0xf0` asks.
//
// The centre comes from one of two pairs of shorts, chosen by the third
// argument, and only when the count beside it is below two; otherwise both
// axes are measured from zero.
void DecodeStickPair_807371(void* device, short* axes, int which) {
    using ReadBitFn = int(void*, unsigned);
    ReadBitFn* const ReadBit = ::nfs::Named<ReadBitFn>(&::nfs::video::DecodeBit_806f24);

    unsigned char* const self = static_cast<unsigned char*>(device);

    int centre0 = 0;
    int centre1 = 0;
    if (which == 2) {
        if (At<int>(self, 0x44) < 2) {
            centre0 = At<short>(self, 0x3c);
            centre1 = At<short>(self, 0x3e);
        }
    } else {
        if (At<int>(self, 0x50) < 2) {
            centre0 = At<short>(self, 0x48);
            centre1 = At<short>(self, 0x4a);
        }
    }

    void* const map = self + 0x150;

    for (int index = 0; index < 2; ++index) {
        int amount;

        if (ReadBit(map, self[0x70a + index]) != 0) {
            const unsigned char* const bits = self + index * 8;
            amount = ReadBit(map, bits[0x720]);
            amount += ReadBit(map, bits[0x721]) * 2;
            amount += ReadBit(map, bits[0x722]) * 4;
            amount += ReadBit(map, bits[0x727]) << 7;
            amount += ReadBit(map, bits[0x726]) << 6;
            amount += ReadBit(map, bits[0x725]) << 5;
            amount += ReadBit(map, bits[0x724]) << 4;
            if ((amount & 0xf0) != 0) {
                amount += ReadBit(map, bits[0x723]) * 8;
            } else {
                amount += 8;
            }
        } else {
            const unsigned char* const bits = self + index * 7;
            if (ReadBit(map, bits[0x70c]) != 0) {
                if (ReadBit(map, bits[0x710]) != 0) {
                    amount = ReadBit(map, bits[0x712]) + 6;
                } else {
                    amount = ReadBit(map, bits[0x711]) + 4;
                }
            } else if (ReadBit(map, bits[0x70d]) != 0) {
                amount = ReadBit(map, bits[0x70f]) + 2;
            } else {
                amount = ReadBit(map, bits[0x70e]);
            }
        }

        if (amount != 0 && ReadBit(map, self[0x708 + index]) != 0) {
            amount = -amount;
        }

        if (index != 0) {
            axes[1] = static_cast<short>(centre1 + amount);
        } else {
            axes[0] = static_cast<short>(centre0 + amount);
        }
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00807371, nfs::video::DecodeStickPair_807371);
NFS_DIAGNOSTIC_CODE(0x00807371, nfs::video::DecodeStickPair_807371);
