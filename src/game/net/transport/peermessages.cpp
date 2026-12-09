#include "core/original_data/shared/text_tokens.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/online/session_status.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/string/string.h"
#include "game/net/sessions/session_record_lookup.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL Dispatch_4ae8f0(void* self, int code);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
int NFS_THISCALL FirstFreeSlot_78c8e0(void* self);
unsigned Bit9_8371a0(const void* holder);
void DropBlock_83d990(void* session);
void NFS_THISCALL ClearSlotByName_78c990(void* self, const char* name);
}  // namespace nfs::net
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// 0x00790F90 -- the nine-way handler behind the peer session's own messages.
//
// It is registered as a callback: 0x0079E2CE hands 0x00792680 to the session,
// and that trampoline turns (unused, message, session) into this thiscall of
// (session, message). The message is a small record; its tag is the word at
// +0x08 and its payload is the key/value text at +0x10, which the pair
// 0x0083A670 / 0x0083B210 reads named fields out of.
//
// The tags are four-character codes packed most significant byte first:
//
//   'acpt'  the challenge was accepted -- the voice-chat screen is raised when
//           the state word still says 1, and the dirty flag goes up;
//   'blck'  blocked, and 'busy' busy: the state word goes back to 0;
//   'chal'  a challenge arrived -- the only long case, below;
//   'cncl'  cancelled: the name is struck out of the slot table if it is in
//           it, a notice is raised, the state word goes back to 0, and the
//           game is returned to the front end with (2, 0);
//   'decl'  declined -- the same shape as 'acpt' with its own notice;
//   'mesg'  and 'play': nothing but the dirty flag;
//   'time'  timed out: the state word and 0x009B41EC both go back to 0.
//
// Every one of them pulls the "NAME" field into the frame first and then
// throws it away. Only 'chal' reads anything back.
//
// 'chal' in full. The "PARM" field is pulled into the 0x200-byte frame buffer
// and treated as a text of its own: "GAMENAME" is taken out of it, and unless
// that answers "voip" the message is not ours and nothing happens -- not even
// the dirty flag. When it is ours, the first free slot of the six-slot table
// is asked for (0x0078C8E0, -1 when there is none, and the original does not
// guard against it), the challenger's name goes to 0x0078CB00 with mode 2, and
// the session is asked whether it knows him. With bit 9 of that answer the
// challenge is dropped through 0x0083D990 over the field at +0x108 of the
// singleton; without it the slot is filled in -- the parameter text at +0x01,
// the name at +0xC1, the game name at +0xE1 -- the game is returned to the
// front end with (2, 1), the front end is told 0x55, the slot's name is sent
// back over the connection at +0xF8 with tag 8, and the state word is set to 2.
//
// Two things in that block are the original's and are kept as they stand: the
// "EXTHOSTNAME" and "INTHOSTNAME" fields are pulled into two 0x40-byte frame
// buffers that nothing afterwards reads, and the copy of the parameter text
// into the slot is made twice with the same two arguments. The frame accounts
// for exactly `sub esp,0x304` plus the three saved registers -- 0x10 of
// outgoing arguments, 0x80, 0x200, 0x40, 0x40 -- so neither is a misread of a
// buffer that is really somewhere else.
//
// The `and esp,0xfffffff8` of the prologue is not reproduced; it aligns the
// frame and says nothing about the body.
//
// thiscall, `ret 0x4`. The word the original leaves in eax differs from exit
// to exit and its one caller returns it without reading it, so the answer is
// void.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x0083A670 / 0x0083B210 -- ours, ::nfs::net::ParameterLookup::Find and
// ::nfs::net::ParameterValueReader::Read. The original shares the arguments of the two: five
// words are pushed, the first two dropped, and the answer pushed over them.
using FieldFinishFn = int(const char* value, char* destination, int capacity,
                           const char* fallback);

// 0x0078C8E0 -- ours (src/game/net/rooms/lobby.cpp). thiscall, bare ret, no stack
// word. The index of the first slot whose flag byte is clear, or -1.
using FreeSlotFn = int NFS_THISCALL(void* self);

// 0x0078CB00 -- not ours. thiscall, `ret 0x8`.
using AnnounceFn = void NFS_THISCALL(void* self, const char* name, int mode);


// 0x008371A0 -- ours, nfs::net::Bit9_8371a0. cdecl, one stack word.
using Bit9Fn = unsigned(const void* holder);

// 0x0078C730 -- ours, nfs::frontend::SingletonAt9b4c08. cdecl, no arguments.
using SingletonFn = void*();

// 0x0083D990 -- not ours. cdecl, bare ret, one stack word.
using DropFn = void(void* holder);

// 0x0078C900 -- ours (src/game/net/rooms/lobby.cpp). thiscall, `ret 0x4`, answers in
// al whether one of the six slots carries the name.
using KnownFn = unsigned char NFS_THISCALL(void* self, const char* name);

// 0x0078C990 -- ours (src/game/net/rooms/lobby.cpp). thiscall, `ret 0x4`, clears
// every slot that carries the name.
using ForgetFn = void NFS_THISCALL(void* self, const char* name);


// 0x00572E80 -- not ours. cdecl, bare ret, two stack words.

// 0x004AE8F0 -- ours, nfs::frontend::Dispatch_4ae8f0. thiscall, one stack word.
using DispatchFn = void* NFS_THISCALL(void* self, int code);

// 0x00839770 -- ours, nfs::net::RequestCompletionSession::SendPayloadRequest. cdecl, three stack words.

// 0x00460C70 / 0x00460D20 -- ours, nfs::str::Copy and nfs::str::Compare.
using CompareFn = int(const char* left, const char* right);

// The strings, at their own addresses in the image rather than as literals of
// ours, so that `make consts` sees the same words on both sides.
constexpr auto kName = NFS_DATA_LOCATION(nameFieldToken);          // "NAME"
constexpr auto kParm = NFS_DATA_LOCATION(rdata_008B6CE0);          // "PARM"
constexpr auto kGameName = NFS_DATA_LOCATION(rdata_008A2784);      // "GAMENAME"
constexpr auto kExternalHost = NFS_DATA_LOCATION(rdata_0089E264);  // "EXTHOSTNAME"
constexpr auto kInternalHost = NFS_DATA_LOCATION(rdata_0089E270);  // "INTHOSTNAME"
constexpr auto kVoip = NFS_DATA_LOCATION(rdata_008B6CD8);          // "voip"
constexpr auto kUnknown = NFS_DATA_LOCATION(unknownLowercaseText);       // "unknown"
constexpr auto kNone = NFS_DATA_LOCATION(rdata_008AF5CC);          // "none"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);         // ""
constexpr auto kUnknownChallenger = NFS_DATA_LOCATION(rdata_008B6CC4);  // "unknown challenger"
constexpr auto kUnknownGame = NFS_DATA_LOCATION(rdata_008A2790);        // "unknown game"
constexpr auto kVoiceChatScreen = NFS_DATA_LOCATION(rdata_0089F018);    // "OL_VoiceChat.fng"

constexpr auto kNoticeTarget = NFS_DATA_LOCATION(publishedFrontendController);
constexpr auto kFrontEnd = NFS_DATA_LOCATION(bss_00911FA8);
constexpr auto kTimedOut = NFS_DATA_LOCATION(challengeInvitationPending);

// The six-slot table of src/game/net/rooms/lobby.cpp: 0x161 bytes each from
// this+0x110. Inside a slot the flag byte is at +0x00, the parameter text at
// +0x01, the challenger's name at +0xC1 and the game name at +0xE1 -- which is
// how 0x110 + index*0x161 + 0x111, +0x1D1 and +0x1F1 come out of the original.
constexpr int kSlotStride = 0x161;

void PullField(const char* text, unsigned name, char* destination,
               int capacity, unsigned fallback) {
    const char* const pulled = ::nfs::net::ParameterLookup::Find(text, Text(name));
    ::nfs::net::ParameterValueReader::Read(pulled, destination, capacity,
                                              Text(fallback));
}

// The notice both 'acpt' and 'decl' raise, and only while the state word still
// says 1.
void RaiseVoiceChatNotice(unsigned which) {
    if (::nfs::frontend::OnlineContactUiState::InvitationMode() == 1) {
        ::nfs::frontend::PostScreenEvent(
            Global<void*>(NFS_LOCATION_ADDRESS(kNoticeTarget)), reinterpret_cast<void*>(which),
            Text(NFS_LOCATION_ADDRESS(kVoiceChatScreen)), 0xff);
    }
    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1u;
}

}  // namespace

void NFS_THISCALL HandlePeerMessage_790f90(void* self, void* message) {
    // 0x200 bytes cleared as the original clears them: a byte, 0x7F words and
    // a three-byte tail.
    char parameters[0x200];
    parameters[0] = '\0';
    ::nfs::FillWords(parameters + 1, 0u, 0x7fu);
    parameters[0x1fd] = '\0';
    parameters[0x1fe] = '\0';
    parameters[0x1ff] = '\0';

    const char* const blob = At<const char*>(message, 0x10);

    switch (At<unsigned>(message, 0x08)) {
        case 0x61637074u:  // 'acpt'
            PullField(blob, NFS_LOCATION_ADDRESS(kName), parameters, 0x200, NFS_LOCATION_ADDRESS(kUnknown));
            RaiseVoiceChatNotice(0x7c1bb77fu);
            return;

        case 0x6465636cu:  // 'decl'
            PullField(blob, NFS_LOCATION_ADDRESS(kName), parameters, 0x200, NFS_LOCATION_ADDRESS(kUnknown));
            RaiseVoiceChatNotice(0x39992a2cu);
            return;

        case 0x626c636bu:  // 'blck'
        case 0x62757379u:  // 'busy'
            PullField(blob, NFS_LOCATION_ADDRESS(kName), parameters, 0x200, NFS_LOCATION_ADDRESS(kUnknown));
            ::nfs::frontend::OnlineContactUiState::InvitationMode() = 0;
            ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1u;
            return;

        case 0x6d657367u:  // 'mesg'
        case 0x706c6179u:  // 'play'
            PullField(blob, NFS_LOCATION_ADDRESS(kName), parameters, 0x200, NFS_LOCATION_ADDRESS(kUnknown));
            ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1u;
            return;

        case 0x74696d65u:  // 'time'
            PullField(blob, NFS_LOCATION_ADDRESS(kName), parameters, 0x200, NFS_LOCATION_ADDRESS(kUnknown));
            ::nfs::frontend::OnlineContactUiState::InvitationMode() = 0;
            Global<unsigned>(NFS_LOCATION_ADDRESS(kTimedOut)) = 0u;
            ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1u;
            return;

        case 0x636e636cu:  // 'cncl'
            PullField(blob, NFS_LOCATION_ADDRESS(kName), parameters, 0x200, NFS_LOCATION_ADDRESS(kUnknown));
            // The blob itself is what is handed to both, not the name just
            // pulled out of it: that is the original's own argument.
            if (::nfs::CodeAt<KnownFn>(0x0078c900u)(self, blob) != 0) {
                ::nfs::Named<ForgetFn>(&::nfs::net::ClearSlotByName_78c990)(self, blob);
                ::nfs::frontend::PostScreenEvent(
                    Global<void*>(NFS_LOCATION_ADDRESS(kNoticeTarget)), reinterpret_cast<void*>(0x519201f5u),
                    nullptr, 0xff);
                ::nfs::frontend::OnlineContactUiState::InvitationMode() = 0;
            }
            ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1u;
            ::nfs::frontend::session_status::SetBit(2, 0);
            return;

        case 0x6368616cu:  // 'chal'
            break;

        default:
            return;
    }

    // 0x80 bytes cleared the same way: a byte, 0x1F words and a three-byte
    // tail.
    char field[0x80];
    field[0] = '\0';
    ::nfs::FillWords(field + 1, 0u, 0x1fu);
    field[0x7d] = '\0';
    field[0x7e] = '\0';
    field[0x7f] = '\0';

    PullField(blob, NFS_LOCATION_ADDRESS(kParm), parameters, 0x200, NFS_LOCATION_ADDRESS(kNone));
    PullField(parameters, NFS_LOCATION_ADDRESS(kGameName), field, 0x80, NFS_LOCATION_ADDRESS(kVoip));
    if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(field, Text(NFS_LOCATION_ADDRESS(kVoip))) != 0) {
        return;
    }

    const int index = ::nfs::Named<FreeSlotFn>(&::nfs::net::FirstFreeSlot_78c8e0)(self);

    PullField(blob, NFS_LOCATION_ADDRESS(kName), field, 0x80, NFS_LOCATION_ADDRESS(kUnknown));
    ::nfs::CodeAt<AnnounceFn>(0x0078cb00u)(self, field, 2);

    void* const held = ::nfs::net::SessionRecordLookup::FindByKey(self, field);
    if (::nfs::Named<Bit9Fn>(&::nfs::net::Bit9_8371a0)(held) != 0) {
        void* const singleton = ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)();
        ::nfs::Named<DropFn>(&::nfs::net::DropBlock_83d990)(At<void*>(singleton, 0x108));
        return;
    }

    // The original re-reads the message from its own frame here; it is the
    // same pointer.
    const char* const payload = At<const char*>(message, 0x10);
    unsigned char* const slot =
        static_cast<unsigned char*>(self) + index * kSlotStride;
    char* const slotName = reinterpret_cast<char*>(slot + 0x1d1);
    char* const slotGame = reinterpret_cast<char*>(slot + 0x1f1);
    char* const slotParameters = reinterpret_cast<char*>(slot + 0x111);

    PullField(payload, NFS_LOCATION_ADDRESS(kName), slotName, 0x20, NFS_LOCATION_ADDRESS(kUnknownChallenger));
    PullField(parameters, NFS_LOCATION_ADDRESS(kGameName), slotGame, 0x80, NFS_LOCATION_ADDRESS(kUnknownGame));
    ::nfs::str::Copy(slotParameters, parameters);

    // Two fields the original pulls into its frame and never reads back.
    char externalHost[0x40];
    char internalHost[0x40];
    externalHost[0] = '\0';
    internalHost[0] = '\0';
    PullField(parameters, NFS_LOCATION_ADDRESS(kExternalHost), externalHost, 0x40, NFS_LOCATION_ADDRESS(kEmpty));
    PullField(parameters, NFS_LOCATION_ADDRESS(kInternalHost), internalHost, 0x40, NFS_LOCATION_ADDRESS(kEmpty));

    // And the same copy again, with the same two arguments.
    ::nfs::str::Copy(slotParameters, parameters);

    ::nfs::frontend::session_status::SetBit(2, 1);
    ::nfs::Named<DispatchFn>(&::nfs::frontend::Dispatch_4ae8f0)(Global<void*>(NFS_LOCATION_ADDRESS(kFrontEnd)), 0x55);
    ::nfs::net::RequestCompletionSession::SendPayloadRequest(static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(self, 0xf8)), slotName,
                                       reinterpret_cast<void*>(8));

    ::nfs::frontend::OnlineContactUiState::RefreshPending() = 1u;
    ::nfs::frontend::OnlineContactUiState::InvitationMode() = 2;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00790f90, nfs::net::HandlePeerMessage_790f90);
NFS_DIAGNOSTIC_CODE(0x00790f90, nfs::net::HandlePeerMessage_790f90);
