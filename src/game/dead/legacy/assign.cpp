#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/dead/objects.h"

namespace nfs::sweep01 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

// 0x008A8060, a word per character: the value of a base64 digit, or 255 where
// the character is not one. Indexed by the character sign-extended, which is
// what `movsx` does at 0x0065326E and what makes the table read below the
// table for anything above 0x7F. That is the original's arithmetic and not a
// slip of ours.
inline const unsigned* DecodeTable() {
    return reinterpret_cast<const unsigned*>(NFS_AT(rdata_008A8060));
}

}  // namespace

// 0x00653230, `ret`: base64 decode, four arguments and the caller takes them
// off. The answer is the number of bytes the input decodes to, which is
// counted even when there is nowhere to put them: a null destination or one
// too small still returns the length.
unsigned Base64Decode_653230(const char* input, unsigned length,
                             unsigned char* destination, unsigned capacity) {
    if (input == nullptr) {
        return 0;
    }
    if ((length & 3u) != 0) {
        return 0;
    }
    // The original always reaches the table through a register, even where
    // the index is a constant. Without the barrier GCC computes
    // 0x008A8060 + 61 * 4 for the '=' branches and names an address the
    // original does not have.
    const unsigned* table = DecodeTable();
    asm("" : "+r"(table));
    unsigned read = 0;
    unsigned written = 0;
    while (read < length) {
        const unsigned char first = static_cast<unsigned char>(input[read]);
        const unsigned char second =
            static_cast<unsigned char>(input[read + 1]);
        const unsigned char third = static_cast<unsigned char>(input[read + 2]);
        const unsigned char fourth =
            static_cast<unsigned char>(input[read + 3]);
        read += 4;

        const int slot0 = static_cast<signed char>(first);
        const int slot1 = static_cast<signed char>(second);
        const int slot2 = static_cast<signed char>(third);
        const int slot3 = static_cast<signed char>(fourth);

        if (table[slot0] == 0xffu && first != 0x3d) {
            return 0;
        }
        if (table[slot1] == 0xffu && second != 0x3d) {
            return 0;
        }
        if (table[slot2] == 0xffu && third != 0x3d) {
            return 0;
        }
        if (table[slot3] == 0xffu && fourth != 0x3d) {
            return 0;
        }

        const unsigned produced =
            (third == 0x3d) ? 1u : ((fourth == 0x3d) ? 2u : 3u);

        if (destination != nullptr && capacity >= written + 2u) {
            if (produced >= 1u) {
                destination[written] = static_cast<unsigned char>(
                    (table[slot0] << 2) | (table[slot1] >> 4));
            }
            if (produced >= 2u) {
                destination[written + 1] = static_cast<unsigned char>(
                    (table[slot1] << 4) | (table[slot2] >> 2));
            }
            if (produced >= 3u) {
                destination[written + 2] = static_cast<unsigned char>(
                    (table[slot2] << 6) | table[slot3]);
            }
        }
        written += produced;
    }
    return written;
}

// ---------------------------------------------------------------------------
// Four bodies of one shape: a time is divided by a period and the channel it
// belongs to is put back to the start of its curve. They differ in where the
// channels sit and in what the fields are called at each of them, so each is
// written out rather than folded into one template with six offsets.

// 0x0068DDA0, `ret 0x4`: one channel, the object itself.
void NFS_THISCALL RestartChannel_68dda0(void* self, float period) {
    At<float>(self, 0xd0) = period / At<float>(self, 0xc4);
    At<float>(self, 0xfc) = period;
    At<float>(self, 0x110) = 1.0f;
    At<unsigned char>(self, 0x134) = 0;
    At<unsigned>(self, 0xf0) = 0;
    At<unsigned>(self, 0x108) = 0;
    At<unsigned>(self, 0xf4) = 0;
    At<unsigned>(self, 0xc8) = 0;
    At<unsigned>(self, 0xcc) = 0;
    At<unsigned>(self, 0x130) = 0;
}

// 0x0068FEA0, `ret 0x4`: the same on the other layout.
void NFS_THISCALL RestartChannel_68fea0(void* self, float period) {
    At<float>(self, 0xd0) = period / At<float>(self, 0xc4);
    At<float>(self, 0xf4) = period;
    At<float>(self, 0x108) = 1.0f;
    At<unsigned char>(self, 0x10c) = 0;
    At<unsigned>(self, 0xe8) = 0;
    At<unsigned>(self, 0x114) = 0;
    At<unsigned>(self, 0x110) = 0;
    At<unsigned>(self, 0xc8) = 0;
    At<unsigned>(self, 0xcc) = 0;
}

// 0x0068F750, `ret 0x4`: the neighbouring stop. The argument is on the stack
// and the body never reads it. The phase is cleared unless both the period and
// the second rate are at or below zero; a NaN in either answers "at or below",
// which is what the x87 form the original branches on says and what `>` says
// here.
void NFS_THISCALL StopCurve_68f750(void* self, unsigned) {
    At<unsigned>(self, 0xd4) = 0;
    At<unsigned>(self, 0xe4) = 0;
    At<unsigned char>(self, 0x104) = 0;
    At<unsigned>(self, 0xfc) = 0;
    if (At<float>(self, 0xcc) > 0.0f || At<float>(self, 0xc8) > 0.0f) {
        At<unsigned>(self, 0xd0) = 0;
    }
    At<unsigned>(self, 0xd8) = 0;
    At<unsigned>(self, 0xdc) = 0;
}

// ---------------------------------------------------------------------------
// Objects and their fields.

// 0x0066A2B0, `ret 0x4`: an assignment that copies everything but the word at
// +0xC and the three bytes above the flag at +0x2C. The answer is the object
// assigned to.
void* NFS_THISCALL Assign_66a2b0(void* self, const void* source) {
    At<unsigned>(self, 0x00) = At<unsigned>(source, 0x00);
    At<unsigned>(self, 0x04) = At<unsigned>(source, 0x04);
    At<unsigned>(self, 0x08) = At<unsigned>(source, 0x08);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x10);
    At<unsigned>(self, 0x14) = At<unsigned>(source, 0x14);
    At<unsigned>(self, 0x18) = At<unsigned>(source, 0x18);
    At<unsigned>(self, 0x1c) = At<unsigned>(source, 0x1c);
    At<unsigned>(self, 0x20) = At<unsigned>(source, 0x20);
    At<unsigned>(self, 0x24) = At<unsigned>(source, 0x24);
    At<unsigned>(self, 0x28) = At<unsigned>(source, 0x28);
    At<unsigned char>(self, 0x2c) = At<unsigned char>(source, 0x2c);
    At<unsigned>(self, 0x30) = At<unsigned>(source, 0x30);
    At<unsigned>(self, 0x34) = At<unsigned>(source, 0x34);
    return self;
}

// 0x006689E0, `ret 0x4`: the same shape on a shorter object -- two flag bytes
// at +0x24 and +0x25, and the word at +0xC skipped again.
void* NFS_THISCALL Assign_6689e0(void* self, const void* source) {
    At<unsigned>(self, 0x00) = At<unsigned>(source, 0x00);
    At<unsigned>(self, 0x04) = At<unsigned>(source, 0x04);
    At<unsigned>(self, 0x08) = At<unsigned>(source, 0x08);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x10);
    At<unsigned>(self, 0x14) = At<unsigned>(source, 0x14);
    At<unsigned>(self, 0x18) = At<unsigned>(source, 0x18);
    At<unsigned>(self, 0x1c) = At<unsigned>(source, 0x1c);
    At<unsigned>(self, 0x20) = At<unsigned>(source, 0x20);
    At<unsigned char>(self, 0x24) = At<unsigned char>(source, 0x24);
    At<unsigned char>(self, 0x25) = At<unsigned char>(source, 0x25);
    At<unsigned>(self, 0x28) = At<unsigned>(source, 0x28);
    return self;
}

// 0x00669150, `ret 0x4`: and again with everything a word, up to +0x2C.
void* NFS_THISCALL Assign_669150(void* self, const void* source) {
    At<unsigned>(self, 0x00) = At<unsigned>(source, 0x00);
    At<unsigned>(self, 0x04) = At<unsigned>(source, 0x04);
    At<unsigned>(self, 0x08) = At<unsigned>(source, 0x08);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x10);
    At<unsigned>(self, 0x14) = At<unsigned>(source, 0x14);
    At<unsigned>(self, 0x18) = At<unsigned>(source, 0x18);
    At<unsigned>(self, 0x1c) = At<unsigned>(source, 0x1c);
    At<unsigned>(self, 0x20) = At<unsigned>(source, 0x20);
    At<unsigned>(self, 0x24) = At<unsigned>(source, 0x24);
    At<unsigned>(self, 0x28) = At<unsigned>(source, 0x28);
    At<unsigned>(self, 0x2c) = At<unsigned>(source, 0x2c);
    return self;
}

// 0x00650DA0, `ret 0x8`: two three-component vectors written in, the two
// halfwords at +0xC cleared and the five words from +0x1C to +0x2C with them.
void NFS_THISCALL Init_650da0(void* self, const float* first,
                              const float* second) {
    At<float>(self, 0x00) = first[0];
    At<float>(self, 0x04) = first[1];
    At<float>(self, 0x08) = first[2];
    At<float>(self, 0x10) = second[0];
    At<float>(self, 0x14) = second[1];
    At<float>(self, 0x18) = second[2];
    At<unsigned short>(self, 0x0c) = 0;
    At<unsigned short>(self, 0x0e) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2c) = 0;
}

// 0x00655D40, `ret 0x14`: three words, six more copied from a block, a flag
// byte and a zero beside it. The answer is the object.
void* NFS_THISCALL Init_655d40(void* self, unsigned first, unsigned second,
                               unsigned third, const unsigned* block,
                               unsigned char flag) {
    At<unsigned>(self, 0x00) = first;
    At<unsigned>(self, 0x04) = second;
    At<unsigned>(self, 0x08) = third;
    At<unsigned>(self, 0x10) = block[0];
    At<unsigned>(self, 0x14) = block[1];
    At<unsigned>(self, 0x18) = block[2];
    At<unsigned>(self, 0x1c) = block[3];
    At<unsigned>(self, 0x20) = block[4];
    At<unsigned>(self, 0x24) = block[5];
    At<unsigned char>(self, 0x28) = flag;
    At<unsigned char>(self, 0x29) = 0;
    return self;
}

// 0x00649310, `ret 0x4`: a limit is put away as a halfword and turned into the
// float the mode at +0x4 asks for. Mode two answers with a pair of constants
// that are not floats of any obvious value, and they are carried across as the
// words they are.
void NFS_THISCALL SetLimit_649310(void* self, unsigned short limit) {
    At<unsigned char>(self, 0x18) = 1;
    At<unsigned short>(self, 0x1e) = limit;
    if (limit == 0) {
        At<unsigned>(self, 0x0c) = 0;
        At<unsigned>(self, 0x10) = 0;
        return;
    }
    switch (At<int>(self, 4)) {
        case 0:
            At<unsigned>(self, 0x10) = 0;
            ::nfs::StoreWord<float>(
                self, 0x0c, static_cast<float>(static_cast<int>(limit)));
            break;
        case 1:
            At<unsigned>(self, 0x10) = 0;
            ::nfs::StoreWord<float>(self, 0x0c,
                static_cast<float>(static_cast<int>(limit) - 1));
            break;
        case 2:
            At<unsigned>(self, 0x10) = 0xcb18967fu;
            At<unsigned>(self, 0x0c) = 0x4b18967fu;
            break;
        default:
            break;
    }
}

// ---------------------------------------------------------------------------
// Small arithmetic.

// 0x006794E0, `ret 0x8`: the widest of a list of three-component boxes, taken
// under a scale that may be negative. The first node is copied in whole and
// each one after it decides component by component; the comparison is written
// so that the widest under a negative scale is the narrowest, which is what
// the original's `fcompp` answers.
void NFS_THISCALL WidestBox_6794e0(void* self, float scale, float* out) {
    out[0] = 0.0f;
    out[1] = 0.0f;
    out[2] = 0.0f;

    void* head = At<void*>(self, 4);
    void* node = At<void*>(head, 0);
    while (node != head) {
        if (node == At<void*>(head, 0)) {
            out[0] = At<float>(node, 0x08);
            out[1] = At<float>(node, 0x0c);
            out[2] = At<float>(node, 0x10);
        } else {
            if (!(scale * At<float>(node, 0x10) < scale * out[2])) {
                out[2] = At<float>(node, 0x10);
            }
            if (!(scale * At<float>(node, 0x08) < scale * out[0])) {
                out[0] = At<float>(node, 0x08);
            }
            if (!(scale * At<float>(node, 0x0c) < scale * out[1])) {
                out[1] = At<float>(node, 0x0c);
            }
        }
        node = At<void*>(node, 0);
        head = At<void*>(self, 4);
    }
}

// 0x00652650, `ret 0xC`: `count` low bits of `value` written into the bit
// stream the object begins with, starting at bit `offset`. The byte is read
// back and rewritten every bit, which is what the original does.
void NFS_THISCALL WriteBits_652650(void* self, int offset, int value,
                                   int count) {
    unsigned char* byte =
        reinterpret_cast<unsigned char*>(Bytes(self, 0)) + offset / 8;
    int bit = offset & 7;
    for (int step = 0; step < count; ++step) {
        const unsigned char mask = static_cast<unsigned char>(1u << bit);
        const unsigned char piece =
            static_cast<unsigned char>(((value >> step) & 1) << bit);
        *byte = static_cast<unsigned char>(
            (*byte & static_cast<unsigned char>(~mask)) | piece);
        bit = (bit + 1) & 7;
        if (bit == 0) {
            ++byte;
        }
    }
}

}  // namespace nfs::sweep01

NFS_BIND_CODE(0x00653230, nfs::sweep01::Base64Decode_653230);
NFS_DIAGNOSTIC_CODE(0x00653230, nfs::sweep01::Base64Decode_653230);
NFS_BIND_CODE(0x0068dda0, nfs::sweep01::RestartChannel_68dda0);
NFS_DIAGNOSTIC_CODE(0x0068dda0, nfs::sweep01::RestartChannel_68dda0);
NFS_BIND_CODE(0x0068fea0, nfs::sweep01::RestartChannel_68fea0);
NFS_DIAGNOSTIC_CODE(0x0068fea0, nfs::sweep01::RestartChannel_68fea0);
NFS_BIND_CODE(0x0068f750, nfs::sweep01::StopCurve_68f750);
NFS_DIAGNOSTIC_CODE(0x0068f750, nfs::sweep01::StopCurve_68f750);
NFS_BIND_CODE(0x0066a2b0, nfs::sweep01::Assign_66a2b0);
NFS_DIAGNOSTIC_CODE(0x0066a2b0, nfs::sweep01::Assign_66a2b0);
NFS_BIND_CODE(0x006689e0, nfs::sweep01::Assign_6689e0);
NFS_DIAGNOSTIC_CODE(0x006689e0, nfs::sweep01::Assign_6689e0);
NFS_BIND_CODE(0x00669150, nfs::sweep01::Assign_669150);
NFS_DIAGNOSTIC_CODE(0x00669150, nfs::sweep01::Assign_669150);
NFS_BIND_CODE(0x00650da0, nfs::sweep01::Init_650da0);
NFS_DIAGNOSTIC_CODE(0x00650da0, nfs::sweep01::Init_650da0);
NFS_BIND_CODE(0x00655d40, nfs::sweep01::Init_655d40);
NFS_DIAGNOSTIC_CODE(0x00655d40, nfs::sweep01::Init_655d40);
NFS_BIND_CODE(0x00649310, nfs::sweep01::SetLimit_649310);
NFS_DIAGNOSTIC_CODE(0x00649310, nfs::sweep01::SetLimit_649310);
NFS_BIND_CODE(0x006794e0, nfs::sweep01::WidestBox_6794e0);
NFS_DIAGNOSTIC_CODE(0x006794e0, nfs::sweep01::WidestBox_6794e0);
NFS_BIND_CODE(0x00652650, nfs::sweep01::WriteBits_652650);
NFS_DIAGNOSTIC_CODE(0x00652650, nfs::sweep01::WriteBits_652650);
