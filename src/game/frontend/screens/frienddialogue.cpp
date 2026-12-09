#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/session_status.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/net/sessions/challenge_replies.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/online_voice_invite_screen.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL PublishTalkScreenFields_5400b0(void* self);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::sweep17 {
int SendMessage_838360(void* self, void* key, unsigned kind, void* done, void* context);
}  // namespace nfs::sweep17



// 0x0054CD80, 1058 bytes, thiscall, `ret 0x10` on every exit -- `this` in ecx
// (`mov esi,ecx` at 0x0054CD8A) and four words on the stack. No direct
// callers: it is a slot of the screen's vtable. Nothing is answered.
//
// The message router of 'OL_FriendDialogue.fng', the box that asks whether to
// accept, decline or cancel a friend's invitation. The word at 0x0091CA8C is
// what the box is asking about -- 1 an invitation we sent, 2 one we received,
// 3 a name being typed, 0 nothing -- and almost every arm clears it on its way
// out. 0x0091CA90 is set once, where the box is torn down.
//
// `this`+0x10 is the screen name; +0x31 is "the box is up"; +0x38 and +0x39
// belong to the reply.
//
// MSVC turned the switch into a binary search over the message hash, and the
// order below is the order of its comparisons. Two of its arms reach into the
// middle of another: 0x0054CE10 jumps to 0x0054CDBD, past the `push 0x1` it
// has just made, and 0x0054D031 jumps to 0x0054CDD3, past the whole call. Both
// are written out here rather than shared, because what they share is a tail
// and not a meaning.
//
// Three places hand a stale word to a variadic callee, and all three are the
// same MSVC habit of leaving one argument of a finished cdecl call on the
// stack:
//
//   * 0x0054CE0E pushes 0x1 for the SelectChildByKey the `jne` would reach.
//     On the falling-through path nothing reads it -- 0x0083D940 takes two
//     words and both are pushed after -- and `add esp,0x8` at 0x0054CE27
//     sweeps it away with them. It is not written out.
//   * 0x0054CF14, 0x0054CF8C and 0x0054D002 leave the hash they handed
//     0x0056BC10 sitting where 0x00598A30's va_list begins. The text those
//     calls fetch asks for no argument, so nothing reads it either.
//   * 0x0054D171 pushes 0x0091C39C BEFORE the hash and it lands in the same
//     slot -- and that one IS the vararg: this is the one arm whose text
//     carries a name to fill in. It is written out.
//
// 0x0083D940 takes two words and 0x0083D9C0 takes two; 0x0083D8F0 takes one.
// The second word is the same flag both times, 1 for accept and 0 for
// decline.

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

// 0x0078C730: the session singleton at 0x009B4C08. cdecl, nothing on the
// stack. Replaced by nfs::frontend::SingletonAt9b4c08, hence CodeAt.
using SingletonFn = void*();

// 0x00572E80: raise or drop one bit of the word at 0x0091D264. cdecl, two
// words, bare `ret`. Still the game's own, hence OriginalAt.

// 0x0056BC10: the text behind a hash, or a fallback. cdecl, one word.
// Replaced by nfs::frontend::FindOrFallback, hence CodeAt.

// 0x00598A30: put one message box on a named screen. cdecl, six named words
// and a va_list. Still the game's own, hence OriginalAt.
using AskFn = int(const char* screen, const char* format, int, unsigned,
                  unsigned, const char* text, ...);

// 0x005258B0: pop the screen off the stack at 0x0091CADC. thiscall,
// `ret 0x4`. Still the game's own, hence OriginalAt.
using PopFn = void NFS_THISCALL(void* stack, int flag);

// 0x005400B0: rebuild the box from what 0x0091CA8C now says. thiscall, bare
// `ret`, nothing on the stack. Still the game's own, hence OriginalAt.
using RebuildFn = void NFS_THISCALL(void* self);

// 0x00838360: send one network message. cdecl, five words. Replaced by
// nfs::sweep17::SendMessage_838360, hence CodeAt.
using SendFn = int(void* channel, void* key, unsigned kind, void* done,
                   void* context);


// The tail of the 0x34DC1BEC arm, which three other arms reach by jumping into
// it at 0x0054CDBD.
void ShowBusyBox(const char* screen) {
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(screen, 0x47ff4e7cu, 0xde6eff34u, 1);
}

// 0x0054CE1E, 0x0054CE75, 0x0054CECA and both arms of 0x0054D095: the
// invitation behind the session singleton.
::nfs::net::ChallengeReplySessionPrefix* Invitation() {
    return ::nfs::net::ChallengeReplies::ActiveLobbyInvitation();
}

void Emit(unsigned what, const char* screen) {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), what, screen, -1, 0xff);
}

}  // namespace

void NFS_THISCALL HandleFriendDialogueMessage_54cd80(void* self,
                                                     unsigned message,
                                                     void* payload, unsigned,
                                                     unsigned) {
    auto* const object = static_cast<::nfs::frontend::OnlineVoiceInviteScreen*>(self);
    switch (message) {
        case 0x34dc1becu: {
            // 0x0054CDBB.
            ShowBusyBox(object->base.packageName);
            object->unk_31 = 1u;
            break;
        }

        case 0x0c407210u: {
            // 0x0054CDDB: the button that was pressed rides in the payload.
            if (payload == nullptr) {
                break;
            }
            switch (At<unsigned>(payload, 0x10)) {
                case 0xb8a7c6ccu: {
                    // 0x0054CEBE -- cancel.
                    ::nfs::net::ChallengeReplies::AnswerInvitation(
                        Invitation());
                    Emit(0x7c1bb77fu, object->base.packageName);
                    ::nfs::frontend::session_status::SetBit(2u, 0);
                    ::nfs::frontend::OnlineContactUiState::InvitationMode() = 0;
                    break;
                }
                case 0xb8a7c6cdu: {
                    // 0x0054CE67 -- decline.
                    ::nfs::net::ChallengeReplies::DeclineInvitation(
                        Invitation(), 0);
                    Emit(0x39992a2cu, object->base.packageName);
                    ::nfs::frontend::session_status::SetBit(2u, 0);
                    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                        object->base.packageName, 0xf015108au, 0x587c018bu, 1);
                    break;
                }
                case 0xb8a7c6ceu: {
                    // 0x0054CE07 -- accept, but only while an invitation of
                    // ours is still out.
                    if (::nfs::frontend::OnlineContactUiState::InvitationMode() != 1) {
                        ShowBusyBox(object->base.packageName);
                        object->unk_31 = 1u;
                        break;
                    }
                    ::nfs::net::ChallengeReplies::CloseExchange(
                        Invitation(), 1);
                    Emit(0x519201f5u, object->base.packageName);
                    ::nfs::frontend::session_status::SetBit(2u, 0);
                    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                        object->base.packageName, 0xf015108au, 0x587c018bu, 1);
                    break;
                }
                default:
                    break;
            }
            break;
        }

        case 0x39992a2cu: {
            // 0x0054CF08 -- the decline went through.
            if (::nfs::frontend::OnlineContactUiState::InvitationMode() == 1) {
                ::nfs::CodeAt<AskFn>(0x00598a30u)(
                    object->base.packageName,
                    reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u,
                    0x34dc1becu,
                    ::nfs::frontend::language::LookupText(0xfe38abbcu));
                ::nfs::frontend::OnlineContactUiState::InvitationMode() = 0;
                break;
            }
            ShowBusyBox(object->base.packageName);
            ::nfs::frontend::OnlineContactUiState::InvitationMode() = 0;
            break;
        }

        case 0x519201f5u: {
            // 0x0054CFCB -- the accept went through. +0x38 says whether the
            // other side is still there.
            ::nfs::frontend::OnlineContactUiState::InvitationMode() = 0;
            const unsigned char present = object->unk_38;
            object->unk_39 = 0u;
            if (present != 0) {
                Emit(0x34dc1becu, object->base.packageName);
                break;
            }
            ::nfs::CodeAt<AskFn>(0x00598a30u)(
                object->base.packageName,
                reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u,
                0x34dc1becu,
                ::nfs::frontend::language::LookupText(0xc01ebeceu));
            break;
        }

        case 0x72170696u: {
            // 0x0054CF7F -- the invitation timed out; which text says so
            // depends on whose invitation it was.
            const char* const screen = object->base.packageName;
            const unsigned which =
                (::nfs::frontend::OnlineContactUiState::InvitationMode() == 1) ? 0x76be33ffu : 0xaf3dceeeu;
            ::nfs::CodeAt<AskFn>(0x00598a30u)(
                screen, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1,
                0x417b2601u, 0x34dc1becu,
                ::nfs::frontend::language::LookupText(which));
            ::nfs::frontend::OnlineContactUiState::InvitationMode() = 0;
            object->unk_39 = 0u;
            break;
        }

        case 0x7c1bb77fu: {
            // 0x0054D011 -- a name is being typed; rebuild the box for it.
            ::nfs::frontend::OnlineContactUiState::InvitationMode() = 3;
            ::nfs::Named<RebuildFn>(&::nfs::frontend::PublishTalkScreenFields_5400b0)(self);
            break;
        }

        case 0xe1fde1d1u: {
            // 0x0054D031, which is 0x0054CDD3: the box is up and nothing else.
            object->unk_31 = 1u;
            break;
        }

        case 0x911ab364u: {
            // 0x0054D095 -- the box was answered from elsewhere. 2 is an
            // invitation we received, 1 one we sent; anything else means the
            // box has nothing to answer for.
            const int mode = ::nfs::frontend::OnlineContactUiState::InvitationMode();
            if (mode == 2) {
                ::nfs::Named<SendFn>(&::nfs::sweep17::SendMessage_838360)(
                    At<void*>(::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8),
                    reinterpret_cast<void*>(NFS_AT(bss_0091C39C)), 1u, nullptr, nullptr);
                ::nfs::net::ChallengeReplies::DeclineInvitation(
                    Invitation(), 0);
                Emit(0x39992a2cu, object->base.packageName);
                ::nfs::frontend::OnlineContactUiState::InvitationMode() = 0;
                break;
            }
            if (mode == 1) {
                ::nfs::Named<SendFn>(&::nfs::sweep17::SendMessage_838360)(
                    At<void*>(::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8),
                    reinterpret_cast<void*>(NFS_AT(bss_0091C39C)), 2u, nullptr, nullptr);
                ::nfs::net::ChallengeReplies::CloseExchange(
                    Invitation(), 1);
                Emit(0x519201f5u, object->base.packageName);
                ::nfs::frontend::OnlineContactUiState::InvitationMode() = 0;
                break;
            }
            ShowBusyBox(object->base.packageName);
            break;
        }

        case 0xc98356bau: {
            // 0x0054D049 -- tear the box down, but only if it is up.
            if (object->unk_31 == 0u) {
                break;
            }
            ::nfs::frontend::ScreenPackageStack::PopAs<PopFn>(NFS_OBJ(publishedFrontendController),
                                                  1);
            ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1;
            object->unk_31 = 0u;
            ::nfs::frontend::session_status::SetBit(2u, 0);
            // The screen is named outright here and not read off `this`.
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                reinterpret_cast<const char*>(NFS_AT(friendDialoguePackageName)), 0x47ff4e7cu, 0xde6eff34u, 1);
            break;
        }

        case 0xf5717b72u: {
            // 0x0054D167 -- the one arm whose text carries a name, which is
            // the word pushed at 0x0054D171 and read as 0x00598A30's first
            // vararg.
            const char* const screen = object->base.packageName;
            ::nfs::CodeAt<AskFn>(0x00598a30u)(
                screen, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1,
                0x417b2601u, 0x34dc1becu,
                ::nfs::frontend::language::LookupText(0x6c02f6e1u),
                reinterpret_cast<const char*>(NFS_AT(bss_0091C39C)));
            break;
        }

        default:
            break;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054cd80, nfs::frontend::HandleFriendDialogueMessage_54cd80);
NFS_DIAGNOSTIC_CODE(0x0054cd80, nfs::frontend::HandleFriendDialogueMessage_54cd80);
