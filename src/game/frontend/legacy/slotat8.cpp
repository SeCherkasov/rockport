#include "game/frontend/types/fe_color_channels.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/online/lobbygamesessions.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {

namespace detail {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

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

}  // namespace detail

// 0x0078BBE0. A field that holds -1 when it is empty; the original masks the
// address with a sete/dec pair instead of branching, which answers null for
// the empty case and the address of the field otherwise.
void* NFS_THISCALL SlotAt8_78bbe0(void* self) {
    if (detail::At<unsigned>(self, 8) == 0xffffffffu) {
        return nullptr;
    }
    return detail::Bytes(self, 8);
}

// 0x0078BCC0. The same shape at +0x1C.
void* NFS_THISCALL SlotAt1c_78bcc0(void* self) {
    auto* const lobbyGameSessions = static_cast<::nfs::frontend::LobbyGameSessions*>(self);
    if (lobbyGameSessions->field_1c == 0xffffffffu) {
        return nullptr;
    }
    return detail::Bytes(self, 0x1c);
}

// 0x0056ECF0. Twenty-byte records inside the object itself, two hundred of
// them. The bound is signed and only guards the top, so a negative index
// walks backwards in the original as well.
void* NFS_THISCALL RecordAt_56ecf0(void* self, int index) {
    return static_cast<FEPlayerCarDB*>(self)->RecordByIndex(index);
}

// 0x0056E320. Bit 6 of the word at +0x12C of the global at 0x0091CF90 picks
// one of two members. The sibling at 0x0056E340 picks +0xC0/+0x84 the same
// way; this one picks +0xAC/+0x70.
void* NFS_THISCALL MemberFor_56e320(void* self) {
    const void* const holder = detail::Global<const void*>(NFS_AT_INT(bss_0091CF90));
    const unsigned word = detail::At<unsigned>(holder, 0x12c);
    return detail::Bytes(self, ((word >> 6) & 1u) != 0u ? 0xacu : 0x70u);
}

// 0x005B2D50. Split a word into its four bytes, one per slot, big end first:
// +0xC takes bits 24..31, +0x8 bits 16..23, +0x4 bits 8..15, +0x0 the low
// byte. Only the top slot keeps the shift unmasked -- a logical shift right
// by 24 leaves nothing above it anyway.
void* NFS_THISCALL SplitBytes_5b2d50(void* self, unsigned value) {
    return static_cast<FEColorChannels*>(self)->AssignPacked(value);
}

// 0x00588100. A constructor: the vtable at 0x0089C234, the argument at +0xC,
// a zero at +0x10.
void* NFS_THISCALL Construct_588100(void* self, unsigned argument) {
    detail::At<unsigned>(self, 0) = NFS_AT(rdata_0089B890, 0x9a4);
    detail::At<unsigned>(self, 0xc) = argument;
    detail::At<unsigned>(self, 0x10) = 0u;
    return self;
}
// ------------------------------------------------------ bit and string ----

// 0x00572FF0. The lowest set bit of the low nibble as an index; a mask with
// none of the four answers -1. The original spells the last case with
// neg/sbb/and/dec, which is the same three-or-minus-one.
int IndexOfBit_572ff0(unsigned mask) {
    if ((mask & 1u) != 0u) {
        return 0;
    }
    if ((mask & 2u) != 0u) {
        return 1;
    }
    if ((mask & 4u) != 0u) {
        return 2;
    }
    return (mask & 8u) != 0u ? 3 : -1;
}

// 0x00573020. The inverse: an index below four becomes its bit, and anything
// else answers zero. Index three goes through a setne/dec/and pair in the
// original for the same eight.
unsigned BitOfIndex_573020(unsigned index) {
    if (index == 0u) {
        return 1u;
    }
    if (index == 1u) {
        return 2u;
    }
    if (index == 2u) {
        return 4u;
    }
    return index == 3u ? 8u : 0u;
}

// 0x0056E090. Eleven constants behind a jump table at 0x0056E0D4; indices
// 6, 7 and 8 fall on the bare ret and answer zero, and so does anything
// above ten. Nine and ten repeat five and four. Ends on ret 4: stdcall.
unsigned NFS_STDCALL TokenFor_56e090(unsigned index) {
    switch (index) {
        case 0u: return 0x2521e5ebu;
        case 1u: return 0xe9638d3eu;
        case 2u: return 0xaaab31e9u;
        case 3u: return 0x3a015595u;
        case 4u: return 0x1a091045u;
        case 5u: return 0x66c9a7b6u;
        case 9u: return 0x66c9a7b6u;
        case 10u: return 0x1a091045u;
        default: return 0u;
    }
}

// 0x005B37C0. Copy a NUL-terminated string of sixteen-bit units. A null
// destination does nothing at all; a null source, or an empty one, writes
// the terminator and stops.
void WideCopy_5b37c0(unsigned short* destination, const unsigned short* source) {
    if (destination == nullptr) {
        return;
    }
    if (source != nullptr) {
        while (*source != 0u) {
            *destination = *source;
            ++source;
            ++destination;
        }
    }
    *destination = 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0078bbe0, nfs::frontend::SlotAt8_78bbe0);
NFS_DIAGNOSTIC_CODE(0x0078bbe0, nfs::frontend::SlotAt8_78bbe0);
NFS_BIND_CODE(0x0078bcc0, nfs::frontend::SlotAt1c_78bcc0);
NFS_DIAGNOSTIC_CODE(0x0078bcc0, nfs::frontend::SlotAt1c_78bcc0);
NFS_BIND_CODE(0x0056ecf0, nfs::frontend::RecordAt_56ecf0);
NFS_DIAGNOSTIC_CODE(0x0056ecf0, nfs::frontend::RecordAt_56ecf0);
NFS_BIND_CODE(0x0056e320, nfs::frontend::MemberFor_56e320);
NFS_DIAGNOSTIC_CODE(0x0056e320, nfs::frontend::MemberFor_56e320);
NFS_BIND_CODE(0x005b2d50, nfs::frontend::SplitBytes_5b2d50);
NFS_DIAGNOSTIC_CODE(0x005b2d50, nfs::frontend::SplitBytes_5b2d50);
NFS_BIND_CODE(0x00588100, nfs::frontend::Construct_588100);
NFS_DIAGNOSTIC_CODE(0x00588100, nfs::frontend::Construct_588100);
NFS_BIND_CODE(0x00572ff0, nfs::frontend::IndexOfBit_572ff0);
NFS_DIAGNOSTIC_CODE(0x00572ff0, nfs::frontend::IndexOfBit_572ff0);
NFS_BIND_CODE(0x00573020, nfs::frontend::BitOfIndex_573020);
NFS_DIAGNOSTIC_CODE(0x00573020, nfs::frontend::BitOfIndex_573020);
NFS_BIND_CODE(0x0056e090, nfs::frontend::TokenFor_56e090);
NFS_DIAGNOSTIC_CODE(0x0056e090, nfs::frontend::TokenFor_56e090);
NFS_BIND_CODE(0x005b37c0, nfs::frontend::WideCopy_5b37c0);
NFS_DIAGNOSTIC_CODE(0x005b37c0, nfs::frontend::WideCopy_5b37c0);
