#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/world/roads/current_track.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/world/streaming/world_streaming_depth.h"
#include <bit>
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"
#include "core/preserve.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The run from 0x007216E0 to 0x00723550: leaves of the region grid and of the
// slot pools that sit next to it at the tail of the image.
//
// They are not one subsystem. What holds them together is their shape -- a
// handful of loads, one branch, at most one call out -- and their address
// range. Three families do recur and are worth naming, because reading one
// member of each is what makes the rest mechanical:
//
//   * a cell number written as a letter and a remainder. 0x00721820 gives the
//     letter, 0x00721840 the remainder, 0x007217E0 puts them back together,
//     and 0x00721850, 0x00721880 and 0x007218B0 say whether the parts fall in
//     range. The row count they measure against is the word at 0x00903164;
//   * bitsets. Two layouts, and they must not be confused: 0x00721710 and
//     0x00721730 work on the array behind the pointer at +0x04, while
//     0x00721A70, 0x00722BE0 and 0x00722C00 work on the object itself;
//   * packed vertices -- sixteen-bit fields scaled by 0x00890980 -- read one
//     at a time by 0x00721B30 and 0x00721B50 and three at a time by
//     0x00721AC0.
//
// Where a callee is already ours it is called by name and declared below with
// the convention its definition carries; a declaration that drops NFS_THISCALL
// links silently and moves the caller's frame by four bytes, which is what
// make decls exists for. Where the callee is still the game's, the address is
// used through OriginalAt with the convention read out of its prologue.
//
// 0x00722AB0 is reached by address from forwarders.cpp as well as from the
// game; that call site names the code that lives there -- `CodeAt`.

namespace nfs::math {
int ComponentsWithinTolerance2(const float* left, const float* right,
                               float tolerance);
void MergeRangeWithRange(float* low, float* high, const float* otherLow,
                         const float* otherHigh);
bool PointInsideRingOnStack(const void* point, const void* ring, int count);
bool SegmentsCrossXY(const void* firstStart, const void* firstEnd,
                     const void* secondStart, const void* secondEnd);
}  // namespace nfs::math


namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The same, where the original indexes the field rather than naming it: the
// index is signed and the original's `[reg+idx*2+off]` walks backwards for a
// negative one, which pointer arithmetic on the field type reproduces.
template <class T>
T& AtIndex(void* base, unsigned offset, int index) {
    return reinterpret_cast<T*>(static_cast<unsigned char*>(base) +
                                offset)[index];
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A float literal of the original, named by the address it sits at.
float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The original's `rep stos` written as itself. Spelled as a loop, or handed to
// __builtin_memset, GCC at -O3 turns the run into a call to memset -- a call
// the original does not make.
void FillDwordsZero(void* destination, unsigned count) {
    void* cursor = destination;
    unsigned remaining = count;
    __asm__ volatile("rep stosl"
                     : "+D"(cursor), "+c"(remaining)
                     : "a"(0u)
                     : "memory");
}




}  // namespace

// ------------------------------------------------------------ cell names --

// 0x007217E0 and 0x00721800, byte for byte the same body: a letter A..T back
// into the hundreds of a cell number, with the remainder added on.
int LetterToCell_7217e0_Body(char letter, int remainder) {
    return std::bit_cast<int>(static_cast<unsigned>((letter - 0x40) * 100) + static_cast<unsigned>(remainder));
}
NFS_KEEP_EDX_CDECL_R(2, int, LetterToCell_7217e0, (char letter, int remainder), LetterToCell_7217e0_Body)

// 0x00721820. The hundreds of a cell number back into its letter.
int CellToLetter_721820(int value) { return value / 100 + 0x40; }

// 0x00721840. What is left of a cell number below the hundreds.
int CellRemainder_721840(int value) { return value % 100; }

// 0x00721850. Whether the letter a cell number carries is one of A..T. The
// original adds 0x40 into al, so the range test is a signed byte one and a
// quotient past 0x7F wraps rather than passing.
int LetterInRange_721850(int value) {
    const signed char letter = static_cast<signed char>(value / 100 + 0x40);
    if (letter < 0x41 || letter > 0x54) { return 0; }
    return 1;
}

// 0x00721880. The whole cell number: the letter in A..T and the remainder in
// [1, 0x00903164). Only al carries the answer -- the failing letter path
// clears the byte and leaves the quotient in the rest of eax -- so the type
// is a byte one.
bool CellInRange_721880(int value) {
    const signed char letter = static_cast<signed char>(value / 100 + 0x40);
    if (letter < 0x41 || letter > 0x54) { return false; }
    const int remainder = value % 100;
    return remainder >= 1 && remainder < Global<int>(NFS_AT(data_00903164));
}

// 0x007218B0. Whether the remainder falls in the second band of 0x00903164
// rows rather than the first.
int IsLODScenerySectionNumber(int value) {
    const int remainder = value % 100;
    const int band = Global<int>(NFS_AT(data_00903164));
    if (remainder < band) { return 0; }
    if (remainder >= band + band) { return 0; }
    return 1;
}

// 0x00721940 and 0x00721950. One band up and one band down.
int BandUp_721940_Body(int value) { return std::bit_cast<int>(static_cast<unsigned>(value) + Global<unsigned>(NFS_AT(data_00903164))); }
NFS_KEEP_EDX_CDECL_R(1, int, BandUp_721940, (int value), BandUp_721940_Body)
int BandDown_721950(int value) { return value - Global<int>(NFS_AT(data_00903164)); }

// ----------------------------------------------------------------- bits --

// 0x00721710. The bitset behind +0x00 (capacity in bits) and +0x04 (the byte
// array) cleared: the original zeroes capacity/8 bytes.
__attribute__((naked)) void NFS_THISCALL ClearBits_721710([[maybe_unused]] void* self) {
    // The original returns EDX=byte count, ECX=0 and preserves its original REP fault/load order.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        ".byte 0x8b,0xd1 # mov edx, ecx\n\t"
        "mov ecx, dword ptr [edx]\n\t"
        "sar ecx, 3\n\t"
        "push edi\n\t"
        "mov edi, dword ptr [edx + 4]\n\t"
        ".byte 0x8b,0xd1 # mov edx, ecx\n\t"
        "shr ecx, 2\n\t"
        ".byte 0x33,0xc0 # xor eax, eax\n\t"
        "rep stosd dword ptr es:[edi], eax\n\t"
        ".byte 0x8b,0xca # mov ecx, edx\n\t"
        "and ecx, 3\n\t"
        "rep stosb byte ptr es:[edi], al\n\t"
        "pop edi\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00721730. One bit set in that array. The answer left in eax is the byte
// the bit went into.
unsigned char* NFS_THISCALL SetBit_721730(void* self, int index) {
    unsigned char* const byte =
        static_cast<unsigned char*>(At<void*>(self, 0x4)) + (index >> 3);
    *byte = static_cast<unsigned char>(
        *byte | (1u << (static_cast<unsigned>(index) & 7u)));
    return byte;
}

// 0x00721A70. One bit read out of the other layout, where the object itself is
// the byte array. `neg dl / sbb edx,edx / neg edx` answers one for a bit that
// is set.
bool NFS_THISCALL TestBit_721a70(void* self, int index) {
    const unsigned byte = static_cast<unsigned char*>(self)[index >> 3];
    return (byte & (1u << (static_cast<unsigned>(index) & 7u))) != 0;
}

// 0x00722BE0. The same bit left in eax as the mask it was tested with, not as
// nought or one.
int NFS_THISCALL BitMask_722be0(void* self, int index) {
    const unsigned mask = 1u << (static_cast<unsigned>(index) & 7u);
    const unsigned byte = static_cast<unsigned char*>(self)[index >> 3];
    return static_cast<int>(mask & byte);
}

// 0x00722C00. The same bit answered the other way round: one when the bit is
// CLEAR. The original's tail is `neg dl / sbb edx,edx / inc edx`, where
// 0x00721A70 ends `neg dl / sbb edx,edx / neg edx` -- one instruction apart
// and the opposite answer.
int NFS_THISCALL BitClear_722c00(void* self, int index) {
    const unsigned mask = 1u << (static_cast<unsigned>(index) & 7u);
    const unsigned byte = static_cast<unsigned char*>(self)[index >> 3];
    return (mask & byte) != 0 ? 0 : 1;
}

// ------------------------------------------------------- packed vertices --

// 0x00721B30 (+0x08) and 0x00721B50 (+0x10). Sign-extend the packed word,
// shift its integer bits by thirteen and multiply on x87. The original
// overwrites the consumed index slot, leaves the shifted word in ECX and
// returns the extended ST(0) product without a float store or stack ADD.
template <unsigned Offset>
__attribute__((naked)) float NFS_THISCALL VertexComponent([[maybe_unused]] void* self, [[maybe_unused]] int index) {
    // Retain original ordered accesses, GP/flags and complete x87 operations.
    static_assert(Offset == 0x8 || Offset == 0x10);
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [esp + 4]\n\t"
        ".byte 0x0f,0xbf,0x4c,0x41 # movsx ecx, WORD[self+index*2+Offset]\n\t"
        ".byte %c0\n\t"
        "shl ecx, 0xd\n\t"
        "mov dword ptr [esp + 4], ecx\n\t"
        "fild dword ptr [esp + 4]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x890980]\n\t"
        ".long " NFS_ASM_AT(sharedFixed16Unit, +0x0, 0x00890980) "\n\t"
        "ret 4\n\t"
        ".att_syntax prefix\n\t"
        : : "i"(Offset) : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00721CC0. The +0x08 component the low two bits of the byte at +0x01 pick.
__attribute__((naked)) float NFS_THISCALL VertexComponentLow_721cc0([[maybe_unused]] void* self) {
    // Retain original ordered accesses, GP/flags and complete x87 operations.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "push ecx\n\t"
        ".byte 0x33,0xc0 # xor eax, eax\n\t"
        "mov al, byte ptr [ecx + 1]\n\t"
        "and eax, 3\n\t"
        "movsx ecx, word ptr [ecx + eax*2 + 8]\n\t"
        "shl ecx, 0xd\n\t"
        "mov dword ptr [esp], ecx\n\t"
        "fild dword ptr [esp]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x890980]\n\t"
        ".long " NFS_ASM_AT(sharedFixed16Unit, +0x0, 0x00890980) "\n\t"
        "pop ecx\n\t"
        "ret \n\t"
        ".att_syntax prefix\n\t"
        : :  : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00721D40. The +0x10 component the top two bits of that byte pick.
__attribute__((naked)) float NFS_THISCALL VertexComponentHigh_721d40([[maybe_unused]] void* self) {
    // Retain original ordered accesses, GP/flags and complete x87 operations.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "push ecx\n\t"
        "movzx eax, byte ptr [ecx + 1]\n\t"
        "shr eax, 6\n\t"
        "movsx ecx, word ptr [ecx + eax*2 + 0x10]\n\t"
        "shl ecx, 0xd\n\t"
        "mov dword ptr [esp], ecx\n\t"
        "fild dword ptr [esp]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x890980]\n\t"
        ".long " NFS_ASM_AT(sharedFixed16Unit, +0x0, 0x00890980) "\n\t"
        "pop ecx\n\t"
        "ret \n\t"
        ".att_syntax prefix\n\t"
        : :  : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00721AC0. All three components at once. The third is not like the other
// two: the object's own word at +0x04 is carried above it and the pair is
// shifted by eight rather than thirteen.
//
// The original opens two slots on the stack and fills both of them, along with
// the argument slot it has already consumed, before it stores the first float.
// Every read is written out here before every store for that reason: the
// answer may share storage with the record.
__attribute__((naked)) void NFS_THISCALL UnpackVertex_721ac0([[maybe_unused]] void* self, [[maybe_unused]] float* result, [[maybe_unused]] int index) {
    // Retain original ordered accesses, GP/flags and complete x87 operations.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp, 8\n\t"
        "mov eax, dword ptr [esp + 0x10]\n\t"
        "movsx edx, word ptr [ecx + eax*2 + 0x10]\n\t"
        "shl edx, 0xd\n\t"
        "push esi\n\t"
        "movsx esi, word ptr [ecx + 4]\n\t"
        "mov dword ptr [esp + 4], edx\n\t"
        "movsx edx, word ptr [ecx + eax*2 + 0x18]\n\t"
        "movsx eax, word ptr [ecx + eax*2 + 8]\n\t"
        "shl esi, 8\n\t"
        ".byte 0x3,0xd6 # add edx, esi\n\t"
        "shl edx, 8\n\t"
        "shl eax, 0xd\n\t"
        "mov dword ptr [esp + 0x14], eax\n\t"
        "mov eax, dword ptr [esp + 0x10]\n\t"
        "mov dword ptr [esp + 8], edx\n\t"
        "fild dword ptr [esp + 0x14]\n\t"
        "pop esi\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x890980]\n\t"
        ".long " NFS_ASM_AT(sharedFixed16Unit, +0x0, 0x00890980) "\n\t"
        "fstp dword ptr [eax]\n\t"
        "fild dword ptr [esp]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x890980]\n\t"
        ".long " NFS_ASM_AT(sharedFixed16Unit, +0x0, 0x00890980) "\n\t"
        "fstp dword ptr [eax + 4]\n\t"
        "fild dword ptr [esp + 4]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x890980]\n\t"
        ".long " NFS_ASM_AT(sharedFixed16Unit, +0x0, 0x00890980) "\n\t"
        "fstp dword ptr [eax + 8]\n\t"
        "add esp, 8\n\t"
        "ret 8\n\t"
        ".att_syntax prefix\n\t"
        : :  : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00722C40. Reload the scale, multiply and call the original _ftol for
// each component before its WORD store and the next component load. Keep
// the translation DWORD copies and all implicit GP outputs in their order.
__attribute__((naked)) void NFS_THISCALL PackMatrix_722c40([[maybe_unused]] void* self, [[maybe_unused]] float* source) {
    // Preserve the complete original operation and ordered access stream.
    __asm__ volatile(
        ".byte 0x56 # push esi\n\t"
        ".byte 0x57 # push edi\n\t"
        ".byte 0x8b,0x7c,0x24,0xc # mov edi, dword ptr [esp + 0xc]\n\t"
        ".byte 0xd9,0x7 # fld dword ptr [edi]\n\t"
        ".byte 0x8b,0xf1 # mov esi, ecx\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8b2a38]\n\t"
        ".long " NFS_ASM_AT(rdata_008B2A38, +0x0, 0x008b2a38) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 " # call 0x7c4b80\n\t"
        ".byte 0x66,0x89,0x46,0x2c # mov word ptr [esi + 0x2c], ax\n\t"
        ".byte 0xd9,0x47,0x4 # fld dword ptr [edi + 4]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8b2a38]\n\t"
        ".long " NFS_ASM_AT(rdata_008B2A38, +0x0, 0x008b2a38) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 " # call 0x7c4b80\n\t"
        ".byte 0x66,0x89,0x46,0x2e # mov word ptr [esi + 0x2e], ax\n\t"
        ".byte 0xd9,0x47,0x8 # fld dword ptr [edi + 8]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8b2a38]\n\t"
        ".long " NFS_ASM_AT(rdata_008B2A38, +0x0, 0x008b2a38) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 " # call 0x7c4b80\n\t"
        ".byte 0x66,0x89,0x46,0x30 # mov word ptr [esi + 0x30], ax\n\t"
        ".byte 0xd9,0x47,0x10 # fld dword ptr [edi + 0x10]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8b2a38]\n\t"
        ".long " NFS_ASM_AT(rdata_008B2A38, +0x0, 0x008b2a38) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 " # call 0x7c4b80\n\t"
        ".byte 0x66,0x89,0x46,0x32 # mov word ptr [esi + 0x32], ax\n\t"
        ".byte 0xd9,0x47,0x14 # fld dword ptr [edi + 0x14]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8b2a38]\n\t"
        ".long " NFS_ASM_AT(rdata_008B2A38, +0x0, 0x008b2a38) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 " # call 0x7c4b80\n\t"
        ".byte 0x66,0x89,0x46,0x34 # mov word ptr [esi + 0x34], ax\n\t"
        ".byte 0xd9,0x47,0x18 # fld dword ptr [edi + 0x18]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8b2a38]\n\t"
        ".long " NFS_ASM_AT(rdata_008B2A38, +0x0, 0x008b2a38) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 " # call 0x7c4b80\n\t"
        ".byte 0x66,0x89,0x46,0x36 # mov word ptr [esi + 0x36], ax\n\t"
        ".byte 0xd9,0x47,0x20 # fld dword ptr [edi + 0x20]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8b2a38]\n\t"
        ".long " NFS_ASM_AT(rdata_008B2A38, +0x0, 0x008b2a38) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 " # call 0x7c4b80\n\t"
        ".byte 0x66,0x89,0x46,0x38 # mov word ptr [esi + 0x38], ax\n\t"
        ".byte 0xd9,0x47,0x24 # fld dword ptr [edi + 0x24]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8b2a38]\n\t"
        ".long " NFS_ASM_AT(rdata_008B2A38, +0x0, 0x008b2a38) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 " # call 0x7c4b80\n\t"
        ".byte 0x66,0x89,0x46,0x3a # mov word ptr [esi + 0x3a], ax\n\t"
        ".byte 0xd9,0x47,0x28 # fld dword ptr [edi + 0x28]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x8b2a38]\n\t"
        ".long " NFS_ASM_AT(rdata_008B2A38, +0x0, 0x008b2a38) "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 " # call 0x7c4b80\n\t"
        ".byte 0x66,0x89,0x46,0x3c # mov word ptr [esi + 0x3c], ax\n\t"
        ".byte 0x8b,0x47,0x30 # mov eax, dword ptr [edi + 0x30]\n\t"
        ".byte 0x89,0x46,0x20 # mov dword ptr [esi + 0x20], eax\n\t"
        ".byte 0x8b,0x4f,0x34 # mov ecx, dword ptr [edi + 0x34]\n\t"
        ".byte 0x89,0x4e,0x24 # mov dword ptr [esi + 0x24], ecx\n\t"
        ".byte 0x8b,0x57,0x38 # mov edx, dword ptr [edi + 0x38]\n\t"
        ".byte 0x5f # pop edi\n\t"
        ".byte 0x89,0x56,0x28 # mov dword ptr [esi + 0x28], edx\n\t"
        ".byte 0x5e # pop esi\n\t"
        ".byte 0xc2,0x4,0x0 # ret 4\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00722BA0. Two whole numbers packed as a pair of five-bit fields, the
// second argument in the high half. Both are shifted right by five first, so
// what is handed in is a distance and not an index. The original truncates the
// second argument before the first.
__attribute__((naked)) int PackPair_722ba0([[maybe_unused]] float first, [[maybe_unused]] float second) {
    // Preserve the complete original operation and ordered access stream.
    __asm__ volatile(
        ".byte 0xd9,0x44,0x24,0x8 # fld dword ptr [esp + 8]\n\t"
        ".byte 0x56 # push esi\n\t"
        "call " NFS_ASM_TRUNCATE_X87 " # call 0x7c4b80\n\t"
        ".byte 0xd9,0x44,0x24,0x8 # fld dword ptr [esp + 8]\n\t"
        ".byte 0x8b,0xf0 # mov esi, eax\n\t"
        ".byte 0xc1,0xfe,0x5 # sar esi, 5\n\t"
        ".byte 0x83,0xe6,0x1f # and esi, 0x1f\n\t"
        ".byte 0xc1,0xe6,0x5 # shl esi, 5\n\t"
        "call " NFS_ASM_TRUNCATE_X87 " # call 0x7c4b80\n\t"
        ".byte 0xc1,0xf8,0x5 # sar eax, 5\n\t"
        ".byte 0x83,0xe0,0x1f # and eax, 0x1f\n\t"
        ".byte 0x3,0xc6 # add eax, esi\n\t"
        ".byte 0x5e # pop esi\n\t"
        ".byte 0xc3 # ret \n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// --------------------------------------------------------------- shapes --

// 0x007216E0. The two-component tolerance test of 0x0045F6D0 with the object
// itself as the left-hand pair and 0.001 -- the immediate 0x3A83126F, which is
// that float exactly -- as the tolerance.
__attribute__((naked)) int NFS_THISCALL PointsClose_7216e0([[maybe_unused]] void* self, [[maybe_unused]] const float* other) {
    // Preserve the complete original operation and ordered access stream.
    __asm__ volatile(
        ".byte 0x8b,0x44,0x24,0x4 # mov eax, dword ptr [esp + 4]\n\t"
        ".byte 0x68,0x6f,0x12,0x83,0x3a # push 0x3a83126f\n\t"
        ".byte 0x50 # push eax\n\t"
        ".byte 0x51 # push ecx\n\t"
        "call " NFS_ASM_CODE(4585168) " # call 0x45f6d0\n\t"
        ".byte 0x83,0xc4,0xc # add esp, 0xc\n\t"
        ".byte 0xc2,0x4,0x0 # ret 4\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x007219C0. The size of the record whose count sits in the signed byte at
// +0x0A: eight bytes each over a header of 0x24.
int NFS_THISCALL RecordSize_7219c0(void* self) {
    return At<signed char>(self, 0xa) * 8 + 0x24;
}

// 0x00721A00. The same with the count at +0x0F, two bytes each and a header of
// 0x14.
int NFS_THISCALL RecordSize_721a00(void* self) {
    return At<signed char>(self, 0xf) * 2 + 0x14;
}

// 0x00722D40. The same with the count in the signed word at +0x0E, two bytes
// each over a header of 0x17 rounded down to a multiple of four.
int NFS_THISCALL RecordSize_722d40(void* self) {
    return (At<short>(self, 0xe) * 2 + 0x17) & ~3;
}

// 0x00723520. The same with the count in the signed byte at +0x13, eight bytes
// each over a header of 0x14.
int NFS_THISCALL RecordSize_723520(void* self) {
    return At<signed char>(self, 0x13) * 8 + 0x14;
}

// 0x00723530. The end of that record -- the same arithmetic taken from the
// object rather than from nought.
void* NFS_THISCALL RecordEnd_723530(void* self) {
    return static_cast<unsigned char*>(self) +
           (At<signed char>(self, 0x13) * 8 + 0x14);
}

// 0x00721A30. Whether the sixteen-bit key appears in the table of
// (int16)[self+0x18] entries that starts at +0x1A. The original walks for an
// index, answers -1 when the walk runs out, and then asks only whether the
// index came out non-negative -- so nothing but "found" survives, in a byte.
bool NFS_THISCALL ContainsKey_721a30(void* self, unsigned key) {
    const int count = At<short>(self, 0x18);
    const short wanted = static_cast<short>(key);
    const short* const entry = &At<short>(self, 0x1a);
    for (int index = 0; index < count; ++index) {
        if (entry[index] == wanted) { return true; }
    }
    return false;
}

// 0x00721DA0. The record `index` steps past the fourth, sixteen bytes each.
__attribute__((naked)) void* NFS_THISCALL RecordAt_721da0([[maybe_unused]] void* self, [[maybe_unused]] int index) {
    // Preserve the original GP outputs, flags and ordered accesses.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [esp + 4]\n\t"
        "add eax, 3\n\t"
        "shl eax, 4\n\t"
        ".byte 0x3,0xc1 # add eax, ecx\n\t"
        "ret 4\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00721DC0. The object's own index in the array the pointer at 0x009A3A0C
// starts: records of 0x80 bytes.
int NFS_THISCALL IndexOfSelf_721dc0(void* self) {
    const int distance = static_cast<int>(reinterpret_cast<unsigned>(self)) -
                         Global<int>(NFS_AT(bss_009A3A0C));
    return distance >> 7;
}

// 0x00722D80. Record `index` of the array at +0x18, 72 bytes each.
__attribute__((naked)) void* NFS_THISCALL RecordAt_722d80([[maybe_unused]] void* self, [[maybe_unused]] int index) {
    // Preserve the original GP outputs, flags and ordered accesses.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [esp + 4]\n\t"
        "mov ecx, dword ptr [ecx + 0x18]\n\t"
        "lea eax, [eax + eax*8]\n\t"
        "lea eax, [ecx + eax*8]\n\t"
        "ret 4\n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00722D90. The index of a record in the array at +0x20, 64 bytes each.
int NFS_THISCALL IndexOf_722d90(void* self, void* record) {
    const int distance = static_cast<int>(reinterpret_cast<unsigned>(record)) -
                         At<int>(self, 0x20);
    return distance >> 6;
}

// 0x00722D20. The byte at +0x00, widened.
__attribute__((naked)) unsigned NFS_THISCALL Kind_722d20([[maybe_unused]] void* self) {
    // Preserve the original GP outputs, flags and ordered accesses.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        ".byte 0x33,0xc0 # xor eax, eax\n\t"
        "mov al, byte ptr [ecx]\n\t"
        "and eax, 0xff\n\t"
        "ret \n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00722940. Whether the pointer at +0x14 is the one handed in.
bool NFS_THISCALL Holds_722940(void* self, void* value) {
    return At<void*>(self, 0x14) == value;
}

// 0x00722500. The word at +0x06 of the object at +0x0C put back to 0xFFFF,
// when there is one. The pointer is what stays in eax.
__attribute__((naked)) void* NFS_THISCALL ClearHandle_722500([[maybe_unused]] void* self) {
    // Preserve the original GP outputs, flags and ordered accesses.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [ecx + 0xc]\n\t"
        ".byte 0x85,0xc0 # test eax, eax\n\t"
        "je L_rg_72250d_%=\n\t"
        "mov word ptr [eax + 6], 0xffff\n\t"
        "L_rg_72250d_%=:\n\t"
        "ret \n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00721FA0. The byte at +0x6F of the sixteen-byte record the index at +0xF0
// picks, taken as a fraction of 255.
__attribute__((naked)) float NFS_THISCALL RecordByte_721fa0([[maybe_unused]] void* self) {
    // Retain original ordered accesses, GP/flags and complete x87 operations.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "push ecx\n\t"
        "mov eax, dword ptr [ecx + 0xf0]\n\t"
        "shl eax, 4\n\t"
        "movzx ecx, byte ptr [eax + ecx + 0x6f]\n\t"
        "mov dword ptr [esp], ecx\n\t"
        "fild dword ptr [esp]\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x899dd0]\n\t"
        ".long " NFS_ASM_AT(sharedUnsignedByteNormalizationScale, +0x0, 0x00899dd0) "\n\t"
        "pop ecx\n\t"
        "ret \n\t"
        ".att_syntax prefix\n\t"
        : :  : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00721E00. One counter at 0x00915FD8 stepped up or down by the byte handed
// in. The new value is what stays in eax.
int BumpCounter_721e00_Body(char up) {
    unsigned value = ::nfs::world::WorldStreamingDepth();
    if (up != 0) {
        ++value;
    } else {
        --value;
    }
    ::nfs::world::WorldStreamingDepth() = value;
    return std::bit_cast<int>(value);
}
NFS_KEEP_EDX_CDECL_R(1, int, BumpCounter_721e00, (char up), BumpCounter_721e00_Body)

// 0x007227D0. A jitter for a pair of grid coordinates: two products folded
// together and the low four bits taken as an index into the sixteen floats at
// 0x009020A8.
__attribute__((naked)) float Jitter_7227d0([[maybe_unused]] int first, [[maybe_unused]] int second) {
    // Retain original ordered accesses, GP/flags and complete x87 operations.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [esp + 4]\n\t"
        "mov edx, dword ptr [esp + 8]\n\t"
        "lea ecx, [eax + 1]\n\t"
        ".byte 0xf,0xaf,0xc2 # imul eax, edx\n\t"
        "push esi\n\t"
        "imul eax, eax, -5\n\t"
        "lea esi, [edx + 1]\n\t"
        ".byte 0xf,0xaf,0xce # imul ecx, esi\n\t"
        "lea ecx, [ecx + ecx*2]\n\t"
        ".byte 0x2b,0xc1 # sub eax, ecx\n\t"
        "and eax, 0xf\n\t"
        "pop esi\n\t"
        ".byte 0xd9,0x4,0x85 # fld dword ptr [eax*4 + 0x9020a8]\n\t"
        ".long " NFS_ASM_AT(data_009020A8, +0x0, 0x009020a8) "\n\t"
        "ret \n\t"
        ".att_syntax prefix\n\t"
        : :  : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00722800. Three separately loaded products, summed in the original
// x87 order. The source value at 0x009020D0 and scale at 0x00890968 are
// read repeatedly. A zero initial scale does not justify reassociation
// or removing reads, and the unscaled addend at 0x009020DC survives.
__attribute__((naked)) float Bias_722800() {
    // Retain original ordered accesses, GP/flags and complete x87 operations.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        ".byte 0xd9,0x5 # fld dword ptr [0x9020d0]\n\t"
        ".long " NFS_ASM_AT(data_009020D0, +0x0, 0x009020d0) "\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x890968]\n\t"
        ".long " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        ".byte 0xd8,0x5 # fadd dword ptr [0x9020dc]\n\t"
        ".long " NFS_ASM_AT(data_009020DC, +0x0, 0x009020dc) "\n\t"
        ".byte 0xd9,0x5 # fld dword ptr [0x9020d0]\n\t"
        ".long " NFS_ASM_AT(data_009020D0, +0x0, 0x009020d0) "\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x890968]\n\t"
        ".long " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "faddp st(1)\n\t"
        ".byte 0xd9,0x5 # fld dword ptr [0x9020e4]\n\t"
        ".long " NFS_ASM_AT(data_009020E4, +0x0, 0x009020e4) "\n\t"
        ".byte 0xd8,0xd # fmul dword ptr [0x890968]\n\t"
        ".long " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "faddp st(1)\n\t"
        "ret \n\t"
        ".att_syntax prefix\n\t"
        : :  : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00722D70. The signed byte at `index` of the table at 0x00902160.
int TableByte_722d70(int index) {
    return reinterpret_cast<const signed char*>(NFS_AT_INT(data_00902160))[index];
}

// 0x00721EC0. The box at +0x30 (low corner) and +0x40 (high corner) grown to
// take in the one handed in.
void NFS_THISCALL GrowBox_721ec0(void* self, const float* otherLow,
                                 const float* otherHigh) {
    math::MergeRangeWithRange(&At<float>(self, 0x30), &At<float>(self, 0x40),
                              otherLow, otherHigh);
}

// 0x00722E40. Whether any of the (int16)[self+0x40] pairs of floats that start
// at +0x44 lies within 0.001 of the point handed in. The count is read again
// on every turn of the loop, as the original reads it.
bool NFS_THISCALL HasPointNear_722e40(void* self, const float* point) {
    if (At<short>(self, 0x40) <= 0) { return false; }
    const float* entry = &At<float>(self, 0x44);
    int index = 0;
    for (;;) {
        if (math::ComponentsWithinTolerance2(entry, point, 0.001f) != 0) {
            return true;
        }
        ++index;
        entry += 2;
        if (index >= At<short>(self, 0x40)) { return false; }
    }
}

// 0x007232F0. The point against the ring of those same corners.
bool NFS_THISCALL PointInside_7232f0(void* self, void* point) {
    return math::PointInsideRingOnStack(point, &At<float>(self, 0x44),
                                        At<short>(self, 0x40));
}

// 0x00723550. Whether the segment from the object's first point to the one at
// +0x08 crosses the segment handed in.
bool NFS_THISCALL SegmentCrosses_723550(void* self, void* otherStart,
                                        void* otherEnd) {
    return math::SegmentsCrossXY(self, static_cast<unsigned char*>(self) + 0x8,
                                 otherStart, otherEnd);
}

// -------------------------------------------------------------- globals --

// 0x00722400. The signed word at +0x8A of the object at 0x009A3A20, or nought
// when there is none.
int SlotField_722400() {
    void* const object = ::nfs::world::CurrentTrackRecord();
    if (object == nullptr) { return 0; }
    return At<short>(object, 0x8a);
}

// 0x00722460. Record `index` of the array at 0x009A3A08, 96 bytes each. No
// bound is checked here; 0x00722480 is what put the array there.
__attribute__((naked)) void* RecordAt_722460([[maybe_unused]] int index) {
    // Preserve the original GP outputs, flags and ordered accesses.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax, dword ptr [esp + 4]\n\t"
        ".byte 0x8b,0xd # mov ecx, dword ptr [0x9a3a08]\n\t"
        ".long " NFS_ASM_AT(bss_009A3A08, +0x0, 0x009a3a08) "\n\t"
        "lea eax, [eax + eax*2]\n\t"
        "shl eax, 5\n\t"
        ".byte 0x3,0xc1 # add eax, ecx\n\t"
        "ret \n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00722880. Record `index` of the array at 0x009A3A14, 0x120 bytes each, or
// nought when the array is absent or the index outside 0x009A3A18.
__attribute__((naked)) void* RecordAt_722880([[maybe_unused]] int index) {
    // Preserve the original GP outputs, flags and ordered accesses.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        ".byte 0x8b,0xd # mov ecx, dword ptr [0x9a3a14]\n\t"
        ".long " NFS_ASM_AT(bss_009A3A14, +0x0, 0x009a3a14) "\n\t"
        ".byte 0x85,0xc9 # test ecx, ecx\n\t"
        "je L_rg_7228a3_%=\n\t"
        "mov eax, dword ptr [esp + 4]\n\t"
        ".byte 0x85,0xc0 # test eax, eax\n\t"
        "jl L_rg_7228a3_%=\n\t"
        ".byte 0x3b,0x5 # cmp eax, dword ptr [0x9a3a18]\n\t"
        ".long " NFS_ASM_AT(bss_009A3A18, +0x0, 0x009a3a18) "\n\t"
        "jge L_rg_7228a3_%=\n\t"
        "lea eax, [eax + eax*8]\n\t"
        "shl eax, 5\n\t"
        ".byte 0x3,0xc1 # add eax, ecx\n\t"
        "ret \n\t"
        "L_rg_7228a3_%=:\n\t"
        ".byte 0x33,0xc0 # xor eax, eax\n\t"
        "ret \n\t"
        ".att_syntax prefix\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

// 0x00722480. The loader bound to chunk 0x00034191 by the archive registry
// at 0x00889CE0. The payload starts at the sixteen-byte boundary eight
// bytes past the header, and what the chunk has left over 96 gives the count.
int TakeChunk_722480(void* chunk) {
    if (At<unsigned>(chunk, 0x0) != 0x34191u) { return 0; }
    const unsigned start = (reinterpret_cast<unsigned>(chunk) + 0x17) & ~0xfu;
    const unsigned span = At<unsigned>(chunk, 0x4) - start;
    const unsigned total = span + reinterpret_cast<unsigned>(chunk) + 8;
    NFS_OBJ(bss_009A3A04) = total / 96u;
    NFS_OBJ(bss_009A3A08) = start;
    return 1;
}




}  // namespace nfs::world

NFS_BIND_CODE(0x007216e0, nfs::world::PointsClose_7216e0);
NFS_DIAGNOSTIC_CODE(0x007216e0, nfs::world::PointsClose_7216e0);
NFS_BIND_CODE(0x00721710, nfs::world::ClearBits_721710);
NFS_DIAGNOSTIC_CODE(0x00721710, nfs::world::ClearBits_721710);
NFS_BIND_CODE(0x00721730, nfs::world::SetBit_721730);
NFS_DIAGNOSTIC_CODE(0x00721730, nfs::world::SetBit_721730);
NFS_BIND_CODE(0x007217e0, nfs::world::LetterToCell_7217e0);
NFS_DIAGNOSTIC_CODE(0x007217e0, nfs::world::LetterToCell_7217e0);
NFS_BIND_CODE(0x00721800, nfs::world::LetterToCell_7217e0);
NFS_DIAGNOSTIC_CODE(0x00721800, nfs::world::LetterToCell_7217e0);
NFS_BIND_CODE(0x00721820, nfs::world::CellToLetter_721820);
NFS_DIAGNOSTIC_CODE(0x00721820, nfs::world::CellToLetter_721820);
NFS_BIND_CODE(0x00721840, nfs::world::CellRemainder_721840);
NFS_DIAGNOSTIC_CODE(0x00721840, nfs::world::CellRemainder_721840);
NFS_BIND_CODE(0x00721850, nfs::world::LetterInRange_721850);
NFS_DIAGNOSTIC_CODE(0x00721850, nfs::world::LetterInRange_721850);
NFS_BIND_CODE(0x00721880, nfs::world::CellInRange_721880);
NFS_DIAGNOSTIC_CODE(0x00721880, nfs::world::CellInRange_721880);
NFS_BIND_CODE(0x007218b0, nfs::world::IsLODScenerySectionNumber);
NFS_DIAGNOSTIC_CODE(0x007218b0, nfs::world::IsLODScenerySectionNumber);
NFS_BIND_CODE(0x00721940, nfs::world::BandUp_721940);
NFS_DIAGNOSTIC_CODE(0x00721940, nfs::world::BandUp_721940);
NFS_BIND_CODE(0x00721950, nfs::world::BandDown_721950);
NFS_DIAGNOSTIC_CODE(0x00721950, nfs::world::BandDown_721950);
NFS_BIND_CODE(0x007219c0, nfs::world::RecordSize_7219c0);
NFS_DIAGNOSTIC_CODE(0x007219c0, nfs::world::RecordSize_7219c0);
NFS_BIND_CODE(0x00721a00, nfs::world::RecordSize_721a00);
NFS_DIAGNOSTIC_CODE(0x00721a00, nfs::world::RecordSize_721a00);
NFS_BIND_CODE(0x00721a30, nfs::world::ContainsKey_721a30);
NFS_DIAGNOSTIC_CODE(0x00721a30, nfs::world::ContainsKey_721a30);
NFS_BIND_CODE(0x00721a70, nfs::world::TestBit_721a70);
NFS_DIAGNOSTIC_CODE(0x00721a70, nfs::world::TestBit_721a70);
NFS_BIND_CODE(0x00721ac0, nfs::world::UnpackVertex_721ac0);
NFS_DIAGNOSTIC_CODE(0x00721ac0, nfs::world::UnpackVertex_721ac0);
NFS_BIND_CODE(0x00721b30, nfs::world::VertexComponent<0x8>);
NFS_DIAGNOSTIC_CODE(0x00721b30, nfs::world::VertexComponent<0x8>);
NFS_BIND_CODE(0x00721b50, nfs::world::VertexComponent<0x10>);
NFS_DIAGNOSTIC_CODE(0x00721b50, nfs::world::VertexComponent<0x10>);
NFS_BIND_CODE(0x00721cc0, nfs::world::VertexComponentLow_721cc0);
NFS_DIAGNOSTIC_CODE(0x00721cc0, nfs::world::VertexComponentLow_721cc0);
NFS_BIND_CODE(0x00721d40, nfs::world::VertexComponentHigh_721d40);
NFS_DIAGNOSTIC_CODE(0x00721d40, nfs::world::VertexComponentHigh_721d40);
NFS_BIND_CODE(0x00721da0, nfs::world::RecordAt_721da0);
NFS_DIAGNOSTIC_CODE(0x00721da0, nfs::world::RecordAt_721da0);
NFS_BIND_CODE(0x00721dc0, nfs::world::IndexOfSelf_721dc0);
NFS_DIAGNOSTIC_CODE(0x00721dc0, nfs::world::IndexOfSelf_721dc0);
NFS_BIND_CODE(0x00721e00, nfs::world::BumpCounter_721e00);
NFS_DIAGNOSTIC_CODE(0x00721e00, nfs::world::BumpCounter_721e00);
NFS_BIND_CODE(0x00721ec0, nfs::world::GrowBox_721ec0);
NFS_DIAGNOSTIC_CODE(0x00721ec0, nfs::world::GrowBox_721ec0);
NFS_BIND_CODE(0x00721fa0, nfs::world::RecordByte_721fa0);
NFS_DIAGNOSTIC_CODE(0x00721fa0, nfs::world::RecordByte_721fa0);
NFS_BIND_CODE(0x00722400, nfs::world::SlotField_722400);
NFS_DIAGNOSTIC_CODE(0x00722400, nfs::world::SlotField_722400);
NFS_BIND_CODE(0x00722460, nfs::world::RecordAt_722460);
NFS_DIAGNOSTIC_CODE(0x00722460, nfs::world::RecordAt_722460);
NFS_BIND_CODE(0x00722480, nfs::world::TakeChunk_722480);
NFS_DIAGNOSTIC_CODE(0x00722480, nfs::world::TakeChunk_722480);
NFS_BIND_CODE(0x00722500, nfs::world::ClearHandle_722500);
NFS_DIAGNOSTIC_CODE(0x00722500, nfs::world::ClearHandle_722500);
NFS_BIND_CODE(0x007227d0, nfs::world::Jitter_7227d0);
NFS_DIAGNOSTIC_CODE(0x007227d0, nfs::world::Jitter_7227d0);
NFS_BIND_CODE(0x00722800, nfs::world::Bias_722800);
NFS_DIAGNOSTIC_CODE(0x00722800, nfs::world::Bias_722800);
NFS_BIND_CODE(0x00722880, nfs::world::RecordAt_722880);
NFS_DIAGNOSTIC_CODE(0x00722880, nfs::world::RecordAt_722880);
NFS_BIND_CODE(0x00722940, nfs::world::Holds_722940);
NFS_DIAGNOSTIC_CODE(0x00722940, nfs::world::Holds_722940);
NFS_BIND_CODE(0x00722ba0, nfs::world::PackPair_722ba0);
NFS_DIAGNOSTIC_CODE(0x00722ba0, nfs::world::PackPair_722ba0);
NFS_BIND_CODE(0x00722be0, nfs::world::BitMask_722be0);
NFS_DIAGNOSTIC_CODE(0x00722be0, nfs::world::BitMask_722be0);
NFS_BIND_CODE(0x00722c00, nfs::world::BitClear_722c00);
NFS_DIAGNOSTIC_CODE(0x00722c00, nfs::world::BitClear_722c00);
NFS_BIND_CODE(0x00722c40, nfs::world::PackMatrix_722c40);
NFS_DIAGNOSTIC_CODE(0x00722c40, nfs::world::PackMatrix_722c40);
NFS_BIND_CODE(0x00722d20, nfs::world::Kind_722d20);
NFS_DIAGNOSTIC_CODE(0x00722d20, nfs::world::Kind_722d20);
NFS_BIND_CODE(0x00722d40, nfs::world::RecordSize_722d40);
NFS_DIAGNOSTIC_CODE(0x00722d40, nfs::world::RecordSize_722d40);
NFS_BIND_CODE(0x00722d70, nfs::world::TableByte_722d70);
NFS_DIAGNOSTIC_CODE(0x00722d70, nfs::world::TableByte_722d70);
NFS_BIND_CODE(0x00722d80, nfs::world::RecordAt_722d80);
NFS_DIAGNOSTIC_CODE(0x00722d80, nfs::world::RecordAt_722d80);
NFS_BIND_CODE(0x00722d90, nfs::world::IndexOf_722d90);
NFS_DIAGNOSTIC_CODE(0x00722d90, nfs::world::IndexOf_722d90);
NFS_BIND_CODE(0x00722e40, nfs::world::HasPointNear_722e40);
NFS_DIAGNOSTIC_CODE(0x00722e40, nfs::world::HasPointNear_722e40);
NFS_BIND_CODE(0x007232f0, nfs::world::PointInside_7232f0);
NFS_DIAGNOSTIC_CODE(0x007232f0, nfs::world::PointInside_7232f0);
NFS_BIND_CODE(0x00723520, nfs::world::RecordSize_723520);
NFS_DIAGNOSTIC_CODE(0x00723520, nfs::world::RecordSize_723520);
NFS_BIND_CODE(0x00723530, nfs::world::RecordEnd_723530);
NFS_DIAGNOSTIC_CODE(0x00723530, nfs::world::RecordEnd_723530);
NFS_BIND_CODE(0x00723550, nfs::world::SegmentCrosses_723550);
NFS_DIAGNOSTIC_CODE(0x00723550, nfs::world::SegmentCrosses_723550);
NFS_BIND_CODE(0x00694780, nfs::world::SegmentCrosses_723550);
NFS_DIAGNOSTIC_CODE(0x00694780, nfs::world::SegmentCrosses_723550);
