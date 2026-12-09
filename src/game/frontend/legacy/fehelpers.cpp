#include "game/frontend/language/language_services.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/fe_slider_widget.h"
#include "game/frontend/widgets/slider_control.h"
#include "game/frontend/text/fewidestring.h"
#include "game/frontend/widgets/feobject.h"
#include <bit>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/frontend/portoptions.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/frontend/screens/voscreenposhoriz.h"
#include "game/frontend/screens/uioptionsscreen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {

void* NFS_THISCALL FEMinList_AddNode(void* self, void* after, void* node);
}  // namespace nfs::frontend
namespace nfs::str {
char* Concat(char* dst, const char* head, const char* tail);
}  // namespace nfs::str

// Bodies of zFe.obj that have no file of their own yet.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using AddNodeFn_50d700 = void* NFS_THISCALL(void* self, void* after,
                                            void* node);

}  // namespace

// 0x0050D700, 17 bytes. Adds the node after the tail at +0x0C of this
// list (0x005AEE90, thiscall `ret 0x8`: after, node). Thiscall, one stack
// word, `ret 0x4`.
void* NFS_THISCALL AddNode_50d700(void* self, void* node) {
    return ::nfs::Named<AddNodeFn_50d700>(&::nfs::frontend::FEMinList_AddNode)(
        self, At<void*>(self, 0xcu), node);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0050EF30, 33 bytes. Clears the 0x1C words of the object (`rep stosd`)
// and copies into it the name answered by 0x78B220 (cdecl, none) with
// bStrCpy (0x460C70, cdecl, two words), whose answer stays in eax.
// Thiscall, no stack words, `ret`.
char* NFS_THISCALL Reset_50ef30(void* self) {
    using NameFn = const char*();
    using CopyFn = char*(char* dst, const char* src);
    ::nfs::FillWords(self, 0, 0x1c);
    return ::nfs::CodeAt<CopyFn>(0x00460c70u)(
        static_cast<char*>(self), ::nfs::CodeAt<NameFn>(0x0078b220u)());
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0050F7A0, 55 bytes. VOScreenPosHoriz::Act: the first word is never
// read. 0x00574BC0 (thiscall, `ret 0x4`) takes the second; the render
// target of [0x0091CF90]+0x10 gets the word +0x84 at +0x2C, byte +0x2A is
// set, then slot +0x38 takes the second word and slot +0xC runs.
// thiscall, `ret 0x8`.
using Word50f7a0Fn = void NFS_THISCALL(void* self, unsigned word);
using Plain50f7a0Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Act_50f7a0(void* self, unsigned, unsigned value) {
    auto* const pos = static_cast<VOScreenPosHoriz*>(self);
    static_cast<FESliderWidget*>(self)->AcceptIfMatched(
        reinterpret_cast<void*>(value));
    void* const target = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
    At<unsigned>(target, 0x2c) = pos->field_84;
    pos->field_2a = 1;
    Slot<Word50f7a0Fn>(self, 0x38)(self, value);
    Slot<Plain50f7a0Fn>(self, 0xc)(self);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00510360, 192 bytes. Asks whether the screen's pending choice equals
// the current one, by the mode word at +0x24 of the state object held at
// +0x10 of the screen at 0x0091CF90 (`jmp [edx*4+0x510420]`, ten cases):
// 0 compares 13 words at state+0x4C with the block at +0x130
// (0x0056D640); 1 compares the 33-word blocks behind +0x14C and +0x144
// inline (`repz cmpsd`) and then the words +0x150 and +0x148; 3 compares
// 5 words at state+0x38 with +0x138 (0x0056D580); 4 compares 5 words at
// state + 0x80 + 20 * [0x0091CA24] with +0x13C (0x0056D460); 9 compares
// 64 words at screen+0x134 with +0x140 (0x0056E2E0) and then the byte at
// 0x0091CA28 with the screen's byte +0x176 (screen re-read). Every other
// mode answers 0 in al (`xor al,al`). The callers test al. Thiscall, no
// stack words, `ret`.
using Matches510360EqualFn = unsigned char NFS_THISCALL(const void* self,
                                                        const void* other);

}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x005129D0, 104 bytes. Destructor: vtable 0x0089B294; an owned dialog
// at +0x30 is dismissed (0x0056C6E0, cdecl, one word) and the slot
// cleared; the byte 0x0091CA6F is cleared and the base follows
// (0x00572360). FuncInfo 0x008D0768, no try blocks. Thiscall, `ret`.
using Dtor5129d0DismissFn = void(void* screen);

void NFS_THISCALL Destroy_5129d0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_0089B230, 0x64);
    void* const owned = At<void*>(self, 0x30);
    if (owned != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(owned);
        At<void*>(self, 0x30) = nullptr;
    }
    NFS_OBJ(bss_0091CA6F) = 0;
    reinterpret_cast<::nfs::frontend::BaseScreen*>(self)->Destroy();
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00513860, 218 bytes. Sets three sliders (the third, second and
// fourth arguments, in that order) from the seventh, sixth and fifth: each
// is first handed its value (0x0056CD20, `ret 0x4`), then the value is
// clamped into [+0x20, +0x1C] and stored at +0x40 and the slider refreshes
// itself (slot +0x24; the last is a tail jump). The bottom is kept unless
// the value is strictly above it (`test ah,0x41` + `jne`: unordered keeps
// the bottom); the top replaces it unless it is strictly below the top
// (`test ah,0x5` + `jnp`: unordered takes the top). All narrow: nothing
// is computed. The first argument is not read. Cdecl, `ret`.
// The value is handed over as its raw word (`push eax`), not through the
// coprocessor.
using Set513860RefreshFn = void NFS_THISCALL(void* self);

namespace {

inline void Clamp513860(void* slider, unsigned bits) {
    static_cast<SliderControl*>(slider)->SetValue(bits);
    const float value = std::bit_cast<float>(bits);
    float clamped = At<float>(slider, 0x20);
    if (value > clamped) {
        clamped = value;
    }
    if (!(clamped < At<float>(slider, 0x1c))) {
        clamped = At<float>(slider, 0x1c);
    }
    At<float>(slider, 0x40) = clamped;
    Slot<Set513860RefreshFn>(slider, 0x24)(slider);
}

}  // namespace

// The values are declared as words: they are floats, handed on unchanged.
void Set_513860(void* unused, void* second, void* first, void* third,
                unsigned thirdValue, unsigned secondValue,
                unsigned firstValue) {
    static_cast<void>(unused);
    Clamp513860(first, firstValue);
    Clamp513860(second, secondValue);
    Clamp513860(third, thirdValue);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00513B00, 66 bytes. Restarts two child objects: for the children 3
// and 4 (0x00588280, thiscall, `ret 0x4`, asked anew for every call) the
// vtable slots +0x1C and then +0xC run (thiscall, no stack words); the
// last is a tail call. Thiscall, bare `ret`.
using Restart513b00ChildFn = void* NFS_THISCALL(void* self, int index);
using Restart513b00Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Restart_513b00(void* self) {
    void* child = ::nfs::CodeAt<Restart513b00ChildFn>(0x00588280u)(self, 3);
    Slot<Restart513b00Fn>(child, 0x1c)(child);
    child = ::nfs::CodeAt<Restart513b00ChildFn>(0x00588280u)(self, 3);
    Slot<Restart513b00Fn>(child, 0xc)(child);
    child = ::nfs::CodeAt<Restart513b00ChildFn>(0x00588280u)(self, 4);
    Slot<Restart513b00Fn>(child, 0x1c)(child);
    child = ::nfs::CodeAt<Restart513b00ChildFn>(0x00588280u)(self, 4);
    Slot<Restart513b00Fn>(child, 0xc)(child);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00516390, 40 bytes. Slot 12 of 0x89B3D0 and 0x89B438. Walks `count`
// eight-byte pairs of `items` from the last to the first and hands the
// first word of each to the object's own slot +0x34 (thiscall, one word).
// Frame: esi = [esp+0xC] after one push (entry+8, the count), ebx =
// [esp+0x10] after three (entry+4, the items). Thiscall, two stack words,
// `ret 0x8`.
void NFS_THISCALL ApplyEach_516390(void* self, unsigned char* items,
                                   unsigned count) {
    using EachFn = void NFS_THISCALL(void* self, unsigned value);
    for (unsigned left = count; left != 0; --left) {
        Slot<EachFn>(self, 0x34)(self, At<unsigned>(items, left * 8 - 8));
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x0056BC10 -- GetLocalizedString, cdecl.

// 0x004611C0 bStrCpy (second copy), 0x004613B0 (append of a wide string,
// destination and two sources), 0x0056BC10 GetLocalizedString -- cdecl.
using StrCpy2_519480Fn = char*(char* destination, const char* source);
using AppendWide_519480Fn = void(char* destination, const char* first,
                                 const unsigned short* second);
// 0x00515D70 -- FEPrintf, variadic cdecl.
using Printf_519480Fn = int (void* object, const char* format, ...);

// 0x00519480, 131 bytes. Labels a frontend string object: without flag
// 0x2 in +0x1C it prints the localised text of +0x60 through 0x0089B81C;
// otherwise, unless its wide text (+0x64) already starts with '$', it
// prefixes it with 0x0089B838 (through a 0x100-byte buffer) and sets
// flags 0x400002. ecx is not read. Stdcall, `ret 0x4`.
void NFS_STDCALL Label_519480(void* object) {
    if ((At<unsigned char>(object, 0x1cu) & 2u) == 0) {
        ::nfs::frontend::FEString::Format(
            object, reinterpret_cast<const char*>(NFS_AT(rdata_0089B81C)),
            ::nfs::frontend::language::LookupText(
                At<unsigned>(object, 0x60u)));
        return;
    }
    const unsigned short* const wide = At<const unsigned short*>(object, 0x64u);
    if (*wide == 0x24) {
        return;
    }
    char text[0x100];
    ::nfs::CodeAt<StrCpy2_519480Fn>(0x004611c0u)(
        text, reinterpret_cast<const char*>(NFS_AT(rdata_0089B838)));
    ::nfs::CodeAt<AppendWide_519480Fn>(0x004613b0u)(text, text, wide);
    reinterpret_cast<::nfs::frontend::FEWideString*>(
        static_cast<unsigned char*>(object) + 0x64)->AssignWide(
            reinterpret_cast<const unsigned short*>(text));
    At<unsigned>(object, 0x1cu) |= 0x400002u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050d700, nfs::frontend::AddNode_50d700);
NFS_DIAGNOSTIC_CODE(0x0050d700, nfs::frontend::AddNode_50d700);
NFS_BIND_CODE(0x0050ef30, nfs::frontend::Reset_50ef30);
NFS_DIAGNOSTIC_CODE(0x0050ef30, nfs::frontend::Reset_50ef30);
NFS_BIND_CODE(0x0050f7a0, nfs::frontend::Act_50f7a0);
NFS_DIAGNOSTIC_CODE(0x0050f7a0, nfs::frontend::Act_50f7a0);
NFS_BIND_CODE(0x005129d0, nfs::frontend::Destroy_5129d0);
NFS_DIAGNOSTIC_CODE(0x005129d0, nfs::frontend::Destroy_5129d0);
NFS_BIND_CODE(0x005202f0,
            nfs::memory::DeleteOwnedStorage<0x005202f0,
                &nfs::frontend::Destroy_5129d0>);
NFS_DIAGNOSTIC_CODE(0x005202f0,
            nfs::memory::DeleteOwnedStorage<0x005202f0,
                &nfs::frontend::Destroy_5129d0>);
NFS_BIND_CODE(0x00513860, nfs::frontend::Set_513860);
NFS_DIAGNOSTIC_CODE(0x00513860, nfs::frontend::Set_513860);
NFS_BIND_CODE(0x00513b00, nfs::frontend::Restart_513b00);
NFS_DIAGNOSTIC_CODE(0x00513b00, nfs::frontend::Restart_513b00);
NFS_BIND_CODE(0x00516390, nfs::frontend::ApplyEach_516390);
NFS_DIAGNOSTIC_CODE(0x00516390, nfs::frontend::ApplyEach_516390);
NFS_BIND_CODE(0x00519480, nfs::frontend::Label_519480);
NFS_DIAGNOSTIC_CODE(0x00519480, nfs::frontend::Label_519480);
