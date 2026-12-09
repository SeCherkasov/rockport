#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/text/game_language.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/fill.h"
#include "game/frontend/text/fekeyboard.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// 0x005A9110, 795 bytes, thiscall, `ret 0x10` on every exit -- `this` in ecx
// (`mov esi,ecx` at 0x005A911A) and four words on the stack. No direct
// callers: it is a slot of the screen's vtable. Nothing is answered.
//
// The message router of the on-screen keyboard. `this`+0x318 holds the buffer
// being typed into (a pointer, not the bytes: 0x005A91C6 loads it and then
// writes through it), +0x31C the layout, +0x320 and +0x324 the two events the
// screen answers with, and +0x328 the mode -- 3 and 5 are the two the arms
// below single out.
//
// Nearly every arm ends in one call to 0x004AE8F0, the sound dispatcher, with
// a number that names the click: 0x2E accept, 0x2F commit, 0x30 erase, 0x07
// refuse, 0..3 the four directions.
//
// MSVC turned the switch into a binary search over the message hash, and the
// order below is the order of its comparisons.
//
// edi is pushed at 0x005A9133 -- inside the search, not in the prologue -- so
// only the arms the low half reaches have it, and the two shared exits differ
// by one byte for exactly that reason: 0x005A915C pops both registers and
// 0x005A915D, the `pop esi` inside it, pops one. Both are `ret 0x10`.
//
// Two arms end on the same tail, and the second reaches it by jumping into the
// middle of the first at 0x005A92C2 with its three words already pushed. What
// they share is the commit: the event at +0x320 is emitted, the screen is
// popped, and the two words at 0x0091CF34 and 0x0091CF30 are cleared.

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

// 0x004AE8F0: play one interface sound. thiscall, `ret 0x4`; the object is the
// pointer at 0x00911FA8. Replaced by nfs::frontend::Dispatch_4ae8f0, hence
// CodeAt.
using SoundFn = void NFS_THISCALL(void* mixer, int code);


// 0x00460D20: bStrCmp. cdecl, two words. Replaced by nfs::str::Compare, hence
// CodeAt.
using CompareFn = int(const char* left, const char* right);


// 0x005258B0: pop the screen off the stack at 0x0091CADC. thiscall,
// `ret 0x4`. Still the game's own, hence OriginalAt.
using PopFn = void NFS_THISCALL(void* stack, int flag);

void PlaySound(int code) {
    ::nfs::CodeAt<SoundFn>(0x004ae8f0u)(NFS_OBJ(bss_00911FA8, .field_00), code);
}

// The layout carries the answer two dereferences deep: [[this+0x31C]+0x3C]+0xC
// at 0x005A91D5, 0x005A92A9 and 0x005A93F5, all three the same.
void* AnswerPayload(void* self) {
    return At<void*>(At<void*>(At<void*>(self, 0x31c), 0x3c), 0xc);
}

// 0x005A92C2: the commit tail, reached straight through by 0xB5AF2461 and by a
// jump from 0xE1FDE1D1.
void Commit(unsigned what, void* payload) {
    PostScreenEvent(
        NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(what),
        static_cast<const char*>(payload), 0xff);
    ::nfs::frontend::ScreenPackageStack::PopAs<PopFn>(NFS_OBJ(publishedFrontendController), 1);
    Global<int>(NFS_AT(bss_0091CF34)) = 0;
    Global<int>(NFS_AT(bss_0091CF30)) = 0;
}

}  // namespace

void NFS_THISCALL FEKeyboard_NotificationMessage(void* self, unsigned message,
                                                void* payload, unsigned,
                                                unsigned) {
    auto* const fekeyboard = static_cast<FEKeyboard*>(self);
    switch (message) {
        case 0x72619778u: {
            // 0x005A914F.
            PlaySound(0);
            break;
        }

        case 0x5073ef13u: {
            // 0x005A9161.
            FEKeyboard::MoveCursor(fekeyboard, -1);
            break;
        }

        case 0x0c407210u: {
            // 0x005A916F: a key was pressed. A key that is not on this layout,
            // or one that produces no character, is refused with 0x07.
            if (payload == nullptr) {
                break;
            }
            const int index = FEKeyboard::FindKeySlot(fekeyboard, payload);
            if (index >= 0 &&
                static_cast<unsigned char>(FEKeyboard::ResolveKeyCharacter(fekeyboard, static_cast<unsigned>(index))) != 0) {
                PlaySound(0x2e);
                FEKeyboard::AppendMappedKey(fekeyboard, static_cast<unsigned>(index));
                break;
            }
            PlaySound(0x7);
            break;
        }

        case 0x911ab364u: {
            // 0x005A91BD: the screen was closed from outside. The buffer is
            // wiped before the event goes out -- 0x27 words at the pointer in
            // +0x318, which is `rep stos DWORD` at 0x005A91D3 and nothing
            // else.
            if (fekeyboard->field_324 == 0xffffffffu) {
                break;
            }
            ::nfs::ZeroWordsBlock(At<char*>(self, 0x318), 0x27u);
            Commit(fekeyboard->field_324, AnswerPayload(self));
            break;
        }

        case 0xb5971bf1u: {
            // 0x005A9238.
            PlaySound(3);
            break;
        }

        case 0x9120409eu: {
            // 0x005A9249.
            PlaySound(2);
            break;
        }

        case 0x911c0a4bu: {
            // 0x005A925A.
            PlaySound(1);
            break;
        }

        case 0xb5af2461u: {
            // 0x005A926B: accept. An empty buffer is not a commit -- it goes
            // back out as the named event instead, and the third word of it is
            // the strcmp result, which is zero on exactly this path.
            if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                    At<char*>(self, 0x318),
                    reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel))) == 0) {
                ScreenEventQueue::QueueWithDefaultCommand(
                    reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x8cb81f09u,
                    At<const char*>(self, 0x10), 0);
                break;
            }
            PlaySound(0x2f);
            Commit(fekeyboard->field_320, AnswerPayload(self));
            break;
        }

        case 0xd7ad0dd9u: {
            // 0x005A931C: shift. In mode 5 it is refused unless one of two
            // bits of the profile word at [0x0091CF90]+0x12C is set -- bit 3
            // at 0x005A9336 and bit 6 at 0x005A933E.
            if (At<int>(self, 0x328) == 5) {
                const unsigned flags =
                    At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c);
                if (((flags >> 3) & 1u) == 0u && ((flags >> 6) & 1u) == 0u) {
                    PlaySound(0x7);
                    break;
                }
            }
            FEKeyboard::ToggleCapsLock(fekeyboard);
            PlaySound(0x30);
            break;
        }

        case 0xc519bfc4u: {
            // 0x005A935A.
            if (__builtin_bit_cast(int, ::nfs::text::GameLanguage::Current()) == 8) {
                break;
            }
            FEKeyboard::ToggleLayoutModifier(fekeyboard);
            break;
        }

        case 0xc1a6f000u: {
            // 0x005A9372: space, refused in mode 5 by the same 0x07 the shift
            // arm jumps to.
            if (At<int>(self, 0x328) == 5) {
                PlaySound(0x7);
                break;
            }
            FEKeyboard::AppendSpace(fekeyboard);
            PlaySound(0x2e);
            break;
        }

        case 0xd9feec59u: {
            // 0x005A93A4.
            FEKeyboard::MoveCursor(fekeyboard, 1);
            break;
        }

        case 0xdb3d597cu: {
            // 0x005A9413.
            PlaySound(0x30);
            FEKeyboard::Backspace(static_cast<FEKeyboard*>(self));
            break;
        }

        case 0xe1fde1d1u: {
            // 0x005A93C3: back out. An empty buffer in mode 3 is left alone;
            // anything else commits what is there.
            if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                    At<char*>(self, 0x318),
                    reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel))) == 0 &&
                At<int>(self, 0x328) == 3) {
                break;
            }
            PlaySound(0x2f);
            Commit(fekeyboard->field_320, AnswerPayload(self));
            break;
        }

        default:
            break;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a9110, nfs::frontend::FEKeyboard_NotificationMessage);
NFS_DIAGNOSTIC_CODE(0x005a9110, nfs::frontend::FEKeyboard_NotificationMessage);
