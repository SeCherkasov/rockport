#include "game/math/scalar/fixed_point16_scale.h"
#include "core/hook.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/original.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// zGameplay.obj: small bodies of the gameplay unit, whose neighbours are in
// race/gameplayhelpers.cpp, race/gameplayhelpers2.cpp and
// race/gameplayhelpers5.cpp. Unless a comment names a caller, nothing in
// the image refers to the body.

namespace nfs::race {
namespace {

template <class T>
T& Global(::nfs::Address address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005D8C20, 9 bytes. The ring whose sentinel is at +0x28 made empty (both
// links at itself); answers the sentinel. Thiscall, `ret`.
void* NFS_THISCALL ClearRing_5d8c20(void* self) {
    void* const ring = static_cast<unsigned char*>(self) + 0x28;
    At<void*>(ring, 0x0) = ring;
    At<void*>(ring, 0x4) = ring;
    return ring;
}

// 0x005D8C30, 9 bytes. 1 when the ring at +0x28 is empty. The original
// sets only al over the sentinel's address; the answer here is a whole
// word. Thiscall, `ret`.
unsigned NFS_THISCALL RingEmpty_5d8c30(void* self) {
    void* const ring = static_cast<unsigned char*>(self) + 0x28;
    return At<void*>(ring, 0x0) == ring ? 1u : 0u;
}

// 0x005D8CA0, 14 bytes. The float at index `index` of the array that starts
// four bytes into the block held at +0x4. Thiscall, `ret 0x4`.
float NFS_THISCALL Value_5d8ca0(void* self, int index) {
    float* const values = At<float*>(self, 0x4);
    return values[index + 1];
}

// 0x0045D3A0 (stl/rings.cpp, RingPositionOf): thiscall, `ret 0x4`; with a
// null node it answers the size of the ring.
using Size5d8cb0Fn = unsigned NFS_THISCALL(void* ring, void* node);

// 0x005D8CB0, 14 bytes. The size of the ring at +0x28 of the object held
// at +0x4. Thiscall, `ret`.
unsigned NFS_THISCALL RingSize_5d8cb0(void* self) {
    unsigned char* const owner = At<unsigned char*>(self, 0x4);
    return ::nfs::CodeAt<Size5d8cb0Fn>(0x0045d3a0u)(owner + 0x28, nullptr);
}

// 0x005D8DA0, 13 bytes. The first node of the ring at +0x28, or null when
// it is empty. Thiscall, `ret`.
void* NFS_THISCALL FirstNode_5d8da0(void* self) {
    void* const ring = static_cast<unsigned char*>(self) + 0x28;
    void* const first = At<void*>(ring, 0x0);
    return first == ring ? nullptr : first;
}

// 0x005DA940, 12 bytes. The low half of the word is or-ed into the 16-bit
// flags at +0x18. Thiscall, `ret 0x4`.
void NFS_THISCALL SetFlags_5da940(void* self, unsigned flags) {
    At<unsigned short>(self, 0x18) |= static_cast<unsigned short>(flags);
}

// 0x005DAA50, 12 bytes. `value` shifted right (logical) by the count at
// +0x60; `shr eax,cl` uses only the low five bits. Thiscall, `ret 0x4`.
unsigned NFS_THISCALL Shift_5daa50(void* self, unsigned value) {
    return value >> (At<unsigned>(self, 0x60) & 0x1fu);
}

// 0x005DAA60, 12 bytes. The same with the count at +0x5C. Thiscall,
// `ret 0x4`.
unsigned NFS_THISCALL Shift_5daa60(void* self, unsigned value) {
    return value >> (At<unsigned>(self, 0x5c) & 0x1fu);
}

// 0x005DAB70, 11 bytes. Bit 1 of the byte +0x18 cleared and the word +0x1A
// zeroed. Thiscall, `ret`.
void NFS_THISCALL Reset_5dab70(void* self) {
    At<unsigned char>(self, 0x18) &= 0xfdu;
    At<unsigned short>(self, 0x1a) = 0;
}

// 0x005DACE0, 14 bytes. The second word of the eight-byte entry `index` of
// the array held at +0x1C. Thiscall, `ret 0x4`.
unsigned NFS_THISCALL Entry_5dace0(void* self, int index) {
    unsigned* const entries = At<unsigned*>(self, 0x1c);
    return entries[index * 2 + 1];
}

// 0x005DB840, 15 bytes. The low byte of the word or-ed into the byte +0x4D.
// Thiscall, `ret 0x4`.
void NFS_THISCALL SetBits_5db840(void* self, unsigned bits) {
    At<unsigned char>(self, 0x4d) |= static_cast<unsigned char>(bits);
}

// 0x005DB880, 15 bytes. 1 when none of the low byte's bits is set in the
// byte +0x4D, 0 otherwise (`neg al; sbb eax,eax; inc eax`, a whole word).
// Thiscall, `ret 0x4`.
unsigned NFS_THISCALL NoneSet_5db880(void* self, unsigned bits) {
    const unsigned char both =
        At<unsigned char>(self, 0x4d) & static_cast<unsigned char>(bits);
    return both == 0 ? 1u : 0u;
}

// 0x005DBC30, 28 bytes. The float times 65536.0 (0x00893348), still wide,
// truncated by _ftol 0x007C4B80 (operand on the register stack, hence
// naked), shifted right by eight (arithmetic) and stored as the 16-bit
// word at +0x0; the shifted word stays in eax. Thiscall, `ret 0x4`.
__attribute__((naked)) int NFS_THISCALL Pack_5dbc30(void* /*self*/,
                                                    float /*value*/) {
    __asm__ __volatile__(
        "flds 4(%esp)\n\t"
        "pushl %esi\n\t"
        "fmuls " NFS_FIXED_POINT16_SCALE_ASM "\n\t"
        "movl %ecx, %esi\n\t"
        "movl $" NFS_ASM_TRUNCATE_X87 ", %eax\n\t"  // 0x007C4B80
        "call *%eax\n\t"
        "sarl $8, %eax\n\t"
        "movw %ax, (%esi)\n\t"
        "popl %esi\n\t"
        "ret $4");
}

// 0x005DBC90, 12 bytes. The low byte of the word stored at 0x009B3829 (the
// byte attrib/valuetable.cpp calls kRunning). ecx is not read. Stdcall,
// `ret 0x4`.
void NFS_STDCALL SetRunning_5dbc90(unsigned value) {
    NFS_OBJ(bss_009B3829, .field_00) =
        static_cast<unsigned char>(value);
}

// 0x005DC8F0, 12 bytes. The low half of the word or-ed into the 16-bit
// flags at +0x0. Thiscall, `ret 0x4`.
void NFS_THISCALL SetFlags_5dc8f0(void* self, unsigned flags) {
    At<unsigned short>(self, 0x0) |= static_cast<unsigned short>(flags);
}

// 0x005DC900, 12 bytes. The low half of the word cleared from the 16-bit
// flags at +0x0. Thiscall, `ret 0x4`.
void NFS_THISCALL ClearFlags_5dc900(void* self, unsigned flags) {
    At<unsigned short>(self, 0x0) &= static_cast<unsigned short>(~flags);
}

// 0x005DC960, 15 bytes. The address of the 0x1C-byte entry `index` of the
// array held at +0x24. Thiscall, `ret 0x4`.
unsigned NFS_THISCALL Entry_5dc960(void* self, int index) {
    return static_cast<unsigned>(index) * 0x1cu + At<unsigned>(self, 0x24);
}

// 0x005DD580, 11 bytes. 0x10 when the byte +0x58 is set, 0 otherwise.
// Thiscall, `ret`.
unsigned NFS_THISCALL Mask_5dd580(void* self) {
    return At<unsigned char>(self, 0x58) != 0 ? 0x10u : 0u;
}

// 0x005DD590, 14 bytes. The address of the 20-byte entry `index` of the
// array that starts at +0x10. Thiscall, `ret 0x4`.
void* NFS_THISCALL Entry_5dd590(void* self, int index) {
    return static_cast<unsigned char*>(self) + index * 20 + 0x10;
}

// 0x005DDF20, 12 bytes. +0x8 zeroed, the byte +0x4 set to 1. Thiscall,
// `ret`.
void NFS_THISCALL Start_5ddf20(void* self) {
    At<unsigned>(self, 0x8) = 0;
    At<unsigned char>(self, 0x4) = 1;
}

// 0x005DDF30, 9 bytes. The byte +0x4 and the word +0x8 zeroed; eax is the
// zero used. Thiscall, `ret`.
unsigned NFS_THISCALL Stop_5ddf30(void* self) {
    At<unsigned char>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    return 0;
}

// 0x005DE210, 9 bytes. 1 when bit 0 of +0x8 is clear. Thiscall, `ret`.
unsigned NFS_THISCALL Clear0_5de210(void* self) {
    return ~At<unsigned>(self, 0x8) & 0x1u;
}

// 0x005DE220, 8 bytes. Bit 1 of +0x8 in al (the rest of eax is the shifted
// word in the original; a whole 0/1 here). Thiscall, `ret`.
unsigned NFS_THISCALL Bit1_5de220(void* self) {
    return (At<unsigned>(self, 0x8) >> 1) & 0x1u;
}

// 0x005DE460, 11 bytes. The byte +0x8 moves from 1 to 2; any other value
// stays. Thiscall, `ret`.
void NFS_THISCALL Advance_5de460(void* self) {
    if (At<unsigned char>(self, 0x8) == 1) {
        At<unsigned char>(self, 0x8) = 2;
    }
}

// 0x005DE560, 4 bytes. Bit 0 of the byte +0x0 set. Thiscall, `ret`.
void NFS_THISCALL Set0_5de560(void* self) {
    At<unsigned char>(self, 0x0) |= 0x1u;
}

// 0x005DE570, 4 bytes. Bit 1 of the byte +0x0 set. Thiscall, `ret`.
void NFS_THISCALL Set1_5de570(void* self) {
    At<unsigned char>(self, 0x0) |= 0x2u;
}

// 0x005E26D0, 5 bytes. Bit 0 of the byte +0x2 set. Thiscall, `ret`.
void NFS_THISCALL Set0_5e26d0(void* self) {
    At<unsigned char>(self, 0x2) |= 0x1u;
}

// 0x005E26E0, 5 bytes. Bit 0 of the byte +0x2 cleared. Thiscall, `ret`.
void NFS_THISCALL Clear0_5e26e0(void* self) {
    At<unsigned char>(self, 0x2) &= 0xfeu;
}

// 0x005E26F0, 5 bytes. Bit 1 of the byte +0x2 set. Thiscall, `ret`.
void NFS_THISCALL Set1_5e26f0(void* self) {
    At<unsigned char>(self, 0x2) |= 0x2u;
}

// 0x005E2700, 5 bytes. Bit 1 of the byte +0x2 cleared. Thiscall, `ret`.
void NFS_THISCALL Clear1_5e2700(void* self) {
    At<unsigned char>(self, 0x2) &= 0xfdu;
}

// 0x005E2750, 5 bytes. Bit 4 of the byte +0x2 set. Thiscall, `ret`.
void NFS_THISCALL Set4_5e2750(void* self) {
    At<unsigned char>(self, 0x2) |= 0x10u;
}

// 0x005E3540, 10 bytes. Bit 1 of the byte +0x0, as a whole word. Thiscall,
// `ret`.
unsigned NFS_THISCALL Bit1_5e3540(void* self) {
    return (static_cast<unsigned>(At<unsigned char>(self, 0x0)) >> 1) & 0x1u;
}

// 0x005EC420 (stl/treeinst.cpp, Find<Node24>): map find, thiscall,
// `ret 0x8` (result, key); answers result.
using Find5edc00Fn = void** NFS_THISCALL(void* map, void** result,
                                         unsigned* key);

// 0x005EDC00 (field +0x14) and 0x005EDC60 (field +0x18), 32 bytes each.
// GetValue_5edbc0 of race/gameplayhelpers5.cpp with the key given already
// hashed: found in the map at +0x98 (0x005EC420, no miss check -- the end
// node is read as well) and the float field of the node loaded. The key
// the map is handed is the argument's own stack slot. 0x005EDC00 is
// reached from 0x006F13F0, 0x005EDC60 from 0x005A2390
// (frontend/pursuitmilestones.cpp) and 0x005A29B0. Thiscall, `ret 0x4`.
template <unsigned Field>
float NFS_THISCALL GetValue_5edc00(void* self, unsigned key) {
    void* node;
    ::nfs::CodeAt<Find5edc00Fn>(0x005ec420u)(
        static_cast<unsigned char*>(self) + 0x98, &node, &key);
    return At<float>(node, Field);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005d8c20, nfs::race::ClearRing_5d8c20);
NFS_DIAGNOSTIC_CODE(0x005d8c20, nfs::race::ClearRing_5d8c20);
NFS_BIND_CODE(0x005d8c30, nfs::race::RingEmpty_5d8c30);
NFS_DIAGNOSTIC_CODE(0x005d8c30, nfs::race::RingEmpty_5d8c30);
NFS_BIND_CODE(0x005d8ca0, nfs::race::Value_5d8ca0);
NFS_DIAGNOSTIC_CODE(0x005d8ca0, nfs::race::Value_5d8ca0);
NFS_BIND_CODE(0x005d8cb0, nfs::race::RingSize_5d8cb0);
NFS_DIAGNOSTIC_CODE(0x005d8cb0, nfs::race::RingSize_5d8cb0);
NFS_BIND_CODE(0x005d8da0, nfs::race::FirstNode_5d8da0);
NFS_DIAGNOSTIC_CODE(0x005d8da0, nfs::race::FirstNode_5d8da0);
NFS_BIND_CODE(0x005da940, nfs::race::SetFlags_5da940);
NFS_DIAGNOSTIC_CODE(0x005da940, nfs::race::SetFlags_5da940);
NFS_BIND_CODE(0x005daa50, nfs::race::Shift_5daa50);
NFS_DIAGNOSTIC_CODE(0x005daa50, nfs::race::Shift_5daa50);
NFS_BIND_CODE(0x005daa60, nfs::race::Shift_5daa60);
NFS_DIAGNOSTIC_CODE(0x005daa60, nfs::race::Shift_5daa60);
NFS_BIND_CODE(0x005dab70, nfs::race::Reset_5dab70);
NFS_DIAGNOSTIC_CODE(0x005dab70, nfs::race::Reset_5dab70);
NFS_BIND_CODE(0x005dace0, nfs::race::Entry_5dace0);
NFS_DIAGNOSTIC_CODE(0x005dace0, nfs::race::Entry_5dace0);
NFS_BIND_CODE(0x005db840, nfs::race::SetBits_5db840);
NFS_DIAGNOSTIC_CODE(0x005db840, nfs::race::SetBits_5db840);
NFS_BIND_CODE(0x005db880, nfs::race::NoneSet_5db880);
NFS_DIAGNOSTIC_CODE(0x005db880, nfs::race::NoneSet_5db880);
NFS_BIND_CODE(0x005dbc30, nfs::race::Pack_5dbc30);
NFS_DIAGNOSTIC_CODE(0x005dbc30, nfs::race::Pack_5dbc30);
NFS_BIND_CODE(0x005dbc90, nfs::race::SetRunning_5dbc90);
NFS_DIAGNOSTIC_CODE(0x005dbc90, nfs::race::SetRunning_5dbc90);
NFS_BIND_CODE(0x005dc8f0, nfs::race::SetFlags_5dc8f0);
NFS_DIAGNOSTIC_CODE(0x005dc8f0, nfs::race::SetFlags_5dc8f0);
NFS_BIND_CODE(0x005dc900, nfs::race::ClearFlags_5dc900);
NFS_DIAGNOSTIC_CODE(0x005dc900, nfs::race::ClearFlags_5dc900);
NFS_BIND_CODE(0x005dc960, nfs::race::Entry_5dc960);
NFS_DIAGNOSTIC_CODE(0x005dc960, nfs::race::Entry_5dc960);
NFS_BIND_CODE(0x005dd580, nfs::race::Mask_5dd580);
NFS_DIAGNOSTIC_CODE(0x005dd580, nfs::race::Mask_5dd580);
NFS_BIND_CODE(0x005dd590, nfs::race::Entry_5dd590);
NFS_DIAGNOSTIC_CODE(0x005dd590, nfs::race::Entry_5dd590);
NFS_BIND_CODE(0x005ddf20, nfs::race::Start_5ddf20);
NFS_DIAGNOSTIC_CODE(0x005ddf20, nfs::race::Start_5ddf20);
NFS_BIND_CODE(0x005ddf30, nfs::race::Stop_5ddf30);
NFS_DIAGNOSTIC_CODE(0x005ddf30, nfs::race::Stop_5ddf30);
NFS_BIND_CODE(0x005de210, nfs::race::Clear0_5de210);
NFS_DIAGNOSTIC_CODE(0x005de210, nfs::race::Clear0_5de210);
NFS_BIND_CODE(0x005de220, nfs::race::Bit1_5de220);
NFS_DIAGNOSTIC_CODE(0x005de220, nfs::race::Bit1_5de220);
NFS_BIND_CODE(0x005de460, nfs::race::Advance_5de460);
NFS_DIAGNOSTIC_CODE(0x005de460, nfs::race::Advance_5de460);
NFS_BIND_CODE(0x005de560, nfs::race::Set0_5de560);
NFS_DIAGNOSTIC_CODE(0x005de560, nfs::race::Set0_5de560);
NFS_BIND_CODE(0x005de570, nfs::race::Set1_5de570);
NFS_DIAGNOSTIC_CODE(0x005de570, nfs::race::Set1_5de570);
NFS_BIND_CODE(0x005e26d0, nfs::race::Set0_5e26d0);
NFS_DIAGNOSTIC_CODE(0x005e26d0, nfs::race::Set0_5e26d0);
NFS_BIND_CODE(0x005e26e0, nfs::race::Clear0_5e26e0);
NFS_DIAGNOSTIC_CODE(0x005e26e0, nfs::race::Clear0_5e26e0);
NFS_BIND_CODE(0x005e26f0, nfs::race::Set1_5e26f0);
NFS_DIAGNOSTIC_CODE(0x005e26f0, nfs::race::Set1_5e26f0);
NFS_BIND_CODE(0x005e2700, nfs::race::Clear1_5e2700);
NFS_DIAGNOSTIC_CODE(0x005e2700, nfs::race::Clear1_5e2700);
NFS_BIND_CODE(0x005e2750, nfs::race::Set4_5e2750);
NFS_DIAGNOSTIC_CODE(0x005e2750, nfs::race::Set4_5e2750);
NFS_BIND_CODE(0x005e3540, nfs::race::Bit1_5e3540);
NFS_DIAGNOSTIC_CODE(0x005e3540, nfs::race::Bit1_5e3540);
NFS_BIND_CODE(0x005edc00, nfs::race::GetValue_5edc00<0x14u>);
NFS_DIAGNOSTIC_CODE(0x005edc00, nfs::race::GetValue_5edc00<0x14u>);
NFS_BIND_CODE(0x005edc60, nfs::race::GetValue_5edc00<0x18u>);
NFS_DIAGNOSTIC_CODE(0x005edc60, nfs::race::GetValue_5edc00<0x18u>);
