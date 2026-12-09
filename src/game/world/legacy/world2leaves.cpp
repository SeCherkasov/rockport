#include "core/hook.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Small members of the second world unit (zWorld2) with no caller left in
// the image: truncations through the CRT, byte pairs, flag tests and indexed
// element addresses.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The CRT's _ftol at 0x007C4B80 takes its argument in st(0) and answers in
// edx:eax with a plain `ret`; C has no spelling for that, so the load and
// the call are one asm statement. The callee pops the value it was handed.
// The float is loaded straight from where it lies, not copied through the
// FPU first.
inline long long TruncateThroughCrt(const float* value) {
    long long answer;
    void (*const target)() = ::nfs::math::LoadX87TruncationEntry();
    __asm__ volatile("flds (%1)\n\t"
                     "call *%2"
                     : "=A"(answer)
                     : "r"(value), "r"(target)
                     : "ecx", "cc", "memory", "st", "st(1)", "st(2)",
                       "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

}  // namespace

// 0x00762090, 9 bytes, and byte for byte again at 0x00762110 and
// 0x007621F0. The float argument truncated by `fld; jmp 0x007C4B80`; the
// answer is _ftol's edx:eax. cdecl, one word, `ret` (the callee's).
long long Truncate_762090(float value) {
    return TruncateThroughCrt(&value);
}

// 0x00762470, 19 bytes. Copies the two bytes of the source over this, the
// first before the second is read; answers this. thiscall, one stack word,
// `ret 4`.
void* NFS_THISCALL Copy_762470(void* self, const unsigned char* source) {
    At<unsigned char>(self, 0x0) = source[0];
    At<unsigned char>(self, 0x1) = source[1];
    return self;
}

// 0x00762490, 18 bytes. Stores the two byte arguments at +0x00 and +0x01;
// answers this. thiscall, two stack words, `ret 8`.
void* NFS_THISCALL Construct_762490(void* self, unsigned char first,
                                    unsigned char second) {
    At<unsigned char>(self, 0x0) = first;
    At<unsigned char>(self, 0x1) = second;
    return self;
}

// 0x00762710, 8 bytes. The halfword at +0x06, zero-extended, minus 2.
// thiscall, no stack words, `ret`.
int NFS_THISCALL Count_762710(void* self) {
    return static_cast<int>(At<unsigned short>(self, 0x6)) - 2;
}

// 0x00762970, 18 bytes. Both bytes at +0x26 and +0x27 are read first, then
// written to out[0] and out[1]; answers out. thiscall, one stack word,
// `ret 4`.
unsigned char* NFS_THISCALL Pair_762970(void* self, unsigned char* out) {
    const unsigned char second = At<unsigned char>(self, 0x27);
    const unsigned char first = At<unsigned char>(self, 0x26);
    out[0] = first;
    out[1] = second;
    return out;
}

// 0x00762990, 12 bytes. 1 when either of the two low bits of the byte at
// +0x12 is set, else 0, in the whole of eax (`neg; sbb; neg`). thiscall,
// no stack words, `ret`.
int NFS_THISCALL AnyLowBits_762990(void* self) {
    return (At<unsigned char>(self, 0x12) & 0x3) != 0 ? 1 : 0;
}

// 0x007629B0, 11 bytes. Bit 1 of the byte at +0x12, zero-extended.
// thiscall, no stack words, `ret`.
int NFS_THISCALL Bit1_7629b0(void* self) {
    return (At<unsigned char>(self, 0x12) >> 1) & 0x1;
}

// 0x007629C0, 13 bytes. The address of the 16-byte element index + 1 from
// this. thiscall, one stack word, `ret 4`.
void* NFS_THISCALL Element_7629c0(void* self, int index) {
    return static_cast<unsigned char*>(self) + (index + 1) * 16;
}

// 0x007629D0, 20 bytes. this + the halfword at +0x02 + index * 32 + 0x10.
// thiscall, one stack word, `ret 4`.
void* NFS_THISCALL Element_7629d0(void* self, int index) {
    unsigned char* const base = static_cast<unsigned char*>(self) +
                                At<unsigned short>(self, 0x2);
    return base + index * 32 + 0x10;
}

// 0x00762AA0, 17 bytes. 1 when the byte at +0x01 of the argument shares no
// bit with the byte at +0x00 of this, else 0 (`neg; sbb; inc`), in the
// whole of eax. thiscall, one stack word, `ret 4`.
int NFS_THISCALL Disjoint_762aa0(void* self, void* other) {
    const unsigned char mask = At<unsigned char>(other, 0x1) &
                               At<unsigned char>(self, 0x0);
    return mask == 0 ? 1 : 0;
}

// 0x00762AC0, 18 bytes (halfword at +0x0E), and 0x00762AE0, 18 bytes
// (halfword at +0x12). 1 when the argument's zero-extended halfword shares
// no bit with the word at +0x00 of this, else 0. thiscall, one stack word,
// `ret 4`.
template <unsigned Offset>
int NFS_THISCALL DisjointMask_762ac0(void* self, void* other) {
    const unsigned mask = At<unsigned short>(other, Offset) &
                          At<unsigned>(self, 0x0);
    return mask == 0 ? 1 : 0;
}

// 0x00762C00, 9 bytes. The float argument times itself, left wide in
// st(0) (`fld; fmul DWORD; ret`). cdecl, one word, `ret`.
long double Square_762c00(float value) {
    return static_cast<long double>(value) * value;
}

// 0x007635C0, 9 bytes. Zeroes the word at +0x0C and the byte at +0x10.
// thiscall, no stack words, `ret`.
void NFS_THISCALL Reset_7635c0(void* self) {
    At<unsigned>(self, 0xc) = 0;
    At<unsigned char>(self, 0x10) = 0;
}

// 0x00763760, 15 bytes. row * (word at +0x1C) + column. thiscall, two
// stack words, `ret 8`.
int NFS_THISCALL CellIndex_763760(void* self, int row, int column) {
    return At<int>(self, 0x1c) * row + column;
}

// 0x00763770, 23 bytes. The word at that cell index in the array the
// pointer at +0x20 holds. thiscall, two stack words, `ret 8`.
unsigned NFS_THISCALL Cell_763770(void* self, int row, int column) {
    const int index = At<int>(self, 0x1c) * row + column;
    return At<unsigned*>(self, 0x20)[index];
}

// 0x007638B0, 14 bytes. The address of the 64-byte element `index` of the
// array the pointer at +0x00 holds. thiscall, one stack word, `ret 4`.
void* NFS_THISCALL Element_7638b0(void* self, int index) {
    return At<unsigned char*>(self, 0x0) + index * 64;
}

// 0x00763940, 17 bytes, and byte for byte again at 0x0076C760. Zeroes the
// five words at +0x00..+0x10. thiscall, no stack words, `ret`.
void NFS_THISCALL Clear_763940(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0xc) = 0;
}

// 0x00763B00, 16 bytes. The address of the 64-byte element (halfword
// index) of the array the pointer at +0x08 holds. thiscall, one stack
// word, `ret 4`.
void* NFS_THISCALL Element_763b00(void* self, unsigned short index) {
    return At<unsigned char*>(self, 0x8) + index * 64;
}

// 0x00763B10, 16 bytes. The address of the 0x70-byte element (halfword
// index) of the array the pointer at +0x10 holds. thiscall, one stack
// word, `ret 4`.
void* NFS_THISCALL Element_763b10(void* self, unsigned short index) {
    return At<unsigned char*>(self, 0x10) + index * 0x70;
}

// 0x00769890, 11 bytes. this + 0x10 + (word at +0x04) * 64. thiscall, no
// stack words, `ret`.
void* NFS_THISCALL Current_769890(void* self) {
    return static_cast<unsigned char*>(self) + At<int>(self, 0x4) * 64 +
           0x10;
}

// 0x007698F0, 14 bytes. The word at +0x00 becomes 0 and the word at +0x04
// becomes -1. thiscall, no stack words, `ret`.
void NFS_THISCALL Reset_7698f0(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0xffffffffu;
}

// 0x0076A470, 21 bytes. 1 when the first halfword is below the second,
// unsigned (`cmp; sbb; neg`), else 0. stdcall, two words, `ret 8`.
int NFS_STDCALL Less_76a470(const unsigned short* left,
                            const unsigned short* right) {
    return *left < *right ? 1 : 0;
}

// 0x0076B020, 21 bytes. Advances the pointer at +0x00 by `count` 40-byte
// elements; answers this. thiscall, one stack word, `ret 4`.
void* NFS_THISCALL Advance_76b020(void* self, int count) {
    At<unsigned char*>(self, 0x0) += count * 40;
    return self;
}

// 0x0076BB70, 15 bytes. The larger of two bytes, unsigned (`ja`), in al.
// cdecl, two words, `ret`.
unsigned char Max_76bb70(unsigned char first, unsigned char second) {
    return first > second ? first : second;
}

// 0x0076C300, 21 bytes, and byte for byte again at 0x00772770. Advances
// the pointer held at `cursor` by `count` 40-byte elements; eax is left
// holding the cursor. cdecl, two words, `ret`.
unsigned char** Advance_76c300(unsigned char** cursor, int count) {
    *cursor += count * 40;
    return cursor;
}

// 0x0076D0F0, 23 bytes. Bits 4..17 of the word at +0x00 as a signed
// number (`shl 14; sar 18`), loaded by `fild` and times the float at
// 0x009B3A68, left wide in st(0). thiscall, no stack words, `ret`.
long double NFS_THISCALL Scaled_76d0f0(void* self) {
    const int field = static_cast<int>(At<unsigned>(self, 0x0) << 14) >> 18;
    return static_cast<long double>(field) * NFS_OBJ(roadLaneProfileScale);
}

// 0x00771A20, 21 bytes. *out = (pointer at +0x00) + index 40-byte
// elements; answers out. thiscall, two stack words, `ret 8`.
unsigned char** NFS_THISCALL ElementAt_771a20(void* self, unsigned char** out,
                                              int index) {
    *out = At<unsigned char*>(self, 0x0) + index * 40;
    return out;
}

// 0x007720E0, 23 bytes. *out = (pointer at +0x00) + index 48-byte
// elements; answers out. thiscall, two stack words, `ret 8`.
unsigned char** NFS_THISCALL ElementAt_7720e0(void* self, unsigned char** out,
                                              int index) {
    *out = At<unsigned char*>(self, 0x0) + index * 48;
    return out;
}

// 0x00781F40, 27 bytes. Hands its three words on to 0x00780960
// (world/computeandstore.cpp, thiscall, three stack words, `ret 0xC`)
// on the same ecx, which it never touches; answers the first word.
// thiscall, three stack words, `ret 0xC`.
using Store781f40Fn = void NFS_THISCALL(void* self, void* out, unsigned b,
                                        unsigned c);

void* NFS_THISCALL Store_781f40(void* self, void* out, unsigned b,
                                unsigned c) {
    ::nfs::CodeAt<Store781f40Fn>(0x00780960u)(self, out, b, c);
    return out;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00762090, nfs::world::Truncate_762090);
NFS_DIAGNOSTIC_CODE(0x00762090, nfs::world::Truncate_762090);
NFS_BIND_CODE(0x00762110, nfs::world::Truncate_762090);
NFS_DIAGNOSTIC_CODE(0x00762110, nfs::world::Truncate_762090);  // byte-identical twin
NFS_BIND_CODE(0x007621f0, nfs::world::Truncate_762090);
NFS_DIAGNOSTIC_CODE(0x007621f0, nfs::world::Truncate_762090);  // byte-identical twin
NFS_BIND_CODE(0x00762470, nfs::world::Copy_762470);
NFS_DIAGNOSTIC_CODE(0x00762470, nfs::world::Copy_762470);
NFS_BIND_CODE(0x00762490, nfs::world::Construct_762490);
NFS_DIAGNOSTIC_CODE(0x00762490, nfs::world::Construct_762490);
NFS_BIND_CODE(0x00762710, nfs::world::Count_762710);
NFS_DIAGNOSTIC_CODE(0x00762710, nfs::world::Count_762710);
NFS_BIND_CODE(0x00762970, nfs::world::Pair_762970);
NFS_DIAGNOSTIC_CODE(0x00762970, nfs::world::Pair_762970);
NFS_BIND_CODE(0x00762990, nfs::world::AnyLowBits_762990);
NFS_DIAGNOSTIC_CODE(0x00762990, nfs::world::AnyLowBits_762990);
NFS_BIND_CODE(0x007629b0, nfs::world::Bit1_7629b0);
NFS_DIAGNOSTIC_CODE(0x007629b0, nfs::world::Bit1_7629b0);
NFS_BIND_CODE(0x007629c0, nfs::world::Element_7629c0);
NFS_DIAGNOSTIC_CODE(0x007629c0, nfs::world::Element_7629c0);
NFS_BIND_CODE(0x007629d0, nfs::world::Element_7629d0);
NFS_DIAGNOSTIC_CODE(0x007629d0, nfs::world::Element_7629d0);
NFS_BIND_CODE(0x00762aa0, nfs::world::Disjoint_762aa0);
NFS_DIAGNOSTIC_CODE(0x00762aa0, nfs::world::Disjoint_762aa0);
NFS_BIND_CODE(0x00762ac0, nfs::world::DisjointMask_762ac0<0xeu>);
NFS_DIAGNOSTIC_CODE(0x00762ac0, nfs::world::DisjointMask_762ac0<0xeu>);
NFS_BIND_CODE(0x00762ae0, nfs::world::DisjointMask_762ac0<0x12u>);
NFS_DIAGNOSTIC_CODE(0x00762ae0, nfs::world::DisjointMask_762ac0<0x12u>);
NFS_BIND_CODE(0x00762c00, nfs::world::Square_762c00);
NFS_DIAGNOSTIC_CODE(0x00762c00, nfs::world::Square_762c00);
NFS_BIND_CODE(0x007635c0, nfs::world::Reset_7635c0);
NFS_DIAGNOSTIC_CODE(0x007635c0, nfs::world::Reset_7635c0);
NFS_BIND_CODE(0x00763760, nfs::world::CellIndex_763760);
NFS_DIAGNOSTIC_CODE(0x00763760, nfs::world::CellIndex_763760);
NFS_BIND_CODE(0x00763770, nfs::world::Cell_763770);
NFS_DIAGNOSTIC_CODE(0x00763770, nfs::world::Cell_763770);
NFS_BIND_CODE(0x007638b0, nfs::world::Element_7638b0);
NFS_DIAGNOSTIC_CODE(0x007638b0, nfs::world::Element_7638b0);
NFS_BIND_CODE(0x00763940, nfs::world::Clear_763940);
NFS_DIAGNOSTIC_CODE(0x00763940, nfs::world::Clear_763940);
NFS_BIND_CODE(0x0076c760, nfs::world::Clear_763940);
NFS_DIAGNOSTIC_CODE(0x0076c760, nfs::world::Clear_763940);  // byte-identical twin
NFS_BIND_CODE(0x00763b00, nfs::world::Element_763b00);
NFS_DIAGNOSTIC_CODE(0x00763b00, nfs::world::Element_763b00);
NFS_BIND_CODE(0x00763b10, nfs::world::Element_763b10);
NFS_DIAGNOSTIC_CODE(0x00763b10, nfs::world::Element_763b10);
NFS_BIND_CODE(0x00769890, nfs::world::Current_769890);
NFS_DIAGNOSTIC_CODE(0x00769890, nfs::world::Current_769890);
NFS_BIND_CODE(0x007698f0, nfs::world::Reset_7698f0);
NFS_DIAGNOSTIC_CODE(0x007698f0, nfs::world::Reset_7698f0);
NFS_BIND_CODE(0x0076a470, nfs::world::Less_76a470);
NFS_DIAGNOSTIC_CODE(0x0076a470, nfs::world::Less_76a470);
NFS_BIND_CODE(0x0076b020, nfs::world::Advance_76b020);
NFS_DIAGNOSTIC_CODE(0x0076b020, nfs::world::Advance_76b020);
NFS_BIND_CODE(0x0076bb70, nfs::world::Max_76bb70);
NFS_DIAGNOSTIC_CODE(0x0076bb70, nfs::world::Max_76bb70);
NFS_BIND_CODE(0x0076c300, nfs::world::Advance_76c300);
NFS_DIAGNOSTIC_CODE(0x0076c300, nfs::world::Advance_76c300);
NFS_BIND_CODE(0x0076d0f0, nfs::world::Scaled_76d0f0);
NFS_DIAGNOSTIC_CODE(0x0076d0f0, nfs::world::Scaled_76d0f0);
NFS_BIND_CODE(0x00772770, nfs::world::Advance_76c300);
NFS_DIAGNOSTIC_CODE(0x00772770, nfs::world::Advance_76c300);  // byte-identical twin
NFS_BIND_CODE(0x00771a20, nfs::world::ElementAt_771a20);
NFS_DIAGNOSTIC_CODE(0x00771a20, nfs::world::ElementAt_771a20);
NFS_BIND_CODE(0x007720e0, nfs::world::ElementAt_7720e0);
NFS_DIAGNOSTIC_CODE(0x007720e0, nfs::world::ElementAt_7720e0);
NFS_BIND_CODE(0x00781f40, nfs::world::Store_781f40);
NFS_DIAGNOSTIC_CODE(0x00781f40, nfs::world::Store_781f40);
