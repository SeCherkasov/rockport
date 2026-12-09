#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/legacy/class_008a332c.h"
#include "game/attrib/legacy/locateinpages.h"
#include "game/attrib/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory



// zFoundation.obj: the small accessors of one record type, next to
// attrib/foundationhelpers.cpp. Its siblings in the unit (0x005C77D0,
// 0x005C7840, 0x005C7860, 0x005C79A0 and on) are reached from
// attrib/container.cpp, attrib/foundationhelpers.cpp and
// attrib/referencestep.cpp; none of the bodies below is referenced from
// anywhere in the image, and neither is the vtable 0x008A332C its
// constructor stores.
//
// What the bodies agree on: +0x0 is a word whose low half is a key when
// bit 0 of the flags is set; +0x4 holds the flags (bit 0 keyed, bit 1
// +0xC is an offset from the record, bit 2 +0xC is a block of the general
// heap -- see 0x005C7BD0) with counts above them; +0xC is the pointer or
// offset.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005C7540, 10 bytes. Bits 3..7 of the flag word. Thiscall, `ret`.
unsigned NFS_THISCALL Bits_5c7540(void* self) {
    return (At<unsigned>(self, 0x4) >> 3) & 0x1fu;
}

// 0x005C7580, 16 bytes. The offset flag (bit 1 of +0x4) set and the word
// stored at +0xC; answers this. Thiscall, `ret 0x4`.
void* NFS_THISCALL SetOffset_5c7580(void* self, unsigned offset) {
    At<unsigned>(self, 0x4) |= 0x2u;
    At<unsigned>(self, 0xc) = offset;
    return self;
}

// 0x005C7590, 17 bytes. Constructor: vtable 0x008A332C, the bytes +0x4 and
// +0x5 cleared; answers this. Thiscall, `ret`.
void* NFS_THISCALL Construct_5c7590(void* self) {
    auto* const obj = static_cast<Class_008A332C*>(self);
    obj->field_0 = NFS_AT(rdata_008A3320, __builtin_offsetof(::nfs::copy::Rdata_008A3320, field_0C));
    obj->field_4 = 0;
    obj->field_5 = 0;
    return self;
}

// 0x005C75C0, 5 bytes. Answers 1 in al; two stack words, never read, and
// ecx is not touched. Stdcall, `ret 0x8`.
unsigned char NFS_STDCALL Yes_5c75c0(unsigned, unsigned) {
    return 1;
}

// 0x005C75E0, 8 bytes. The byte +0x4 answered and cleared. Thiscall, `ret`.
unsigned char NFS_THISCALL Take_5c75e0(void* self) {
    const unsigned char value = At<unsigned char>(self, 0x4);
    At<unsigned char>(self, 0x4) = 0;
    return value;
}

// 0x005C75F0, 8 bytes. The byte +0x5 answered and cleared. Thiscall, `ret`.
unsigned char NFS_THISCALL Take_5c75f0(void* self) {
    const unsigned char value = At<unsigned char>(self, 0x5);
    At<unsigned char>(self, 0x5) = 0;
    return value;
}

// 0x005C7640, 21 bytes. The low half of `word` replaced by `low` unless
// `low` is -1 (then `word` as it is). Cdecl, `ret`.
unsigned Merge_5c7640(unsigned word, unsigned low) {
    if (low == 0xffffffffu) {
        return word;
    }
    return (word & 0xffff0000u) | low;
}

// 0x005C7670, 15 bytes. Bits 5 and 13 forced on, bits 0..4, 6..12 and 14,
// 15 off, the high half kept. Cdecl, `ret`.
unsigned Mark_5c7670(unsigned word) {
    return (word & 0xffff2020u) | 0x2020u;
}

// 0x005C7690, 12 bytes. 1 when bit 2 of the flags is clear. Thiscall,
// `ret`.
unsigned NFS_THISCALL NotOwned_5c7690(void* self) {
    return ~(At<unsigned>(self, 0x4) >> 2) & 0x1u;
}

// 0x005C76D0, 18 bytes. The low half of +0x0 when bit 0 of the flags is
// set, -1 otherwise. Thiscall, `ret`.
int NFS_THISCALL Key_5c76d0(void* self) {
    if ((At<unsigned char>(self, 0x4) & 0x1u) == 0) {
        return -1;
    }
    return static_cast<int>(At<unsigned>(self, 0x0) & 0xffffu);
}

// 0x005C76F0, 7 bytes. The flag word shifted down by eight. Thiscall,
// `ret`.
unsigned NFS_THISCALL Count_5c76f0(void* self) {
    return At<unsigned>(self, 0x4) >> 8;
}

// 0x005C7710, 12 bytes. +0xC, plus this when the offset flag (bit 1) is
// set. Thiscall, `ret`.
unsigned NFS_THISCALL Data_5c7710(void* self) {
    unsigned data = At<unsigned>(self, 0xc);
    if ((At<unsigned char>(self, 0x4) & 0x2u) != 0) {
        data += reinterpret_cast<unsigned>(self);
    }
    return data;
}

// 0x005C7730, 12 bytes. A second copy of NotOwned_5c7690. Thiscall, `ret`.
unsigned NFS_THISCALL NotOwned_5c7730(void* self) {
    return ~(At<unsigned>(self, 0x4) >> 2) & 0x1u;
}

// 0x005C7750, 19 bytes. +0x0, put through Mark_5c7670's mask when bit 0 of
// the flags is set. Thiscall, `ret`.
unsigned NFS_THISCALL MarkedWord_5c7750(void* self) {
    unsigned word = At<unsigned>(self, 0x0);
    if ((At<unsigned char>(self, 0x4) & 0x1u) != 0) {
        word = (word & 0xffff2020u) | 0x2020u;
    }
    return word;
}

// 0x005C7770, 18 bytes. A second copy of Key_5c76d0. Thiscall, `ret`.
int NFS_THISCALL Key_5c7770(void* self) {
    if ((At<unsigned char>(self, 0x4) & 0x1u) == 0) {
        return -1;
    }
    return static_cast<int>(At<unsigned>(self, 0x0) & 0xffffu);
}

// 0x005C7790, 7 bytes. The flag word shifted down by five. Thiscall,
// `ret`.
unsigned NFS_THISCALL Count_5c7790(void* self) {
    return At<unsigned>(self, 0x4) >> 5;
}

// 0x004655F0 (memory/heap.cpp, HeapFree): cdecl, one word, `ret`.
using Free5c7bd0Fn = void(void* block);

// 0x005C7BD0, 21 bytes. When bit 2 of the flags is set and +0xC is not
// null, +0xC goes back to the general heap (0x004655F0). The field is not
// cleared. Thiscall, `ret`.
void NFS_THISCALL Release_5c7bd0(void* self) {
    if ((At<unsigned char>(self, 0x4) & 0x4u) == 0) {
        return;
    }
    void* const block = At<void*>(self, 0xc);
    if (block != nullptr) {
        ::nfs::Named<Free5c7bd0Fn>(&::nfs::memory::HeapFree)(block);
    }
}

// 0x005C7BF0, 19 bytes. This when bit 2 of the flags is set, null
// otherwise (`neg al; sbb eax,eax; not eax; and eax,ecx`). Thiscall, `ret`.
void* NFS_THISCALL IfOwned_5c7bf0(void* self) {
    if (((At<unsigned>(self, 0x4) >> 2) & 0x1u) == 0) {
        return nullptr;
    }
    return self;
}

// 0x005C7DD0, 19 bytes. A second copy of IfOwned_5c7bf0. Thiscall, `ret`.
void* NFS_THISCALL IfOwned_5c7dd0(void* self) {
    if (((At<unsigned>(self, 0x4) >> 2) & 0x1u) == 0) {
        return nullptr;
    }
    return self;
}

// 0x005C7D70, 29 bytes. The offset at +0xC turned into an address by
// 0x005C77D0 on `pages` (ecx), with this and the offset twice; the answer
// replaces +0xC, the offset flag (bit 1) is cleared, and the answer stays
// in eax. Thiscall, `ret 0x4`.
unsigned NFS_THISCALL Resolve_5c7d70(void* self, void* pages) {
    const unsigned offset = At<unsigned>(self, 0xc);
    const unsigned address = reinterpret_cast<unsigned>(
        LocateInPages(pages, reinterpret_cast<unsigned>(self), offset, offset));
    At<unsigned>(self, 0xc) = address;
    At<unsigned>(self, 0x4) &= 0xfffffffdu;
    return address;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005c7540, nfs::attrib::Bits_5c7540);
NFS_DIAGNOSTIC_CODE(0x005c7540, nfs::attrib::Bits_5c7540);
NFS_BIND_CODE(0x005c7580, nfs::attrib::SetOffset_5c7580);
NFS_DIAGNOSTIC_CODE(0x005c7580, nfs::attrib::SetOffset_5c7580);
NFS_BIND_CODE(0x005c7590, nfs::attrib::Construct_5c7590);
NFS_DIAGNOSTIC_CODE(0x005c7590, nfs::attrib::Construct_5c7590);
NFS_BIND_CODE(0x005c75c0, nfs::attrib::Yes_5c75c0);
NFS_DIAGNOSTIC_CODE(0x005c75c0, nfs::attrib::Yes_5c75c0);
NFS_BIND_CODE(0x005c75e0, nfs::attrib::Take_5c75e0);
NFS_DIAGNOSTIC_CODE(0x005c75e0, nfs::attrib::Take_5c75e0);
NFS_BIND_CODE(0x005c75f0, nfs::attrib::Take_5c75f0);
NFS_DIAGNOSTIC_CODE(0x005c75f0, nfs::attrib::Take_5c75f0);
NFS_BIND_CODE(0x005c7640, nfs::attrib::Merge_5c7640);
NFS_DIAGNOSTIC_CODE(0x005c7640, nfs::attrib::Merge_5c7640);
NFS_BIND_CODE(0x005c7670, nfs::attrib::Mark_5c7670);
NFS_DIAGNOSTIC_CODE(0x005c7670, nfs::attrib::Mark_5c7670);
NFS_BIND_CODE(0x005c7690, nfs::attrib::NotOwned_5c7690);
NFS_DIAGNOSTIC_CODE(0x005c7690, nfs::attrib::NotOwned_5c7690);
NFS_BIND_CODE(0x005c76d0, nfs::attrib::Key_5c76d0);
NFS_DIAGNOSTIC_CODE(0x005c76d0, nfs::attrib::Key_5c76d0);
NFS_BIND_CODE(0x005c76f0, nfs::attrib::Count_5c76f0);
NFS_DIAGNOSTIC_CODE(0x005c76f0, nfs::attrib::Count_5c76f0);
NFS_BIND_CODE(0x005c7710, nfs::attrib::Data_5c7710);
NFS_DIAGNOSTIC_CODE(0x005c7710, nfs::attrib::Data_5c7710);
NFS_BIND_CODE(0x005c7730, nfs::attrib::NotOwned_5c7730);
NFS_DIAGNOSTIC_CODE(0x005c7730, nfs::attrib::NotOwned_5c7730);
NFS_BIND_CODE(0x005c7750, nfs::attrib::MarkedWord_5c7750);
NFS_DIAGNOSTIC_CODE(0x005c7750, nfs::attrib::MarkedWord_5c7750);
NFS_BIND_CODE(0x005c7770, nfs::attrib::Key_5c7770);
NFS_DIAGNOSTIC_CODE(0x005c7770, nfs::attrib::Key_5c7770);
NFS_BIND_CODE(0x005c7790, nfs::attrib::Count_5c7790);
NFS_DIAGNOSTIC_CODE(0x005c7790, nfs::attrib::Count_5c7790);
NFS_BIND_CODE(0x005c7bd0, nfs::attrib::Release_5c7bd0);
NFS_DIAGNOSTIC_CODE(0x005c7bd0, nfs::attrib::Release_5c7bd0);
NFS_BIND_CODE(0x005c7bf0, nfs::attrib::IfOwned_5c7bf0);
NFS_DIAGNOSTIC_CODE(0x005c7bf0, nfs::attrib::IfOwned_5c7bf0);
NFS_BIND_CODE(0x005c7dd0, nfs::attrib::IfOwned_5c7dd0);
NFS_DIAGNOSTIC_CODE(0x005c7dd0, nfs::attrib::IfOwned_5c7dd0);
NFS_BIND_CODE(0x005c7d70, nfs::attrib::Resolve_5c7d70);
NFS_DIAGNOSTIC_CODE(0x005c7d70, nfs::attrib::Resolve_5c7d70);
