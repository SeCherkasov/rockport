#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/online_contact_ui_state.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/net/sessions/session_record_lookup.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "game/frontend/online/online_player_summary.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned char NFS_THISCALL ScrollNext_5a8c50(void* self);
}  // namespace nfs::frontend

// Existing typed provider boundaries; their implementations stay unchanged.
namespace nfs::frontend {

void NFS_THISCALL CloseDialog_53f560(void* self, unsigned char alsoHandOver);
void NFS_THISCALL DispatchEdgeCode_5a8cb0(void* self);
void NFS_THISCALL PostFormatted_5141e0(void* self, unsigned key, void* value);
void NFS_THISCALL SelectInEveryChild_586760(void* self, const void* key);
void NFS_THISCALL StepListPointer_5a5540(void* self);
void SelectChildByKey_524920(const char* screen, const void* key, const void* childKey, char alsoClear);
void* BuildRecordSummary_513bc0(void* destination, void* record);

void* PostWithFlag_598bb0(void* first, void* second, void* third, void* fourth, void* fifth, void* sixth, void* seventh, void* eighth, void* ninth, void* tenth, ...);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
int NFS_STDCALL ShowKeyLine_78cd30(void*);
int Request_838280(void* parser, void* first, void* second, void* third);
void NFS_THISCALL ReleaseLocked_78c640(void* self);
}  // namespace nfs::net
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}  // namespace nfs::stl
namespace nfs::str {
int Compare(const char* left, const char* right);
int FormatIgnoringSize(char* destination, int , const char* format, ...);
}  // namespace nfs::str
namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}  // namespace nfs::sweep04
namespace nfs::sweep17 {
int SendMessage_838360(void* self, void* key, unsigned kind, void* done, void* context);
int SendPrivate_8382b0(void* self, void* key, unsigned kind, void* done, void* context);
}  // namespace nfs::sweep17
namespace nfs::sweep22 {
void NFS_THISCALL Relayout_5926b0(void* self, unsigned char full);
}  // namespace nfs::sweep22

namespace nfs::frontend {
unsigned FindOrFallback(unsigned);
void* ShowOneButton_598970(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, ...);
template <unsigned Key> void NFS_THISCALL Notify(void*);
}
namespace nfs::net {
template <unsigned Head> void* NFS_THISCALL ElementAt(void*, int);
}

namespace nfs::frontend {
namespace {
template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const char* Text(unsigned address) {
    return ::nfs::OpaqueAt<const char>(address);
}
void* Address(unsigned value) {
    return ::nfs::OpaqueAt<void>(value);
}

#define EVENT_PACKET_BEGIN \
    "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5, -8\n\t" \
    "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t" \
    "pushl %%ebx\n\t.cfi_offset 3, -12\n\t" \
    "pushl %%esi\n\t.cfi_offset 6, -16\n\t"
#define EVENT_PACKET_END \
    "popl %%esi\n\t.cfi_restore 6\n\t" \
    "popl %%ebx\n\t.cfi_restore 3\n\t" \
    "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4, 4\n\tret"

// The lookup's actual key remains the final variadic word of the post.
void __attribute__((naked, noipa)) PostFallbackPacket(void*, unsigned) {
    asm volatile(EVENT_PACKET_BEGIN
        "movl 8(%%ebp), %%ebx\n\tmovl 16(%%ebx), %%ebx\n\t"
        "pushl 12(%%ebp)\n\tcall %P0\n\t"
        "pushl %%eax\n\tpushl $0x34dc1bec\n\tpushl $0x34dc1bec\n\t"
        "pushl $0x417b2601\n\tpushl $1\n\tpushl $%c2\n\tpushl %%ebx\n\t"
        "call %P1\n\taddl $32, %%esp\n\t" EVENT_PACKET_END
        : : "i"(&FindOrFallback), "i"(&ShowOneButton_598970), "i"(NFS_AT(sharedZeroSentinel)));
}

// Lookup1 retains the early name; Format4 then remains behind Post10.
void __attribute__((naked, noipa)) PostVoicePacket(void*, char*) {
    asm volatile(EVENT_PACKET_BEGIN
        "movl 8(%%ebp), %%ebx\n\tmovl 12(%%ebp), %%esi\n\t"
        "pushl $%c3\n\tpushl $0x8d0a8371\n\tcall %P0\n\taddl $4, %%esp\n\t"
        "pushl %%eax\n\tpushl $512\n\tpushl %%esi\n\tcall %P1\n\t"
        "movl 16(%%ebx), %%ebx\n\tpushl %%esi\n\tpushl $1\n\t"
        "pushl $-1\n\tpushl $-1\n\tpushl $4\n\tpushl $0x417b25e4\n\t"
        "pushl $0x70e01038\n\tpushl $1\n\tpushl $%c4\n\tpushl %%ebx\n\t"
        "call %P2\n\taddl $56, %%esp\n\t" EVENT_PACKET_END
        : : "i"(&FindOrFallback), "i"(&::nfs::str::FormatIgnoringSize),
            "i"(&PostWithFlag_598bb0), "i"(NFS_AT(bss_0091C39C)), "i"(NFS_AT(sharedZeroSentinel)));
}
// Send5 remains below Select4 until the native combined 36-byte cleanup.
void __attribute__((naked, noipa)) SendAndSelectPacket(void*) {
    asm volatile(EVENT_PACKET_BEGIN
        "movl 8(%%ebp), %%ebx\n\tcall %P0\n\t"
        "movl 248(%%eax), %%eax\n\tpushl $0\n\tpushl $0\n\tpushl $1\n\t"
        "pushl $%c3\n\tpushl %%eax\n\tcall %P1\n\t"
        "movl 16(%%ebx), %%eax\n\tpushl $1\n\tpushl $0xde6eff34\n\t"
        "pushl $0x47ff4e7c\n\tpushl %%eax\n\tcall %P2\n\taddl $36, %%esp\n\t"
        EVENT_PACKET_END
        : : "i"(&SingletonAt9b4c08), "i"(&::nfs::sweep17::SendMessage_838360),
            "i"(&SelectChildByKey_524920), "i"(NFS_AT(bss_0091C39C)));
}
#undef EVENT_PACKET_BEGIN
#undef EVENT_PACKET_END

void* Session() {
    return ::nfs::frontend::SingletonAt9b4c08();
}

void* SessionHandle() {
    return At<void*>(Session(), 0xf8);
}

}  // namespace

// 0x0055FA91: the tail three arms jump into, each having pushed its own key.
// The screen is read out of this+0x10 before the table is asked, exactly as
// `mov ebx,[ebx+0x10]` at 0x0055FA91 sits ahead of the call.
void OnlinePlayerOptionsScreen::PostEventFallback(void* self, unsigned key) {
    PostFallbackPacket(self, key);
}

// 0x0055FC2A: the tail keys 0x72619778 and 0x911C0A4B share. The child is
// read once and the null skips only the selection -- the layout runs either
// way (`je 0x55fc3b` at 0x0055FC2F lands on the `push 0x1`).
void OnlinePlayerOptionsScreen::RefreshEventPanel(void* panel) {
    void* const child = At<void*>(panel, 0x2c);
    if (child != nullptr) {
        ::nfs::frontend::SelectInEveryChild_586760(
            child, reinterpret_cast<const void*>(0x249db7b7u));
    }
    ::nfs::sweep22::Relayout_5926b0(panel, 1u);
}

// 0x0055F8FC, and again inside key 0x1CAD26E2 at 0x0055FB99: the block at
// this+0x2C handed back and the slot cleared. A null slot is left alone.
void OnlinePlayerOptionsScreen::ReleaseEventBlock(void* self) {
    void* const block = At<void*>(self, 0x2c);
    if (block == nullptr) {
        return;
    }
    ::nfs::frontend::OwnedDialogSession::Dismiss(block);
    At<void*>(self, 0x2c) = nullptr;
}

// 0x0055FB4E and 0x0055FCBD, and once more at the foot of key 0x97C1B72F.
void OnlinePlayerOptionsScreen::SelectEventDefaultChild(void* self) {
    ::nfs::frontend::SelectChildByKey_524920(
        At<const char*>(self, 0x10),
        reinterpret_cast<const void*>(0x47ff4e7cu),
        reinterpret_cast<const void*>(0xde6eff34u), 1);
}

// 0x0055F920 and 0x0055F970: the same arm twice over, differing in the kind
// word and in the key posted when the send refuses.
void OnlinePlayerOptionsScreen::SendEventPrivateOrPost(
    void* self, unsigned kind, unsigned failure) {
    if (Global<int>(NFS_AT(bss_0091C35C)) == 0) {
        PostEventFallback(self, 0x2106e2feu);
        return;
    }
    if (::nfs::sweep17::SendPrivate_8382b0(
            SessionHandle(), Address(NFS_AT(bss_0091C39C)), kind, Address(
                reinterpret_cast<unsigned>(&OnlinePlayerOptionsScreen::CompletePrivateMessageCallback)),
            self) != 0) {
        return;
    }
    ::nfs::frontend::PostFormatted_5141e0(
        self, failure, Address(NFS_AT(bss_0091C39C)));
}

// Key 0x0A, 0x0055F860. The line is 0x200 bytes and the original clears it in
// the shape MSVC expanded: a leading byte, 0x7F dwords, a word and a byte.
void OnlinePlayerOptionsScreen::PostEventVoiceLine(void* self) {
    char text[0x200];
    text[0] = '\0';
    ::nfs::ZeroWordsBlock(text + 1, 0x7fu);
    const unsigned short zeroWord = 0u;
    __builtin_memcpy(text + 0x1fd, &zeroWord, 2);
    text[0x1ff] = '\0';

    PostVoicePacket(self, text);
}

// Key 0x4FBEE42A, 0x0055FC4D. The walk asks the roster for its length afresh
// at the head and again at the foot of every turn (0x0055FC61 and 0x0055FC9D)
// and takes the singleton afresh at every one of the three sites; the string
// comparison at 0x0055FC8A has its answer thrown away, and the walk stops
// early only on a null element.
void OnlinePlayerOptionsScreen::ScanEventRoster() {
    if (Global<int>(NFS_AT(bss_0091CACC)) != 0) {
        return;
    }

    int index = 0;
    if (static_cast<int>(::nfs::stl::RingPositionOf(
            static_cast<unsigned char*>(
                ::nfs::sweep04::GetSingleton_79a9e0()) + 0x10,
            nullptr)) <= 0) {
        return;
    }

    for (;;) {
        void* const entry = ::nfs::net::ElementAt<0x10u>(
            ::nfs::sweep04::GetSingleton_79a9e0(), index);
        if (entry == nullptr) {
            return;
        }
        ::nfs::str::Compare(
            reinterpret_cast<const char*>(static_cast<unsigned char*>(entry) +
                                          0xc),
            Text(NFS_AT(bss_0091C39C)));
        ++index;
        if (index >= static_cast<int>(::nfs::stl::RingPositionOf(
                         static_cast<unsigned char*>(
                             ::nfs::sweep04::GetSingleton_79a9e0()) + 0x10,
                         nullptr))) {
            return;
        }
    }
}

// Key 0xC98356BA, 0x0055FD73. The summary is copied into 0x0091C340 only when
// one was built: `jne 0x55fe10` at 0x0055FDC3 steps over both the second ask
// and the copy, and still runs the rebuild below them.
void OnlinePlayerOptionsScreen::RefreshEventRecord(void* self) {
    ::nfs::net::ReleaseLocked_78c640(Session());

    if (static_cast<volatile unsigned&>(::nfs::frontend::OnlineContactUiState::RefreshPending()) == 0) {
        return;
    }
    if (At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) < 2) {
        return;
    }

    // Native buffers are distinct and separated by a four-byte gap.
    struct SummaryScratch {
        unsigned char first[kOnlinePlayerSummaryBytes];
        unsigned char gap[4];
        unsigned char second[kOnlinePlayerSummaryBytes];
    } scratch;
    static_assert(offsetof(SummaryScratch, second) == 0x280);

    void* record =
        ::nfs::net::SessionRecordLookup::FindByKey(Session(), Address(NFS_AT(bss_0091C39C)));

    void* summary;
    if (record != nullptr) {
        summary = ::nfs::frontend::BuildRecordSummary_513bc0(
            scratch.first, record);
    } else if (At<unsigned char>(self, 0xf7) == 0) {
        ::nfs::net::RequestCompletionSession::SendPayloadRequest(
            static_cast<::nfs::net::RequestCompletionSession*>(SessionHandle()), Address(NFS_AT(bss_0091C39C)), Address(1u));
        record =
            ::nfs::net::SessionRecordLookup::FindByKey(Session(), Address(NFS_AT(bss_0091C39C)));
        summary = ::nfs::frontend::BuildRecordSummary_513bc0(
            scratch.second, record);
    } else {
        RebuildOptionRows(static_cast<OnlinePlayerOptionsScreen*>(self));
        return;
    }

    PublishOnlinePlayerSummary(summary);

    OnlinePlayerOptionsScreen::RebuildOptionRows(
        static_cast<OnlinePlayerOptionsScreen*>(self));
}

// 0x0055FE17: the foot of key 0xC98356BA, reached whether or not the record
// was refreshed. The registry is read once, above the branch (`mov ecx,
// ds:0x91cadc` at 0x0055FE2D sits between the test and the jump).
void OnlinePlayerOptionsScreen::FinishMessengerEvent(void* self) {
    if (At<unsigned char>(self, 0xe8) == 0) {
        return;
    }

    const unsigned char mode = At<unsigned char>(self, 0xf4);
    void* const registry = NFS_OBJ(publishedFrontendController);
    if (mode != 0) {
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(registry), Address(0x4fbee42au),
            Text(NFS_AT(rdata_0089DDF4)), -1, 0xff);
    } else {
        ::nfs::frontend::ScreenPackageStack::Pop(registry, 1);
    }
    At<unsigned char>(self, 0xe8) = 0;
}

void OnlinePlayerOptionsScreen::DispatchEventBody(
    OnlinePlayerOptionsScreen* self, unsigned key) {
    volatile auto* const obj = self;
    if (key == 0xd15c04ecu) {
        ::nfs::frontend::ScreenPackageStack::Pop(NFS_OBJ(publishedFrontendController), 1);
        return;
    }

    if (Global<char>(NFS_AT(bss_0091D261)) != 0) {
        obj->field_f5 = 1;
    }

    if (key != 0xc98356bau && key != 0xe1fde1d1u && key != 0x4fbee42au &&
        key != 0x7c42d6dbu && obj->field_f5 != 0) {
        return;
    }

    switch (key) {
        case 2u:
            SendEventPrivateOrPost(self, 0u, 0x91070ff2u);
            return;

        case 3u:
            SendEventPrivateOrPost(self, 1u, 0xc744b7abu);
            return;

        case 4u: {
            if (Global<int>(NFS_AT(bss_0091C35C)) != 0) {
                if (::nfs::sweep17::SendPrivate_8382b0(
                        SessionHandle(), Address(NFS_AT(bss_0091C39C)), 3u,
                        Address(reinterpret_cast<unsigned>(&OnlinePlayerOptionsScreen::CompletePlayerRequestCallback)), self) != 0) {
                    return;
                }
                ::nfs::frontend::PostFormatted_5141e0(
                    self, 0x7f1025e7u, Address(NFS_AT(bss_0091C39C)));
                return;
            }

            // 0x0055FA12: the screen's own name resolved and emitted.
            const char* const screen = At<const char*>(self, 0x10);
            auto* const registry = ScreenPackageStack::Current();
            auto* const node = ScreenPackageStack::FindPackage(registry, screen);
            ScreenEventQueue::QueueForPackage(registry, Address(8u), node, -1, 0);
            return;
        }

        case 5u:
            ::nfs::frontend::OnlinePlayerOptionsScreen::RequestPlayerSession(
                static_cast<::nfs::frontend::OnlinePlayerOptionsScreen*>(self));
            return;

        case 6u:
            ReleaseEventBlock(self);
            return;

        case 0x0bu:
            // 0x0055F8CA. `setne al; inc eax` -- the counter becomes two once
            // it is anything but nought, and one otherwise. Then the arm runs
            // off its end into key 7.
            static_cast<volatile int&>(::nfs::frontend::OnlineContactUiState::InvitationMode()) =
                (static_cast<volatile int&>(::nfs::frontend::OnlineContactUiState::InvitationMode()) != 0) ? 2 : 1;
            [[fallthrough]];

        case 7u:
            ::nfs::frontend::ScreenPackageStack::Push(
                NFS_OBJ(publishedFrontendController),
                ::nfs::OpaqueAt<unsigned char>(NFS_AT(rdata_0089F018)), nullptr, nullptr,
                0);
            return;

        case 8u: {
            const int answer = ::nfs::net::RequestCompletionSession::SendCheckedRequest(
                static_cast<::nfs::net::RequestCompletionSession*>(SessionHandle()), Address(NFS_AT(bss_0091C39C)), Address(
                    reinterpret_cast<unsigned>(&OnlinePlayerOptionsScreen::CompletePlayerRequestCallback)),
                self);
            if (answer == 0) {
                ::nfs::frontend::PostFormatted_5141e0(
                    self, 0x78300ebfu, Address(NFS_AT(bss_0091C39C)));
                return;
            }
            if (answer != -5) {
                return;
            }
            PostEventFallback(self, 0xfbe5ad60u);
            return;
        }

        case 9u:
            if (::nfs::net::Request_838280(
                    SessionHandle(), Address(NFS_AT(bss_0091C39C)),
                    Address(reinterpret_cast<unsigned>(&OnlinePlayerOptionsScreen::CompleteDialogRequestCallback)), self) != 0) {
                return;
            }
            ::nfs::frontend::PostFormatted_5141e0(
                self, 0xa33aa702u, Address(NFS_AT(bss_0091C39C)));
            return;

        case 0x0au:
            PostEventVoiceLine(self);
            return;

        case 0x0c407210u:
        case 0x406415e3u:
            ::nfs::frontend::OnlinePlayerOptionsScreen::AdvancePending(
                static_cast<::nfs::frontend::OnlinePlayerOptionsScreen*>(self));
            return;

        case 0x34dc1becu:
        case 0x911ab364u:
            SelectEventDefaultChild(self);
            return;

        case 0x1cad26e2u:
            // 0x0055FB6F. Three bytes have to agree before anything happens:
            // +0xF8 set, +0xF9 clear, +0xFA clear.
            if (obj->field_f8 == 0 ||
                obj->field_f9 != 0 ||
                obj->field_fa != 0) {
                return;
            }
            ReleaseEventBlock(self);
            obj->field_f8 = 0;
            Session();
            ::nfs::net::ShowKeyLine_78cd30(Address(NFS_AT(bss_0091C39C)));
            return;

        case 0x35f8620bu:
            OnlinePlayerOptionsScreen::RebuildOptionRows(
                static_cast<OnlinePlayerOptionsScreen*>(self));
            return;

        case 0x4fbee42au:
            ScanEventRoster();
            obj->field_e8 = 1;
            obj->field_f4 = 1;
            return;

        case 0x72619778u: {
            void* const panel = reinterpret_cast<unsigned char*>(self) + 0x34;
            ::nfs::frontend::DispatchEdgeCode_5a8cb0(panel);
            RefreshEventPanel(panel);
            return;
        }

        case 0x7c42d6dbu:
            if (obj->field_f5 == 0) {
                return;
            }
            obj->field_f5 = 0;
            Notify<0x249db7b7u>(
                reinterpret_cast<unsigned char*>(self) + 0x34);
            return;

        case 0x9803f6e2u:
            ::nfs::frontend::StepListPointer_5a5540(
                reinterpret_cast<unsigned char*>(self) + 0x34);
            return;

        case 0x97c1b72fu:
            // 0x0055FD19. The block slot is dropped without being handed
            // back -- the original writes the nought and makes no call.
            obj->field_fa = 1;
            At<void*>(self, 0x2c) = nullptr;
            SendAndSelectPacket(self);
            return;

        case 0x911c0a4bu: {
            void* const panel = reinterpret_cast<unsigned char*>(self) + 0x34;
            ::nfs::frontend::ScrollNext_5a8c50(panel);
            RefreshEventPanel(panel);
            return;
        }

        case 0xc98356bau:
            RefreshEventRecord(self);
            FinishMessengerEvent(self);
            return;

        case 0xca4cb0ddu:
            ::nfs::frontend::CloseDialog_53f560(self, 1u);
            return;

        case 0xe1fde1d1u:
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), Address(0x7a548b3fu),
                Text(NFS_AT(rdata_0089DDF4)), -1, 0xff);
            obj->field_e8 = 1;
            return;

        default:
            return;
    }
}

}  // namespace nfs::frontend
