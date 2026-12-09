#include "core/hook.h"
#include "core/original.h"
#include "game/anim/channels/described_field_decoder.h"




// StepToKeyedRow, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline void Write(void* base, int offset, T value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

// The four bytes of a value read back as a float. The backward half of
// 0x0049E000 needs it: see the comment there.
inline float AsFloat(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

}  // namespace

// 0x0049E000. thiscall with two stack arguments and `ret 0x8`; slot 59 of the
// table at 0x00895C98. It always answers true.
//
// The object keeps a description at +0xC and the row it stopped on at +0x10.
// The description holds the row count as a word at +6, a lead count as a byte
// at +8 and the row stride as a byte at +9. The rows begin at the lead count
// doubled plus ten when the lead count is odd and plus twelve when it is even,
// and every row opens with its own key as a float.
//
// Where the value falls against the key of the row it stopped on decides the
// direction. At or above it, the search walks forward for the first row whose
// *next* key is above the value; past the end it settles on the last row.
// Below it -- and an unordered answer counts as below -- the search walks
// backward; past the start it settles on the first row. Either way it hands
// 0x0049DEF0 the row's body, four bytes past the key, and remembers the row.
//
// The backward walk compares the value not with the key but with the four
// bytes of the row's own *address* read as a float (`mov [esp+0x18],ebp;
// fcomp DWORD PTR [esp+0x18]`, and the bytes say so: `89 6c 24 18 d8 5c 24
// 18`). That is what the original does, so that is what stands here; the
// forward walk, three instructions away, reads the key itself.
bool NFS_THISCALL StepToKeyedRow_49e000(void* self, float value, void* dest) {
    unsigned char* const object = static_cast<unsigned char*>(self);
    unsigned char* const table = Read<unsigned char*>(object, 0x0c);

    const unsigned lead = Read<unsigned char>(table, 8);
    const bool odd = (lead & 1u) != 0;
    unsigned char* const rows = table + lead * 2u + (odd ? 0x0au : 0x0cu);
    const unsigned stride = Read<unsigned char>(table, 9);
    const int count = Read<unsigned short>(table, 6);

    int index = Read<int>(object, 0x10);

    if (value >= Read<float>(rows + index * stride, 0)) {
        for (int step = index; step < count; ++step) {
            if (value < Read<float>(rows + (step + 1) * stride, 0)) {
                ::nfs::anim::DescribedFieldDecoder::Unpack(
                    self, rows + step * stride + 4, dest);
                Write<int>(object, 0x10, step);
                return true;
            }
        }
        ::nfs::anim::DescribedFieldDecoder::Unpack(self, rows + (count - 1) * stride + 4,
                                           dest);
        Write<int>(object, 0x10, count - 1);
        return true;
    }

    for (--index; index >= 0; --index) {
        unsigned char* const row = rows + index * stride;
        if (value >= AsFloat(reinterpret_cast<unsigned>(row))) {
            ::nfs::anim::DescribedFieldDecoder::Unpack(self, row + 4, dest);
            Write<int>(object, 0x10, index);
            return true;
        }
    }

    ::nfs::anim::DescribedFieldDecoder::Unpack(self, rows + 4, dest);
    Write<int>(object, 0x10, 0);
    return true;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0049e000, nfs::audio::StepToKeyedRow_49e000);
NFS_DIAGNOSTIC_CODE(0x0049e000, nfs::audio::StepToKeyedRow_49e000);
