#include "game/frontend/widgets/festring.h"
#include "game/string/original_data/split_record_addresses.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/language/language_services.h"
#include "game/text/game_language.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/text/fekeyboard.h"
#include "game/frontend/text/fewidestring.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::text {
bool NFS_STDCALL MatchesPunctuation(char ch);
bool NFS_STDCALL MatchesPunctuationSubset(char ch);
}  // namespace nfs::text



// 0x00595F80, 381 bytes, thiscall and a bare `ret`: `this` in ecx
// (`mov [esp+0x10],ecx` at 0x00595F87) and nothing on the stack. The keypad
// screen 0x0058DAE0 set up -- forty-five keys, four parallel arrays of widgets
// one word per key -- has its faces redrawn here after a shift or a caps
// press.
//
// Three of the four arrays are touched: the number at +0x48 and its shadow at
// +0xFC both get the character, and the disable widget at +0x264 gets one of
// two names. The face at +0x1B0 is not touched at all.
//
// The original walks them off one cursor: esi stands at this+0xFC+4*i, so
// [esi-0xB4] is the number, [esi] the shadow and [esi+0x168] the disable.
//
// How the character is published depends on the language word at 0x008F41C0.
// Eight means the wide path: a sixteen-unit buffer, zeroed, whose first unit
// is the character sign-extended, handed to the label at the widget's +0x64.
// Anything else means the narrow path, where the character goes through the
// record's own "%c". Either way bit 22 of the widget's +0x1C is raised, which
// is what makes it redraw.
//
// The disable widget's name is 0x001CA7C0 when the key is blocked and
// 0x0016A259 when it is not. The original computes that pair arithmetically --
// `neg al; sbb eax,eax; and eax,0x60567; add eax,0x16a259` -- and 0x001CA7C0
// is the same name 0x0058DAE0 binds when it drops a key outright.
//
// A key with no character at all is blocked. One that has a character is
// blocked when the layout kind at this+0x328 says so: one, two and three ask
// 0x0056A080, four asks 0x0056A130, and no other kind blocks anything.
//
// The tail publishes one of two names for the pair of marks at +0x39 and +0x3A
// -- shift and caps -- and the answer is whether they differ, not what either
// one is.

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

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

constexpr unsigned kKeys = 0x2du;

// 0x008A0D7C -- "%c".
const char* const kOneCharacter = reinterpret_cast<const char*>(NFS_AT(singleCharacterFormat));

// ---------------------------------------------------------------- not ours

// ------------------------------------------------------------------- ours

// 0x0056A270 (`ret 0x4`): FEKeyboard::ResolveKeyCharacter -- the character
// this key carries under the current shift and caps marks, or nought.
unsigned char KeyCharacter(void* self, unsigned slot) {
    return static_cast<unsigned char>(FEKeyboard::ResolveKeyCharacter(static_cast<FEKeyboard*>(self), slot));
}

// 0x0056A080 and 0x0056A130 (`ret 0x4`): nfs::text::MatchesPunctuation and
// nfs::text::MatchesPunctuationSubset. Neither reads ecx -- both take the
// character off the stack and clean it themselves -- so the declaration is
// stdcall, and the `mov ecx,edx` the original puts in front of the call is a
// dead write it made because the pair were members in its source.
using ClassifyFn = bool NFS_STDCALL(char);

// 0x00515D70: nfs::frontend::FEString::Format -- cdecl and variadic.
using WriteFn = int(void* record, const char* format, ...);

// 0x00514D10: nfs::frontend::SelectEntryByKey -- cdecl, three words.

// 0x00525220: nfs::frontend::... -- cdecl, three words, a pair of names bound
// to each other on the screen.


}  // namespace

void NFS_THISCALL FEKeyboard_UpdateVisuals(void* self) {
    auto* const fekeyboard = static_cast<FEKeyboard*>(self);
    for (unsigned slot = 0; slot != kKeys; ++slot) {
        const char character = static_cast<char>(KeyCharacter(self, slot));
        void* const number = fekeyboard->field_48[slot];
        void* const shadow = fekeyboard->field_fc[slot];

        if (::nfs::text::GameLanguage::Current() == 8u) {
            // 0x00595FB5: one unit of text and fifteen of nought. The buffer
            // is filled once and handed to both labels.
            unsigned short text[0x10] = {};
            text[0] = static_cast<unsigned short>(
                static_cast<short>(static_cast<signed char>(character)));

            static_cast<FEWideString*>(Field(number, 0x64))->AssignWide(text);
            At<unsigned>(number, 0x1c) |= 0x400000u;
            static_cast<FEWideString*>(Field(shadow, 0x64))->AssignWide(text);
            At<unsigned>(shadow, 0x1c) |= 0x400000u;
        } else {
            // 0x00596012: the same character through the record's format.
            const int widened = static_cast<signed char>(character);
            ::nfs::frontend::FEString::Format(number, kOneCharacter, widened);
            ::nfs::frontend::FEString::Format(shadow, kOneCharacter, widened);
        }

        // 0x00596038: whether the key is to be shown blocked.
        bool blocked = character == 0;
        if (!blocked) {
            const unsigned kind = At<unsigned>(self, 0x328);
            if (kind == 1u || kind == 2u || kind == 3u) {
                blocked = ::nfs::Named<ClassifyFn>(&::nfs::text::MatchesPunctuation)(character);
            } else if (kind == 4u) {
                blocked = ::nfs::Named<ClassifyFn>(&::nfs::text::MatchesPunctuationSubset)(character);
            }
        }

        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(fekeyboard->field_264[slot]), blocked ? 0x1ca7c0u : 0x16a259u, 1);
    }

    // 0x005960A6: shift and caps. What is published is whether exactly one of
    // them is raised.
    const bool shift = fekeyboard->field_39 != 0;
    const bool caps = fekeyboard->field_3a != 0;
    ::nfs::frontend::language::SetObjectTextKey(
        At<void*>(self, 0x10), 0xde045b20u,
        shift != caps ? 0x36f274d0u : 0x20bc9973u);

    FEKeyboard::PublishFittedText(static_cast<FEKeyboard*>(self));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00595f80, nfs::frontend::FEKeyboard_UpdateVisuals);
NFS_DIAGNOSTIC_CODE(0x00595f80, nfs::frontend::FEKeyboard_UpdateVisuals);
