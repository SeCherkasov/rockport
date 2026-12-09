#include "game/frontend/map/world_icon_latch.h"
#include "core/hook.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/original.h"
#include "game/frontend/legacy/iconpanel.h"
#include "game/frontend/legacy/class_008b8054.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Destroy_7f7f1e(void* self);
}  // namespace nfs::frontend



// The small members of the option rows and of the records they read: the
// leaves of the same subsystem `frontend/options.cpp` covers, none of them
// longer than a hundred bytes. Every one of them is named by its address --
// the game keeps no string for any of these fields, and a guessed name would
// be worse than none.
//
// The two records the announcers use come back here: the one reached through
// 0x0091CF90 and its field +0x10, and the one through 0x0091CA68. 0x0050EEC0
// hands out the same string at +0x3C that 0x005210B0 shows.

namespace nfs::str {
// string/format.cpp: the hash of a formatted string.
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str

namespace nfs::net {
// net/telemetry.cpp
void* OnceObject_794790();
}  // namespace nfs::net

namespace nfs::audio {
// audio/csisdevice.cpp
void* Snapshot_835b70(void* self, void* out);
}  // namespace nfs::audio

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

using KeyFn = void NFS_THISCALL(void*, unsigned);
using RowFn = unsigned NFS_THISCALL(void*);
using MemberFn = unsigned NFS_THISCALL(void*, void*);
using SliderSetupFn = unsigned NFS_THISCALL(void*, float, float, float, float,
                                            float);
using FreeFn = void(void*);

}  // namespace

// Fields that answer "this one is not the empty mark". Two spellings of the
// mark, minus one in a word and 0xFF in a byte.
bool NFS_THISCALL NotMinusOne_50e000(void* self) {
    return At<int>(self, 0x0) != -1;
}
bool NFS_THISCALL NotAllOnes_50e010(void* self) {
    return At<unsigned char>(self, 0x10) != 0xffu;
}
bool NFS_THISCALL NotAllOnes_50e2e0(void* self) {
    return At<unsigned char>(self, 0x0) != 0xffu;
}

// Plain reads and writes. The two that hand back a byte hand back only a byte:
// the original leaves whatever it had in the rest of eax, so the type has to
// promise no more than `al`.
void NFS_THISCALL StoreAt_50e020(void* self, unsigned value, unsigned index) {
    At<unsigned>(self, 0x10 + index * 4u) = value;
}
void* NFS_THISCALL ElementAt_50e040(void* self, unsigned short index) {
    return static_cast<unsigned char*>(self) + index * 0x38u + 0xa2c;
}
void* NFS_THISCALL ElementAt_50e460(void* self, unsigned index) {
    return static_cast<unsigned char*>(At<void*>(self, 0x10)) + index * 20u +
           0x80;
}
unsigned char NFS_THISCALL ByteAt_50e420(void* self, unsigned offset) {
    return At<unsigned char>(self, offset + 0xc);
}
unsigned char NFS_THISCALL ByteAt_50e580(void* self) {
    return At<unsigned char>(At<void*>(self, 0x10), 0x38);
}
bool NFS_THISCALL AboveFifteen_50e480(void* self) {
    return At<unsigned char>(At<void*>(self, 0x10), 0xb0) > 0xfu;
}

// Single bits. The `and al` of the original touches nothing above the low
// byte, so these promise a byte too.
unsigned char NFS_THISCALL Bit1_50e2c0(void* self) {
    return static_cast<unsigned char>((At<unsigned char>(self, 0x1) >> 1) & 1u);
}
unsigned char NFS_THISCALL Bit2_50e2d0(void* self) {
    return static_cast<unsigned char>((At<unsigned char>(self, 0x1) >> 2) & 1u);
}
unsigned char NFS_THISCALL Bit1_50e510(void* self) {
    return static_cast<unsigned char>((At<unsigned>(self, 0x12c) >> 1) & 1u);
}

// These two clear the whole of eax first, so the whole of eax is the answer.
unsigned NFS_THISCALL NotBit0_51f210(void* self) {
    return ~static_cast<unsigned>(At<unsigned short>(self, 0x0)) & 1u;
}
unsigned NFS_THISCALL Bit2_51f220(void* self) {
    return (static_cast<unsigned>(At<unsigned char>(self, 0x0)) >> 2) & 1u;
}

// Bits set and cleared in place.
void NFS_THISCALL OrByte_50e220(void* self, unsigned char bits) {
    At<unsigned char>(self, 0x1) |= bits;
}
void NFS_THISCALL OrWord_50e970(void* self, unsigned short bits) {
    At<unsigned short>(self, 0x2) |= bits;
}
void NFS_THISCALL ClearWord_50e980(void* self, unsigned bits) {
    At<unsigned short>(self, 0x2) &= static_cast<unsigned short>(~bits);
}
void NFS_THISCALL SetTop_51ab70(void* self) {
    At<unsigned char>(self, 0x2) |= 0x80u;
}
void NFS_THISCALL ClearTop_51ab80(void* self) {
    At<unsigned char>(self, 0x2) &= 0x7fu;
}
void NFS_THISCALL OrHigh_50eaf0(void* self, unsigned bits) {
    At<unsigned>(self, 0x0) |= bits & 0x0f000000u;
}
void NFS_THISCALL OrLow_50eb10(void* self, unsigned bits) {
    At<unsigned>(self, 0x0) |= bits & 0xfu;
}
void NFS_THISCALL ClearLow_50eb60(void* self) {
    At<unsigned>(self, 0x0) &= 0xfffffff0u;
}

// A nibble moved out of the word at +0 into a field of its own.
void NFS_THISCALL SaveHigh_50eb40(void* self) {
    const unsigned word = At<unsigned>(self, 0x0);
    At<unsigned>(self, 0x20) = word & 0x0f000000u;
    At<unsigned>(self, 0x0) = word & 0xf0ffffffu;
}
void NFS_THISCALL SaveNibble_50eb70(void* self) {
    const unsigned word = At<unsigned>(self, 0x0);
    At<unsigned>(self, 0x1c) = word & 0xf0u;
    At<unsigned>(self, 0x0) = word & 0xffffff0fu;
}

// The fills. Written out word by word rather than as a loop: at -O3 any loop
// of this shape becomes a call into memset, and the original makes
// no call there. The order is the order the originals write in.
void NFS_THISCALL ClearSeven_50e0b0(void* self) {
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x0) = 0u;
}
void NFS_THISCALL ClearFour_50ebe0(void* self) {
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0xc) = 0u;
}
void NFS_THISCALL Clear_50ea80(void* self) {
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x28) = 0u;
    At<unsigned char>(self, 0x30) = 0u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x20) = 0u;
}

// The same fill, but the object first lets go of whatever it holds: the
// function at +0x10 is called with the value at +0x14, and the word at +0x18
// keeps the argument instead of a zero.
void NFS_THISCALL CallThenClear_50eb90(void* self, void* keep) {
    FreeFn* const release = reinterpret_cast<FreeFn*>(At<void*>(self, 0x10));
    if (release != nullptr) {
        release(At<void*>(self, 0x14));
    }
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x28) = 0u;
    At<unsigned char>(self, 0x30) = 0u;
    At<unsigned>(self, 0x1c) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<void*>(self, 0x18) = keep;
}

// Two rows that put themselves back to where they started. The second only
// does so when the byte at +0x129 is set, and either way it hands on to slot
// 16 of the object it carries at +0x2C.
void NFS_THISCALL Reset_50e7b0(void* self) {
    At<unsigned char>(self, 0xf0) = 0u;
    At<unsigned char>(self, 0xed) = 1u;
    At<unsigned char>(self, 0xee) = 0u;
    At<unsigned>(self, 0xe4) = 0u;
}
unsigned NFS_THISCALL ResetThenForward_50e7f0(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_008B8054*>(self);
    if (obj->field_129 != 0u) {
        obj->field_11c = 0u;
        obj->field_119 = 1u;
        obj->field_11a = 0u;
        obj->field_110 = 0u;
    }
    void* const owned = static_cast<unsigned char*>(self) + 0x2c;
    return reinterpret_cast<RowFn*>(VtableOf(owned)[16])(owned);
}

void NFS_THISCALL Store_50e9a0(void* self, unsigned value) {
    At<unsigned char>(self, 0x111) = 1u;
    At<unsigned>(self, 0x114) = value;
}

// 0x0050EA10: the empty mark leaves the object alone, index four clears eight
// bytes at +2 at once, and anything else clears the one byte it names. The two
// words at +2 are not aligned, and the original does not care either.
// Names built out of a number. Three formats, one record, and the byte at +0
// of the row is the number.
unsigned NFS_THISCALL HashName_50e260(void* self) {
    return ::nfs::str::HashFormatted(reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B0D0)),
                                     At<unsigned char>(self, 0x0));
}
unsigned NFS_THISCALL HashName_50e280(void* self) {
    return ::nfs::str::HashFormatted(reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B0E0)),
                                     At<unsigned char>(self, 0x0));
}
unsigned NFS_THISCALL HashName_50e2a0(void* self) {
    return ::nfs::str::HashFormatted(reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B0F4)),
                                     At<unsigned char>(self, 0x0));
}

// A row that takes a key and says it took it: the mark at +0x2A goes up, slot
// 14 is told which key it was, and the answer is always one. The table is read
// before the mark is set, as the original reads it.
unsigned char NFS_THISCALL TakeKey_50e640(void* self, unsigned key) {
    void** const table = VtableOf(self);
    At<unsigned char>(self, 0x2a) = 1u;
    reinterpret_cast<KeyFn*>(table[14])(self, key);
    return 1u;
}

// The slider a row carries at +0x5C: slot 9 redraws it, slot 4 sets it up out
// of four numbers and the width of the row.
unsigned NFS_THISCALL RedrawSlider_50e6b0(void* self) {
    void* const slider = static_cast<unsigned char*>(self) + 0x5c;
    return reinterpret_cast<RowFn*>(VtableOf(slider)[9])(slider);
}
unsigned NFS_THISCALL SetUpSlider_50e660(void* self, float lowest, float step,
                                         float second, float value) {
    void* const slider = static_cast<unsigned char*>(self) + 0x5c;
    return reinterpret_cast<SliderSetupFn*>(VtableOf(slider)[4])(
        slider, lowest, step, second, value, 160.0f);
}

// 0x0050E780: the object at +0xC answers for the row, and there is nothing to
// answer when it is not there.
unsigned NFS_THISCALL ForwardMember_50e780(void* self) {
    auto* const panel = static_cast<IconPanel*>(self);
    void* const member = panel->field_c;
    if (member == nullptr) {
        return 0u;
    }
    return reinterpret_cast<MemberFn*>(VtableOf(self)[9])(self, member);
}

// 0x0050EE00: all four bytes have to be there.
unsigned char NFS_THISCALL AllFour_50ee00(void* self) {
    return At<unsigned char>(self, 0x0) != 0u &&
                   At<unsigned char>(self, 0x40) != 0u &&
                   At<unsigned char>(self, 0x60) != 0u &&
                   At<unsigned char>(self, 0x80) != 0u
               ? 1u
               : 0u;
}

// The three that take nothing and read a global.
unsigned Word_50ed90() {
    return At<unsigned short>(NFS_OBJ(bss_0091CB20, .field_00), 0x4a);
}
void* Field_50eec0() {
    return static_cast<unsigned char*>(NFS_OBJ(bss_0091CA68)) + 0x3c;
}
unsigned MinusOne_5102d0() { return 0xffffffffu; }

unsigned NFS_THISCALL Zero_514be0(void*, unsigned, unsigned) { return 0u; }

// 0x0050EDE0: the object the telemetry keeps once is asked for the word it
// holds, and that word is what the snapshot is taken of.
void* Snapshot_50ede0(void* out) {
    void* const object = ::nfs::net::OnceObject_794790();
    return ::nfs::audio::Snapshot_835b70(*static_cast<void**>(object), out);
}


// 0x0051DD80: the member at +0x0C moved past its two-word header, and twelve
// when there is no member. The original clears eax before loading the twelve
// and the clearing is dead.
unsigned NFS_THISCALL MemberOffset_51dd80(void* self) {
    const unsigned member = At<unsigned>(self, 0xc);
    return member != 0u ? member + 8u : 0xcu;
}

// 0x00515FC0 and 0x00515F90: this object carries function pointers of its own
// at +0x04 and +0x08 rather than a vtable, and both of these forward to one of
// them unchanged. Both pointers are cdecl -- the original takes the arguments
// back off the stack itself.
unsigned NFS_THISCALL Forward_515fc0(void* self, void* argument) {
    using Fn = unsigned(void*);
    return reinterpret_cast<Fn*>(At<void*>(self, 0x8))(argument);
}

unsigned NFS_THISCALL Forward_515f90(void* self, unsigned a, unsigned b,
                                     unsigned c, unsigned d, unsigned e) {
    using Fn = unsigned(unsigned, unsigned, unsigned, unsigned, unsigned);
    return reinterpret_cast<Fn*>(At<void*>(self, 0x4))(a, b, c, d, e);
}

// 0x00515FE0: the import behind 0x00909E54, with the string at 0x00890978
// first, the argument second, two zeroes, and the handle from 0x00909E5C last.
unsigned Report_515fe0(void* argument) {
    using Fn = unsigned(const char*, void*, void*, void*, void*);
    return ::nfs::video::MovieAllocationHook<Fn>()(
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), argument, nullptr, nullptr,
        reinterpret_cast<void*>(::nfs::video::MovieMemoryHookState().context));
}

// 0x005175B0: the scalar deleting destructor MSVC writes for every class with
// a virtual one. The body is at 0x007F7F1E and is still the game's; the free
// behind 0x00909E58 runs only when the low bit of the flags says the object
// came from the heap. The object is handed back either way.
void* NFS_THISCALL DeleteDtor_5175b0(void* self, unsigned flags) {
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::frontend::Destroy_7f7f1e)(self);
    if ((flags & 1u) != 0u) {
        ::nfs::video::MovieReleaseHook<FreeFn>()(self);
    }
    return self;
}

// 0x0051FA10 and 0x0051FA30: the one object the word at 0x0091CA4C holds,
// latched with the high bit of its byte at +0x02 and let go again. A null
// object latches nothing, and letting go twice is harmless.
void Latch_51fa10(void* object) {
    if (object == nullptr) {
        return;
    }
    Global<void*>(NFS_ADDR(::nfs::frontend::LatchedWorldIconSlot())) = object;
    At<unsigned char>(object, 0x2) |= 0x80u;
}

void Release_51fa30() {
    void* const object = Global<void*>(NFS_ADDR(::nfs::frontend::LatchedWorldIconSlot()));
    if (object == nullptr) {
        return;
    }
    At<unsigned char>(object, 0x2) &= 0x7fu;
    Global<void*>(NFS_ADDR(::nfs::frontend::LatchedWorldIconSlot())) = nullptr;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050e000, nfs::frontend::NotMinusOne_50e000);
NFS_DIAGNOSTIC_CODE(0x0050e000, nfs::frontend::NotMinusOne_50e000);
NFS_BIND_CODE(0x0050e010, nfs::frontend::NotAllOnes_50e010);
NFS_DIAGNOSTIC_CODE(0x0050e010, nfs::frontend::NotAllOnes_50e010);
NFS_BIND_CODE(0x0050e2e0, nfs::frontend::NotAllOnes_50e2e0);
NFS_DIAGNOSTIC_CODE(0x0050e2e0, nfs::frontend::NotAllOnes_50e2e0);
NFS_BIND_CODE(0x0050e020, nfs::frontend::StoreAt_50e020);
NFS_DIAGNOSTIC_CODE(0x0050e020, nfs::frontend::StoreAt_50e020);
NFS_BIND_CODE(0x0050e040, nfs::frontend::ElementAt_50e040);
NFS_DIAGNOSTIC_CODE(0x0050e040, nfs::frontend::ElementAt_50e040);
NFS_BIND_CODE(0x0050e460, nfs::frontend::ElementAt_50e460);
NFS_DIAGNOSTIC_CODE(0x0050e460, nfs::frontend::ElementAt_50e460);
NFS_BIND_CODE(0x0050e420, nfs::frontend::ByteAt_50e420);
NFS_DIAGNOSTIC_CODE(0x0050e420, nfs::frontend::ByteAt_50e420);
NFS_BIND_CODE(0x0050e580, nfs::frontend::ByteAt_50e580);
NFS_DIAGNOSTIC_CODE(0x0050e580, nfs::frontend::ByteAt_50e580);
NFS_BIND_CODE(0x0050e480, nfs::frontend::AboveFifteen_50e480);
NFS_DIAGNOSTIC_CODE(0x0050e480, nfs::frontend::AboveFifteen_50e480);
NFS_BIND_CODE(0x0050e2c0, nfs::frontend::Bit1_50e2c0);
NFS_DIAGNOSTIC_CODE(0x0050e2c0, nfs::frontend::Bit1_50e2c0);
NFS_BIND_CODE(0x0050e2d0, nfs::frontend::Bit2_50e2d0);
NFS_DIAGNOSTIC_CODE(0x0050e2d0, nfs::frontend::Bit2_50e2d0);
NFS_BIND_CODE(0x0050e510, nfs::frontend::Bit1_50e510);
NFS_DIAGNOSTIC_CODE(0x0050e510, nfs::frontend::Bit1_50e510);
NFS_BIND_CODE(0x0051f210, nfs::frontend::NotBit0_51f210);
NFS_DIAGNOSTIC_CODE(0x0051f210, nfs::frontend::NotBit0_51f210);
NFS_BIND_CODE(0x0051f220, nfs::frontend::Bit2_51f220);
NFS_DIAGNOSTIC_CODE(0x0051f220, nfs::frontend::Bit2_51f220);
NFS_BIND_CODE(0x0050e220, nfs::frontend::OrByte_50e220);
NFS_DIAGNOSTIC_CODE(0x0050e220, nfs::frontend::OrByte_50e220);
NFS_BIND_CODE(0x0050e970, nfs::frontend::OrWord_50e970);
NFS_DIAGNOSTIC_CODE(0x0050e970, nfs::frontend::OrWord_50e970);
NFS_BIND_CODE(0x0050e980, nfs::frontend::ClearWord_50e980);
NFS_DIAGNOSTIC_CODE(0x0050e980, nfs::frontend::ClearWord_50e980);
NFS_BIND_CODE(0x0051ab70, nfs::frontend::SetTop_51ab70);
NFS_DIAGNOSTIC_CODE(0x0051ab70, nfs::frontend::SetTop_51ab70);
NFS_BIND_CODE(0x0051ab80, nfs::frontend::ClearTop_51ab80);
NFS_DIAGNOSTIC_CODE(0x0051ab80, nfs::frontend::ClearTop_51ab80);
NFS_BIND_CODE(0x0050eaf0, nfs::frontend::OrHigh_50eaf0);
NFS_DIAGNOSTIC_CODE(0x0050eaf0, nfs::frontend::OrHigh_50eaf0);
NFS_BIND_CODE(0x0050eb10, nfs::frontend::OrLow_50eb10);
NFS_DIAGNOSTIC_CODE(0x0050eb10, nfs::frontend::OrLow_50eb10);
NFS_BIND_CODE(0x0050eb60, nfs::frontend::ClearLow_50eb60);
NFS_DIAGNOSTIC_CODE(0x0050eb60, nfs::frontend::ClearLow_50eb60);
NFS_BIND_CODE(0x0050eb40, nfs::frontend::SaveHigh_50eb40);
NFS_DIAGNOSTIC_CODE(0x0050eb40, nfs::frontend::SaveHigh_50eb40);
NFS_BIND_CODE(0x0050eb70, nfs::frontend::SaveNibble_50eb70);
NFS_DIAGNOSTIC_CODE(0x0050eb70, nfs::frontend::SaveNibble_50eb70);
NFS_BIND_CODE(0x0050e0b0, nfs::frontend::ClearSeven_50e0b0);
NFS_DIAGNOSTIC_CODE(0x0050e0b0, nfs::frontend::ClearSeven_50e0b0);
NFS_BIND_CODE(0x0050ebe0, nfs::frontend::ClearFour_50ebe0);
NFS_DIAGNOSTIC_CODE(0x0050ebe0, nfs::frontend::ClearFour_50ebe0);
NFS_BIND_CODE(0x0050ea80, nfs::frontend::Clear_50ea80);
NFS_DIAGNOSTIC_CODE(0x0050ea80, nfs::frontend::Clear_50ea80);
NFS_BIND_CODE(0x0050eb90, nfs::frontend::CallThenClear_50eb90);
NFS_DIAGNOSTIC_CODE(0x0050eb90, nfs::frontend::CallThenClear_50eb90);
NFS_BIND_CODE(0x0050e7b0, nfs::frontend::Reset_50e7b0);
NFS_DIAGNOSTIC_CODE(0x0050e7b0, nfs::frontend::Reset_50e7b0);
NFS_BIND_CODE(0x0050e7f0, nfs::frontend::ResetThenForward_50e7f0);
NFS_DIAGNOSTIC_CODE(0x0050e7f0, nfs::frontend::ResetThenForward_50e7f0);
NFS_BIND_CODE(0x0050e9a0, nfs::frontend::Store_50e9a0);
NFS_DIAGNOSTIC_CODE(0x0050e9a0, nfs::frontend::Store_50e9a0);
NFS_BIND_CODE(0x0050e260, nfs::frontend::HashName_50e260);
NFS_DIAGNOSTIC_CODE(0x0050e260, nfs::frontend::HashName_50e260);
NFS_BIND_CODE(0x0050e280, nfs::frontend::HashName_50e280);
NFS_DIAGNOSTIC_CODE(0x0050e280, nfs::frontend::HashName_50e280);
NFS_BIND_CODE(0x0050e2a0, nfs::frontend::HashName_50e2a0);
NFS_DIAGNOSTIC_CODE(0x0050e2a0, nfs::frontend::HashName_50e2a0);
NFS_BIND_CODE(0x0050e640, nfs::frontend::TakeKey_50e640);
NFS_DIAGNOSTIC_CODE(0x0050e640, nfs::frontend::TakeKey_50e640);
NFS_BIND_CODE(0x0050e6b0, nfs::frontend::RedrawSlider_50e6b0);
NFS_DIAGNOSTIC_CODE(0x0050e6b0, nfs::frontend::RedrawSlider_50e6b0);
NFS_BIND_CODE(0x0050e660, nfs::frontend::SetUpSlider_50e660);
NFS_DIAGNOSTIC_CODE(0x0050e660, nfs::frontend::SetUpSlider_50e660);
NFS_BIND_CODE(0x0050e780, nfs::frontend::ForwardMember_50e780);
NFS_DIAGNOSTIC_CODE(0x0050e780, nfs::frontend::ForwardMember_50e780);
NFS_BIND_CODE(0x0050ee00, nfs::frontend::AllFour_50ee00);
NFS_DIAGNOSTIC_CODE(0x0050ee00, nfs::frontend::AllFour_50ee00);
NFS_BIND_CODE(0x0050ed90, nfs::frontend::Word_50ed90);
NFS_DIAGNOSTIC_CODE(0x0050ed90, nfs::frontend::Word_50ed90);
NFS_BIND_CODE(0x0050eec0, nfs::frontend::Field_50eec0);
NFS_DIAGNOSTIC_CODE(0x0050eec0, nfs::frontend::Field_50eec0);
NFS_BIND_CODE(0x005102d0, nfs::frontend::MinusOne_5102d0);
NFS_DIAGNOSTIC_CODE(0x005102d0, nfs::frontend::MinusOne_5102d0);
NFS_BIND_CODE(0x0040dcf0, nfs::frontend::MinusOne_5102d0);
NFS_DIAGNOSTIC_CODE(0x0040dcf0, nfs::frontend::MinusOne_5102d0);
NFS_BIND_CODE(0x0045cd60, nfs::frontend::MinusOne_5102d0);
NFS_DIAGNOSTIC_CODE(0x0045cd60, nfs::frontend::MinusOne_5102d0);
NFS_BIND_CODE(0x004925d0, nfs::frontend::MinusOne_5102d0);
NFS_DIAGNOSTIC_CODE(0x004925d0, nfs::frontend::MinusOne_5102d0);
NFS_BIND_CODE(0x0084ca40, nfs::frontend::MinusOne_5102d0);
NFS_DIAGNOSTIC_CODE(0x0084ca40, nfs::frontend::MinusOne_5102d0);
NFS_BIND_CODE(0x0084ca60, nfs::frontend::MinusOne_5102d0);
NFS_DIAGNOSTIC_CODE(0x0084ca60, nfs::frontend::MinusOne_5102d0);
NFS_BIND_CODE(0x0084e650, nfs::frontend::MinusOne_5102d0);
NFS_DIAGNOSTIC_CODE(0x0084e650, nfs::frontend::MinusOne_5102d0);
NFS_BIND_CODE(0x00514be0, nfs::frontend::Zero_514be0);
NFS_DIAGNOSTIC_CODE(0x00514be0, nfs::frontend::Zero_514be0);
NFS_BIND_CODE(0x006a12a0, nfs::frontend::Zero_514be0);
NFS_DIAGNOSTIC_CODE(0x006a12a0, nfs::frontend::Zero_514be0);
NFS_BIND_CODE(0x006a2ce0, nfs::frontend::Zero_514be0);
NFS_DIAGNOSTIC_CODE(0x006a2ce0, nfs::frontend::Zero_514be0);
NFS_BIND_CODE(0x00733c40, nfs::frontend::Zero_514be0);
NFS_DIAGNOSTIC_CODE(0x00733c40, nfs::frontend::Zero_514be0);
NFS_BIND_CODE(0x0073d550, nfs::frontend::Zero_514be0);
NFS_DIAGNOSTIC_CODE(0x0073d550, nfs::frontend::Zero_514be0);
NFS_BIND_CODE(0x0082a4b0, nfs::frontend::Zero_514be0);
NFS_DIAGNOSTIC_CODE(0x0082a4b0, nfs::frontend::Zero_514be0);
NFS_BIND_CODE(0x0050ede0, nfs::frontend::Snapshot_50ede0);
NFS_DIAGNOSTIC_CODE(0x0050ede0, nfs::frontend::Snapshot_50ede0);

NFS_BIND_CODE(0x0051dd80, nfs::frontend::MemberOffset_51dd80);
NFS_DIAGNOSTIC_CODE(0x0051dd80, nfs::frontend::MemberOffset_51dd80);
NFS_BIND_CODE(0x00515fc0, nfs::frontend::Forward_515fc0);
NFS_DIAGNOSTIC_CODE(0x00515fc0, nfs::frontend::Forward_515fc0);
NFS_BIND_CODE(0x00515f90, nfs::frontend::Forward_515f90);
NFS_DIAGNOSTIC_CODE(0x00515f90, nfs::frontend::Forward_515f90);
NFS_BIND_CODE(0x00515fe0, nfs::frontend::Report_515fe0);
NFS_DIAGNOSTIC_CODE(0x00515fe0, nfs::frontend::Report_515fe0);
NFS_BIND_CODE(0x005175b0, nfs::frontend::DeleteDtor_5175b0);
NFS_DIAGNOSTIC_CODE(0x005175b0, nfs::frontend::DeleteDtor_5175b0);
NFS_BIND_CODE(0x0051fa10, nfs::frontend::Latch_51fa10);
NFS_DIAGNOSTIC_CODE(0x0051fa10, nfs::frontend::Latch_51fa10);
NFS_BIND_CODE(0x0051fa30, nfs::frontend::Release_51fa30);
NFS_DIAGNOSTIC_CODE(0x0051fa30, nfs::frontend::Release_51fa30);

// Копии, найденные `make twins` 7 сентября 2026: те же байты по другому
// адресу, каждая проверена на то, что ни один относительный переход не
// уходит за пределы своего тела.
NFS_BIND_CODE(0x007f3df0, nfs::frontend::ClearFour_50ebe0);
NFS_DIAGNOSTIC_CODE(0x007f3df0, nfs::frontend::ClearFour_50ebe0);
