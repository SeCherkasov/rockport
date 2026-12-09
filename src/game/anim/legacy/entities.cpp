#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/anim/legacy/canimscene.h"
#include "game/anim/legacy/canimplayer.h"

namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs

namespace nfs::attrib {
// 0x00626C50, ours since types.cpp.
void* FindValueHandler(unsigned type_key);
}  // namespace nfs::attrib

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0044FAF0. Find the entry named by `key`; if it already carries a record
// for `name`, drop the state byte into that record's +0x10 and answer true,
// and otherwise hand name and state to 0x0044CF90 and answer false. The `this`
// the lookup needs is our own, untouched: the original never writes ecx before
// the call.
//
// The state is a stack word in both places and only its low byte is ever read
// -- the found arm widens the byte and the other pushes the word whole. The
// narrowing at the second call is anim/worldscene.cpp's spelling of the same thing, not a
// change: 0x0044CF90 reads the byte.
bool NFS_THISCALL SetOrCreate_44faf0(void* self, const void* key,
                                     void* name, unsigned state) {
    void* const entry = static_cast<CAnimPlayer*>(self)->FindAnimScene(reinterpret_cast<unsigned>(key));
    if (entry == nullptr) {
        return false;
    }
    SceneProperty* const record = static_cast<CAnimScene*>(entry)->FindProperty(name);
    if (record != nullptr) {
        record->value = static_cast<unsigned char>(state);
        return true;
    }
    static_cast<CAnimScene*>(entry)->FindOrAddProperty(name, state);
    return false;
}

// 0x00450F80. Five words copied word by word, in order.
void* NFS_THISCALL CopyFive_450f80(void* self, void* source) {
    At<unsigned>(self, 0x00) = At<unsigned>(source, 0x00);
    At<unsigned>(self, 0x04) = At<unsigned>(source, 0x04);
    At<unsigned>(self, 0x08) = At<unsigned>(source, 0x08);
    At<unsigned>(self, 0x0c) = At<unsigned>(source, 0x0c);
    At<unsigned>(self, 0x10) = At<unsigned>(source, 0x10);
    return self;
}

// 0x00451010. A type key, three zeroed words, and the handler the key resolves
// to. The handler lookup is the attribute one at 0x00626C50.
void* NFS_THISCALL Construct_451010(void* self, unsigned type_key) {
    At<unsigned>(self, 0x00) = type_key;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<void*>(self, 0x10) = nfs::attrib::FindValueHandler(type_key);
    return self;
}

// 0x00451040. The same record built from a type name rather than a key: the
// name is hashed through 0x00626C90, which is a jump onto our own HashString,
// and the hash is both the key that is stored and the key the handler lookup
// is given.
void* NFS_THISCALL Construct_451040(void* self, const char* type_name,
                                    unsigned third, unsigned fourth) {
    const unsigned type_key = nfs::HashString(type_name);
    At<unsigned>(self, 0x00) = type_key;
    At<const char*>(self, 0x04) = type_name;
    At<unsigned>(self, 0x08) = third;
    At<unsigned>(self, 0x0c) = fourth;
    At<void*>(self, 0x10) = nfs::attrib::FindValueHandler(type_key);
    return self;
}

// 0x004510C0. The +0x04 word, but only if the low bit of +0x10 is set.
unsigned NFS_THISCALL ValueIfFlag_4510c0(void* self) {
    if ((At<unsigned>(self, 0x10) & 1) == 0) {
        return 0;
    }
    return At<unsigned>(self, 0x4);
}

// 0x004510F0. Whether the +0x04 word is anything at all, spelled by the
// original as the carry out of `cmp 0, x`.
int NFS_THISCALL HasValue_4510f0(void* self) {
    return At<unsigned>(self, 0x4) != 0 ? 1 : 0;
}

// 0x00451100. The half-word at +0x06 keeps its top bit and takes the argument
// for everything else. The argument is or-ed in whole and stored narrow, so a
// value wider than fifteen bits loses its top before it lands.
unsigned NFS_THISCALL StoreLow15_451100(void* self, unsigned value) {
    const unsigned kept = At<unsigned short>(self, 0x6) & 0x8000u;
    const unsigned merged = kept | value;
    At<unsigned short>(self, 0x6) = static_cast<unsigned short>(merged);
    return merged;
}

// 0x00451130. The other half of the pair: the half-word at +0x06 without its
// top bit.
unsigned NFS_THISCALL LoadLow15_451130(void* self) {
    return At<unsigned short>(self, 0x6) & 0x7fffu;
}

// 0x00451150. The half-word at +0x04, and four when it is zero.
unsigned NFS_THISCALL SizeOrFour_451150(void* self) {
    const unsigned short size = At<unsigned short>(self, 0x4);
    if (size == 0) {
        return 4;
    }
    return size;
}

// 0x004511E0. The empty record: a null word, the +0x04 pointer aimed at the
// record itself, and the three bytes above it cleared.
void* NFS_THISCALL Construct_4511e0(void* self) {
    At<unsigned>(self, 0x00) = 0;
    At<void*>(self, 0x04) = self;
    At<unsigned short>(self, 0x08) = 0;
    At<unsigned char>(self, 0x0a) = 0;
    At<unsigned char>(self, 0x0b) = 0;
    return self;
}

// 0x00451210. Bit 1 of the flag byte.
unsigned NFS_THISCALL Bit1_451210(void* self) {
    return (static_cast<unsigned>(At<unsigned char>(self, 0xb)) >> 1) & 1u;
}

// 0x00451240. The complement of bit 6 of the flag byte -- the original
// inverts the whole register and then keeps one bit.
unsigned NFS_THISCALL NotBit6_451240(void* self) {
    return ~(static_cast<unsigned>(At<unsigned char>(self, 0xb)) >> 6) & 1u;
}

// 0x00451250. The record aimed back at itself, and the first word cleared. The
// flag byte is not touched, which is what separates this from 0x004511E0.
void NFS_THISCALL Reset_451250(void* self) {
    At<void*>(self, 0x04) = self;
    At<unsigned>(self, 0x00) = 0;
}

// 0x00451260. Whether the record holds anything: bit 4 of the flag byte says
// the +0x04 word is a displacement and therefore always does, and otherwise it
// holds something exactly when it does not point back at the record.
int NFS_THISCALL IsSet_451260(void* self) {
    if ((At<unsigned char>(self, 0xb) & 0x10) != 0) {
        return 1;
    }
    if (At<void*>(self, 0x4) != self) {
        return 1;
    }
    return 0;
}

// 0x00451280. Where the value lives. Bit 5 says the value is the record's own
// +0x04 slot; otherwise the +0x04 word is the answer, and bit 4 says it is a
// displacement from the base the caller hands in.
void* NFS_THISCALL PointerOrSelf_451280(void* self, unsigned base) {
    const unsigned char flags = At<unsigned char>(self, 0xb);
    if ((flags & 0x20) != 0) {
        return static_cast<unsigned char*>(self) + 4;
    }
    unsigned value = At<unsigned>(self, 0x4);
    if ((flags & 0x10) != 0) {
        value += base;
    }
    return reinterpret_cast<void*>(value);
}

// 0x004512A0. The same without the bit-5 arm.
void* NFS_THISCALL Pointer_4512a0(void* self, unsigned base) {
    unsigned value = At<unsigned>(self, 0x4);
    if ((At<unsigned char>(self, 0xb) & 0x10) != 0) {
        value += base;
    }
    return reinterpret_cast<void*>(value);
}

// 0x004512B0. The first word, but only for a record that holds something.
unsigned NFS_THISCALL FirstWordIfSet_4512b0(void* self) {
    if ((At<unsigned char>(self, 0xb) & 0x10) == 0 &&
        At<void*>(self, 0x4) == self) {
        return 0;
    }
    return At<unsigned>(self, 0x0);
}

// 0x004512D0. How many entries the record carries: nothing at all for an empty
// record, one for a record whose bit 1 is clear, and otherwise the half-word
// two bytes into whatever the value points at -- reached the same way
// 0x004512A0 reaches it.
unsigned NFS_THISCALL CountIfSet_4512d0([[maybe_unused]] void*,
                                      [[maybe_unused]] unsigned) {
    // Preserve partial DL, the conditional raw base load and the original C/D replies.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov dl,BYTE PTR [ecx+0xb]\n\t"  // 0x004512D0
        "mov al,dl\n\t"  // 0x004512D3
        "shr al,0x4\n\t"  // 0x004512D5
        "and al,0x1\n\t"  // 0x004512D8
        "jne L_attrib_provider_004512d0_004512e1_%=\n\t"  // 0x004512DA
        "cmp DWORD PTR [ecx+0x4],ecx\n\t"  // 0x004512DC
        "je L_attrib_provider_004512d0_00451300_%=\n\t"  // 0x004512DF
        "L_attrib_provider_004512d0_004512e1_%=:\n\t"
        "test dl,0x2\n\t"  // 0x004512E1
        "je L_attrib_provider_004512d0_004512f8_%=\n\t"  // 0x004512E4
        "test al,al\n\t"  // 0x004512E6
        "mov ecx,DWORD PTR [ecx+0x4]\n\t"  // 0x004512E8
        "je L_attrib_provider_004512d0_004512f1_%=\n\t"  // 0x004512EB
        "add ecx,DWORD PTR [esp+0x4]\n\t"  // 0x004512ED
        "L_attrib_provider_004512d0_004512f1_%=:\n\t"
        "movzx eax,WORD PTR [ecx+0x2]\n\t"  // 0x004512F1
        "ret 0x4\n\t"  // 0x004512F5
        "L_attrib_provider_004512d0_004512f8_%=:\n\t"
        "mov eax,0x1\n\t"  // 0x004512F8
        "ret 0x4\n\t"  // 0x004512FD
        "L_attrib_provider_004512d0_00451300_%=:\n\t"
        "xor eax,eax\n\t"  // 0x00451300
        "ret 0x4\n\t"  // 0x00451302
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00451330. Move the source record into this one and leave the source empty.
// The three reads are interleaved with the writes the way the original
// interleaves them, and the source keeps its +0x08 half-word.
void NFS_THISCALL MoveFrom_451330(void* self, void* source) {
    At<unsigned>(self, 0x00) = At<unsigned>(source, 0x00);
    At<unsigned short>(self, 0x08) = At<unsigned short>(source, 0x08);
    At<unsigned>(self, 0x04) = At<unsigned>(source, 0x04);
    At<unsigned char>(self, 0x0b) = At<unsigned char>(source, 0x0b);

    At<void*>(source, 0x04) = source;
    At<unsigned char>(source, 0x0b) = 0;
    At<unsigned>(source, 0x00) = 0;
}

// 0x00451360. Twenty times the count, taken down by sixteen and then rounded
// up to the next multiple of four -- five bytes an entry, packed into words.
unsigned AlignedSize_451360(unsigned count) {
    const unsigned bytes = ((count + count * 4u) << 2) >> 4;
    return (bytes + 3u) & 0xfffffffcu;
}

namespace {

// The twelve-byte record at `index` of the array the object heads, and whether
// it holds anything. The array's base is the first word and its length the
// second.
inline unsigned char* RecordAt(void* self, unsigned index) {
    return At<unsigned char*>(self, 0x0) + index * 12u;
}

inline bool RecordIsSet(unsigned char* record) {
    return (record[0xb] & 0x10) != 0 ||
           *reinterpret_cast<void**>(record + 4) != record;
}

}  // namespace

// 0x00451390. Whether the record at `index` holds anything. An index past the
// length answers no without the array being touched.
int NFS_THISCALL SlotIsSet_451390(void* self, unsigned index) {
    if (index >= At<unsigned>(self, 0x4)) {
        return 0;
    }
    return RecordIsSet(RecordAt(self, index)) ? 1 : 0;
}

// 0x004513C0. The first word of the record at `index`, or zero if it holds
// nothing. The index is not checked here.
unsigned NFS_THISCALL SlotWord_4513c0(void* self, unsigned index) {
    unsigned char* const record = RecordAt(self, index);
    if (!RecordIsSet(record)) {
        return 0;
    }
    return *reinterpret_cast<unsigned*>(record);
}

// 0x004513F0. The record at `index` itself, or null when the index is past the
// length or the record holds nothing.
void* NFS_THISCALL SlotPointer_4513f0(void* self, unsigned index) {
    if (index >= At<unsigned>(self, 0x4)) {
        return nullptr;
    }
    unsigned char* const record = RecordAt(self, index);
    if (!RecordIsSet(record)) {
        return nullptr;
    }
    return record;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0044faf0, nfs::anim::SetOrCreate_44faf0);
NFS_DIAGNOSTIC_CODE(0x0044faf0, nfs::anim::SetOrCreate_44faf0);
NFS_BIND_CODE(0x00450f80, nfs::anim::CopyFive_450f80);
NFS_DIAGNOSTIC_CODE(0x00450f80, nfs::anim::CopyFive_450f80);
NFS_BIND_CODE(0x00451010, nfs::anim::Construct_451010);
NFS_DIAGNOSTIC_CODE(0x00451010, nfs::anim::Construct_451010);
NFS_BIND_CODE(0x00451040, nfs::anim::Construct_451040);
NFS_DIAGNOSTIC_CODE(0x00451040, nfs::anim::Construct_451040);
NFS_BIND_CODE(0x004510c0, nfs::anim::ValueIfFlag_4510c0);
NFS_DIAGNOSTIC_CODE(0x004510c0, nfs::anim::ValueIfFlag_4510c0);
NFS_BIND_CODE(0x004510f0, nfs::anim::HasValue_4510f0);
NFS_DIAGNOSTIC_CODE(0x004510f0, nfs::anim::HasValue_4510f0);
NFS_BIND_CODE(0x00451100, nfs::anim::StoreLow15_451100);
NFS_DIAGNOSTIC_CODE(0x00451100, nfs::anim::StoreLow15_451100);
NFS_BIND_CODE(0x00451130, nfs::anim::LoadLow15_451130);
NFS_DIAGNOSTIC_CODE(0x00451130, nfs::anim::LoadLow15_451130);
NFS_BIND_CODE(0x00451150, nfs::anim::SizeOrFour_451150);
NFS_DIAGNOSTIC_CODE(0x00451150, nfs::anim::SizeOrFour_451150);
NFS_BIND_CODE(0x004511e0, nfs::anim::Construct_4511e0);
NFS_DIAGNOSTIC_CODE(0x004511e0, nfs::anim::Construct_4511e0);
NFS_BIND_CODE(0x00451210, nfs::anim::Bit1_451210);
NFS_DIAGNOSTIC_CODE(0x00451210, nfs::anim::Bit1_451210);
NFS_BIND_CODE(0x00451240, nfs::anim::NotBit6_451240);
NFS_DIAGNOSTIC_CODE(0x00451240, nfs::anim::NotBit6_451240);
NFS_BIND_CODE(0x00451250, nfs::anim::Reset_451250);
NFS_DIAGNOSTIC_CODE(0x00451250, nfs::anim::Reset_451250);
NFS_BIND_CODE(0x00451260, nfs::anim::IsSet_451260);
NFS_DIAGNOSTIC_CODE(0x00451260, nfs::anim::IsSet_451260);
NFS_BIND_CODE(0x00451280, nfs::anim::PointerOrSelf_451280);
NFS_DIAGNOSTIC_CODE(0x00451280, nfs::anim::PointerOrSelf_451280);
NFS_BIND_CODE(0x004512a0, nfs::anim::Pointer_4512a0);
NFS_DIAGNOSTIC_CODE(0x004512a0, nfs::anim::Pointer_4512a0);
NFS_BIND_CODE(0x004512b0, nfs::anim::FirstWordIfSet_4512b0);
NFS_DIAGNOSTIC_CODE(0x004512b0, nfs::anim::FirstWordIfSet_4512b0);
NFS_BIND_CODE(0x004512d0, nfs::anim::CountIfSet_4512d0);
NFS_DIAGNOSTIC_CODE(0x004512d0, nfs::anim::CountIfSet_4512d0);
NFS_BIND_CODE(0x00451330, nfs::anim::MoveFrom_451330);
NFS_DIAGNOSTIC_CODE(0x00451330, nfs::anim::MoveFrom_451330);
NFS_BIND_CODE(0x00451360, nfs::anim::AlignedSize_451360);
NFS_DIAGNOSTIC_CODE(0x00451360, nfs::anim::AlignedSize_451360);
NFS_BIND_CODE(0x00451390, nfs::anim::SlotIsSet_451390);
NFS_DIAGNOSTIC_CODE(0x00451390, nfs::anim::SlotIsSet_451390);
NFS_BIND_CODE(0x004513c0, nfs::anim::SlotWord_4513c0);
NFS_DIAGNOSTIC_CODE(0x004513c0, nfs::anim::SlotWord_4513c0);
NFS_BIND_CODE(0x004513f0, nfs::anim::SlotPointer_4513f0);
NFS_DIAGNOSTIC_CODE(0x004513f0, nfs::anim::SlotPointer_4513f0);
