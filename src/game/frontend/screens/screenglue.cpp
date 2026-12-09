#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/packages/package_manager.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/frontend/text/fewidestring.h"
#include "game/frontend/types/fe_color_channels.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/timer.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// One run of short functions from 0x00519510 to 0x0051ADE0. They are not a
// subsystem: what holds them together is that each does one small piece of
// work over the front-end globals at 0x0091CADC, 0x0091CB20, 0x0091CBAC and
// 0x0091CF90 and then hands the result to somebody else. A screen state byte
// goes out as a message, a narrow string is widened into a wide buffer, a
// message id is turned into a bit in the world's flag word.
//
// Where the far side is already ours it is called by name and the declaration
// below is the definition's, word for word: a convention that drifts apart
// between the two links compiles and links silently and takes the caller's
// frame with it. Where the far side is still the game's, the address is used.
//
// Two hops deserve naming.
//
// 0x00516BE0 carries a replacement in src/game/frontend/screens/screens.cpp, and the
// call sites that reach it by address name the code that lives there --
// `CodeAt`. The address is used here too, the way
// src/game/frontend/legacy/callasmethodfourth.cpp uses it.
//
// 0x005195D0 does not call 0x00518410: MSVC inlined that body into its first
// arm, byte for byte with the code the original at 0x00518410 has. It is
// written here as the call it came from, which is what our own replacement of
// 0x00518410 does anyway.
//
// One address of this run is missing on purpose. 0x0051A2F0 is the same
// constructor as 0x0051A290 three times over, but it opens an SEH frame at
// fs:0 to unwind the elements already built if one of the three throws. We
// build without unwinding, so there is nothing here that could stand in for
// that frame, and it is left to the game.

namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

namespace nfs::frontend {
void MarkSubtree(void* node);
void ClearSubtree(void* node);
void* NFS_THISCALL LookupField20(void* table, void* key);
int IndexOfBit_572ff0(unsigned mask);
}  // namespace nfs::frontend

namespace nfs::frontend {
}  // namespace nfs::frontend

namespace nfs::net {
void OpenPool_78ae80();
}  // namespace nfs::net

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00516BE0 -- the message emitter of the front end. Four stack arguments it
// removes itself, with the object in ecx. Only the first three ever differ
// between the call sites here; the last two are the message priority and a
// mask the emitter passes straight down.

// 0x007C90A0 and 0x007C8F50 -- MSVC's vector constructor and destructor
// iterators. Five and four stack arguments respectively, removed by the
// callee, with the element constructor and destructor arriving as thiscall
// function pointers.
using ElementFn = void NFS_THISCALL(void*);
using VectorDestructFn = void NFS_STDCALL(void*, unsigned, int, ElementFn*);

}  // namespace

// The wide text at +0x64 begins with '$' and carries a marker word up to the
// first space; what follows the space replaces the whole string, and two bits
// go into the flag word to say it has been rewritten.
//
// The scan and the assignment are written as the original has them, the test
// the original spells with the flags of the last `add` included: the cursor is
// stepped past the space and only then compared against zero. It is written
// here because the original writes it, not because it can fire -- a cursor
// walked off a non-null string is never zero, and GCC drops the branch. That
// is the one place ours is shorter than the original by design.
void NFS_STDCALL RewriteAfterSpace_519510(void* record) {
    if ((At<unsigned char>(record, 0x1c) & 0x2u) == 0) {
        return;
    }
    unsigned short* cursor = At<unsigned short*>(record, 0x64);
    if (*cursor != 0x24) {
        return;
    }
    do {
        cursor += 1;
    } while (*cursor != 0x20);
    cursor += 1;
    if (reinterpret_cast<unsigned>(cursor) == 0) {
        return;
    }
    reinterpret_cast<::nfs::frontend::FEWideString*>(
        static_cast<unsigned char*>(record) + 0x64)->AssignWide(cursor);
    At<unsigned>(record, 0x1c) |= 0x400002u;
}

// The screen's active byte at +0x74. Nothing happens while it already holds
// the value asked for; otherwise it is stored and announced, and a second
// announcement goes out when it is being turned on. The two constants in the
// first announcement are one hash chosen by the flag -- MSVC built the choice
// out of neg/sbb/and/add rather than a branch.
//
// The last store copies the byte back out of the object rather than reusing
// the argument, which is the same value and is written the way the original
// reads it.
void NFS_THISCALL Announce_519550(void* self, unsigned char active, unsigned) {
    auto* const obj = static_cast<MemoryCardDialogScreen*>(self);
    if (obj->dialogPublished == active) {
        return;
    }
    const char* const screen = At<const char*>(self, 0x10);
    obj->dialogPublished = active;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)),
        active != 0 ? 0xc0f2ae7cu : 0x4f3559b5u, screen, -4, 0xff);
    if (active != 0) {
        void* const sink = NFS_OBJ(publishedFrontendController);
        const char* const again = At<const char*>(self, 0x10);
        const unsigned hash = str::HashUpperUnsigned(
            reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B854)));  // INITIALIZE_SCREEN
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(sink), hash, again, -4, 0xff);
    }
    At<unsigned char>(NFS_OBJ(bss_0091CB20, .field_00), 0x26) =
        obj->dialogPublished;
}

// The screen the front end is leaving is recorded in 0x0091CBC4 and one of two
// messages goes out for it: EXIT_COMPLETE at priority -1 when the byte at
// +0x26 of the current screen is clear, LEAVE_SCREEN at -4 when it is set.
// Either way that byte ends up clear, and both arms re-read the screen pointer
// from the global rather than keeping the one they already have.
void RecordExit_519730(void* screen) {
    void* const current = NFS_OBJ(bss_0091CB20, .field_00);
    void* const sink = NFS_OBJ(publishedFrontendController);
    Global<void*>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_18)) = screen;
    const unsigned char pending = At<unsigned char>(current, 0x26);
    const char* const target = Global<const char*>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().package));
    if (pending == 0) {
        const unsigned hash = str::HashUpperUnsigned(
            reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B880)));  // EXIT_COMPLETE
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(sink), hash, target, -1, 0xff);
    } else {
        const unsigned hash = str::HashUpperUnsigned(
            reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B86C, 0x4)));  // LEAVE_SCREEN
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(sink), hash, target, -4, 0xff);
    }
    At<unsigned char>(NFS_OBJ(bss_0091CB20, .field_00), 0x26) = 0;
}

// Two words are parked in 0x0091CBBC/0x0091CBC0, but only while the whole word
// at 0x0091CBAC is set -- not the low byte of it, which is what the two
// readers below look at.
unsigned char Park_5197b0(unsigned first, unsigned second) {
    if (Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) == 0) {
        return 0;
    }
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_10)) = first;
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().unk_14)) = second;
    return 1;
}

// The low byte of the same word as a yes or no.
unsigned char IsSet_519810() {
    return Global<unsigned char>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) != 0 ? 1 : 0;
}

// The byte at +0x68 of the object the current screen keeps at +0xCC, with both
// hops guarded.
unsigned char Pending_519820() {
    void* const current = NFS_OBJ(bss_0091CB20, .field_00);
    if (current == nullptr) {
        return 0;
    }
    void* const owner = At<void*>(current, 0xcc);
    if (owner == nullptr) {
        return 0;
    }
    return At<unsigned char>(owner, 0x68);
}

// The high nibble of the low byte of the same word, kept in place rather than
// shifted down.
unsigned Mode_519840() { return Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u; }

// A narrow string widened into a wide buffer, sign-extending each byte, with
// room for the terminator counted out of the limit. A limit of zero writes
// nothing at all, not even the terminator; every other refusal still
// terminates the buffer.
void WidenBounded_519fc0(unsigned short* out, const char* text, unsigned room) {
    if (out == nullptr) {
        return;
    }
    if (room == 0) {
        return;
    }
    if (text == nullptr) {
        *out = 0;
        return;
    }
    const unsigned limit = room - 1u;
    unsigned written = 0;
    char letter = *text;
    while (letter != 0 && limit != written) {
        *out = static_cast<unsigned short>(static_cast<signed char>(letter));
        letter = text[1];
        out += 1;
        text += 1;
        written += 1;
    }
    *out = 0;
}

// The same without a limit.
void Widen_51a010(unsigned short* out, const char* text) {
    if (out == nullptr) {
        return;
    }
    if (text == nullptr) {
        *out = 0;
        return;
    }
    char letter = *text;
    while (letter != 0) {
        *out = static_cast<unsigned short>(static_cast<signed char>(letter));
        letter = text[1];
        out += 1;
        text += 1;
    }
    *out = 0;
}


// A float scaled by the constant at 0x00893718 and rounded by the one at
// 0x008933D4, truncated into the word at +0x00. The original truncates through
// the CRT's _ftol, which converts to sixty-four bits and keeps the low half,
// so the cast goes through long long rather than int. The product is not
// parked in a float on the way either: the original leaves it in the x87
// register and converts from there, and a named float variable would round it
// down to single precision first.
void* NFS_THISCALL StoreScaled_51a0a0(void* self, float value) {
    static_cast<Timer*>(self)->field_0 = static_cast<int>(static_cast<long long>(
        value * *reinterpret_cast<const float*>(NFS_AT_INT(sharedFloat4000)) +
        *reinterpret_cast<const float*>(NFS_AT_INT(sharedGeneralHalf))));
    return self;
}

// One of the two subtree walks by a byte flag: set clears, clear marks.
void WalkSubtree_51a0c0(void* node, unsigned char clear) {
    if (clear != 0) {
        frontend::ClearSubtree(node);
        return;
    }
    frontend::MarkSubtree(node);
}

// The four bytes at +0x2C of the record packed into one word, or the packing
// of four zeroes when there is no record. The original builds the four-word
// scratch on its own stack either way and only then packs it.
unsigned PackRecord_51a180(void* record) {
    unsigned scratch[4];
    if (record != nullptr) {
        const unsigned* const source = At<const unsigned*>(record, 0x2c);
        scratch[0] = source[0];
        scratch[1] = source[1];
        scratch[2] = source[2];
        scratch[3] = source[3];
    } else {
        reinterpret_cast<frontend::FEColorChannels*>(scratch)->AssignPacked(0);
    }
    return reinterpret_cast<const frontend::FEColorChannels*>(scratch)->PackClamped();
}

namespace {

// The shape both of the next two have: look the key up in the global table,
// walk the entry's array of pointers at +0x90 for the length at +0x94, keep
// the LAST element whose +0x10 matches, and change one bit of its flag word.
//
// The lookup is the pair MSVC wrote as one push serving two calls: 0x00572070
// answers the table in eax and removes nothing, so the pushed key is still
// there when 0x00591D90 takes it as its own stack argument and the table as
// its this. Both ends of that pair are ours and are called by name.
template <unsigned Mask, bool Set>
void FlagMatching(void* key, unsigned tag) {
    void* const entry = frontend::LookupField20(
        FEPackageManager::Current(), key);
    if (entry == nullptr) {
        return;
    }
    unsigned left = At<unsigned>(entry, 0x94);
    if (left == 0) {
        return;
    }
    void** slot = At<void**>(entry, 0x90);
    void* found = nullptr;
    do {
        void* const element = *slot;
        if (At<unsigned>(element, 0x10) == tag) {
            found = element;
        }
        slot += 1;
        left -= 1;
    } while (left != 0);
    if (found == nullptr) {
        return;
    }
    if (Set) {
        At<unsigned>(found, 0x1c) |= Mask;
    } else {
        At<unsigned>(found, 0x1c) &= ~Mask;
    }
}

}  // namespace

void Set_51a1e0(void* key, unsigned tag) {
    FlagMatching<0x4000000u, true>(key, tag);
}

void Clear_51a230(void* key, unsigned tag) {
    FlagMatching<0x4000000u, false>(key, tag);
}

// A constructor: eight words of head cleared, then three elements of 0x30
// bytes each constructed in place at +0x20 through the CRT's vector iterator.
void* NFS_THISCALL Construct_51a290(void* self) {
    At<unsigned>(self, 0x00) = 0;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    ::nfs::array::ConstructElements(
        static_cast<unsigned char*>(self) + 0x20, 0x30u, 3,
        CodeAddress<ElementFn*>(0x0050e0d0),
        CodeAddress<ElementFn*>(0x0050e0f0));
    return self;
}

// Its destructor: the same three elements, backwards, and nothing else.
void NFS_THISCALL Destruct_51a2d0(void* self) {
    ::nfs::array::DestroyElements(
        static_cast<unsigned char*>(self) + 0x20, 0x30u, 3,
        reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<ElementFn*>(0x0050e0f0)));
}

// A constructor that runs the one at 0x00589300 over the same object and then
// puts its own vtable in front of the one that left. Five stack arguments, of
// which only the last is used -- it is the byte 0x00589300 keeps at +0x28.
void* NFS_THISCALL ConstructTagged_51ab50(void* self, unsigned, unsigned,
                                          unsigned, unsigned, unsigned flag) {
    static_cast<FEToggleWidget*>(self)->Initialize(static_cast<unsigned char>(flag));
    At<unsigned>(self, 0x00) = NFS_AT(rdata_0089B890, 0x920);
    return self;
}

// Twelve fields cleared in the order the original clears them, which is not
// the order of the offsets: +0x00 first, then +0x0C down to +0x04, then
// upwards again. The word at +0x2C is left alone and the byte at +0x30 is a
// byte.
void* NFS_THISCALL Clear_51ab90(void* self) {
    At<unsigned>(self, 0x00) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned char>(self, 0x30) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    return self;
}

// Two independent announcements gated by two bits of the word at +0x00: bit 8
// sends the caller's own id, bit 10 sends one of the two ids the object keeps
// at +0x24 and +0x28, chosen by whether the caller's id is 0x461A18EE. The
// name both of them carry is the string at +0x08.
void NFS_THISCALL AnnouncePair_51abc0(void* self, unsigned id) {
    if ((At<unsigned>(self, 0x00) & 0x100u) != 0) {
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), id,
            At<const char*>(self, 0x8), -4, 0xff);
    }
    if ((At<unsigned>(self, 0x00) & 0x400u) == 0) {
        return;
    }
    const unsigned chosen = id == 0x461a18eeu ? At<unsigned>(self, 0x24)
                                              : At<unsigned>(self, 0x28);
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), chosen,
        At<const char*>(self, 0x8), -1, 0xff);
}

// Three handlers off the same table, all of which answer one message id and
// ignore every other. They are stdcall with five stack arguments, the id being
// the second, the way src/game/frontend/legacy/globalfieldor.cpp writes the family.

// Bit 8 of the world's flag word when the global at 0x008F8708 is set, bit 0
// when it is not. Both arms read the word once, before the choice.
void NFS_STDCALL MainCareer_React(unsigned, unsigned id, unsigned, unsigned,
                                  unsigned) {
    if (id != 0xc407210u) {
        return;
    }
    const bool alternate = Global<unsigned>(NFS_ADDR(::nfs::frontend::StorageGates().storageEnabled)) != 0u;
    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) |= alternate ? 0x100u : 0x1u;
}

// Bit 6 of the world's flag word, the heap pool at 0x0078AE80 opened, and the
// fourth argument turned into an index that goes out to a handler the game
// leaves empty.
void NFS_STDCALL MainLAN_React(unsigned, unsigned id, unsigned,
                                  unsigned mask, unsigned) {
    if (id != 0xc407210u) {
        return;
    }
    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) |= 0x40u;
    net::OpenPool_78ae80();
    ::nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort(
        0, static_cast<unsigned>(frontend::IndexOfBit_572ff0(mask)));
}

// The same index, then a byte at +0x01 of the object at 0x0091CAE0, then bit 3
// of the world's flag word.
void NFS_STDCALL MainOnline_React(unsigned, unsigned id, unsigned,
                                  unsigned mask, unsigned) {
    if (id != 0xc407210u) {
        return;
    }
    ::nfs::frontend::cFrontendDatabase::SetPlayersJoystickPort(
        0, static_cast<unsigned>(frontend::IndexOfBit_572ff0(mask)));
    ::nfs::frontend::FEManager::Current()->allowControllerPromptsDuringSimulation = 1;
    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) |= 0x8u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00519510, nfs::frontend::RewriteAfterSpace_519510);
NFS_DIAGNOSTIC_CODE(0x00519510, nfs::frontend::RewriteAfterSpace_519510);
NFS_BIND_CODE(0x00519550, nfs::frontend::Announce_519550);
NFS_DIAGNOSTIC_CODE(0x00519550, nfs::frontend::Announce_519550);
NFS_BIND_CODE(0x00519730, nfs::frontend::RecordExit_519730);
NFS_DIAGNOSTIC_CODE(0x00519730, nfs::frontend::RecordExit_519730);
NFS_BIND_CODE(0x005197b0, nfs::frontend::Park_5197b0);
NFS_DIAGNOSTIC_CODE(0x005197b0, nfs::frontend::Park_5197b0);
NFS_BIND_CODE(0x00519810, nfs::frontend::IsSet_519810);
NFS_DIAGNOSTIC_CODE(0x00519810, nfs::frontend::IsSet_519810);
NFS_BIND_CODE(0x00519820, nfs::frontend::Pending_519820);
NFS_DIAGNOSTIC_CODE(0x00519820, nfs::frontend::Pending_519820);
NFS_BIND_CODE(0x00519840, nfs::frontend::Mode_519840);
NFS_DIAGNOSTIC_CODE(0x00519840, nfs::frontend::Mode_519840);
NFS_BIND_CODE(0x00519fc0, nfs::frontend::WidenBounded_519fc0);
NFS_DIAGNOSTIC_CODE(0x00519fc0, nfs::frontend::WidenBounded_519fc0);
NFS_BIND_CODE(0x0051a010, nfs::frontend::Widen_51a010);
NFS_DIAGNOSTIC_CODE(0x0051a010, nfs::frontend::Widen_51a010);
NFS_BIND_CODE(0x0051a0a0, nfs::frontend::StoreScaled_51a0a0);
NFS_DIAGNOSTIC_CODE(0x0051a0a0, nfs::frontend::StoreScaled_51a0a0);
NFS_BIND_CODE(0x0051a0c0, nfs::frontend::WalkSubtree_51a0c0);
NFS_DIAGNOSTIC_CODE(0x0051a0c0, nfs::frontend::WalkSubtree_51a0c0);
NFS_BIND_CODE(0x0051a180, nfs::frontend::PackRecord_51a180);
NFS_DIAGNOSTIC_CODE(0x0051a180, nfs::frontend::PackRecord_51a180);
NFS_BIND_CODE(0x0051a1e0, nfs::frontend::Set_51a1e0);
NFS_DIAGNOSTIC_CODE(0x0051a1e0, nfs::frontend::Set_51a1e0);
NFS_BIND_CODE(0x0051a230, nfs::frontend::Clear_51a230);
NFS_DIAGNOSTIC_CODE(0x0051a230, nfs::frontend::Clear_51a230);
NFS_BIND_CODE(0x0051a290, nfs::frontend::Construct_51a290);
NFS_DIAGNOSTIC_CODE(0x0051a290, nfs::frontend::Construct_51a290);
NFS_BIND_CODE(0x0051a2d0, nfs::frontend::Destruct_51a2d0);
NFS_DIAGNOSTIC_CODE(0x0051a2d0, nfs::frontend::Destruct_51a2d0);
NFS_BIND_CODE(0x0051ab50, nfs::frontend::ConstructTagged_51ab50);
NFS_DIAGNOSTIC_CODE(0x0051ab50, nfs::frontend::ConstructTagged_51ab50);
NFS_BIND_CODE(0x0051ab90, nfs::frontend::Clear_51ab90);
NFS_DIAGNOSTIC_CODE(0x0051ab90, nfs::frontend::Clear_51ab90);
NFS_BIND_CODE(0x0051abc0, nfs::frontend::AnnouncePair_51abc0);
NFS_DIAGNOSTIC_CODE(0x0051abc0, nfs::frontend::AnnouncePair_51abc0);
NFS_BIND_CODE(0x0051ac80, nfs::frontend::MainCareer_React);
NFS_DIAGNOSTIC_CODE(0x0051ac80, nfs::frontend::MainCareer_React);
NFS_BIND_CODE(0x0051ad70, nfs::frontend::MainLAN_React);
NFS_DIAGNOSTIC_CODE(0x0051ad70, nfs::frontend::MainLAN_React);
NFS_BIND_CODE(0x0051ade0, nfs::frontend::MainOnline_React);
NFS_DIAGNOSTIC_CODE(0x0051ade0, nfs::frontend::MainOnline_React);
