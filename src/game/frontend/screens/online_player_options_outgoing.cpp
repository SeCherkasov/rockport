#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::frontend {
void* SingletonAt9b4c08();
void ReportCode_513b50(void* screen, int code);
void NFS_THISCALL PostFormatted_5141e0(void*, unsigned, void*);
void* ShowOneButton_5989b0(unsigned, unsigned, unsigned, unsigned, unsigned,
                          unsigned, unsigned, ...);
}
namespace nfs::shape8 {
template <unsigned Target, unsigned Field>
unsigned NFS_THISCALL CallThenReadField(void* self);
}
namespace nfs::sweep17 {
int SendKeyed_839610(void*, void*, void*, void*);
int SendPrivate_8382b0(void*, void*, unsigned, void*, void*);
}

namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template <class T>
volatile T& Field(void* storage, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(storage) + offset);
}
template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void* Address(unsigned value) {
    return reinterpret_cast<void*>(value);
}

// Only the physical terminal EAX is exposed, without a status interpretation.
// These bridges keep the accepted providers' existing void declarations.
unsigned __attribute__((naked, noipa)) ReportReply(void*, int) {
    asm volatile("jmp %P0" : : "i"(&ReportCode_513b50));
}
unsigned NFS_THISCALL __attribute__((naked, noipa)) PostSentReply(
    void*, unsigned, void*) {
    asm volatile("jmp %P0" : : "i"(&PostFormatted_5141e0));
}
}  // namespace

unsigned OnlinePlayerOptionsScreen::CountOutstandingInvitations() {
    const unsigned sent =
        ::nfs::shape8::CallThenReadField<0x0078c9e0u, 0x958u>(
            SingletonAt9b4c08());
    const unsigned received =
        ::nfs::shape8::CallThenReadField<0x0078c9e0u, 0x964u>(
            SingletonAt9b4c08());
    return sent + received;
}

unsigned OnlinePlayerOptionsScreen::FinishOutgoingRequest(
    unsigned answer, unsigned sentText, bool privateMessage) {
    if (answer == 0) {
        if (privateMessage) {
            static_cast<volatile unsigned&>(::nfs::frontend::OnlineContactUiState::RefreshPending()) = 1;
        }
        return PostSentReply(this, sentText, Address(NFS_AT(bss_0091C39C)));
    }
    const unsigned char suppress = Field<unsigned char>(this, 0xf6);
    if (suppress != 0 && answer == 0xffffff94u) {
        return answer;
    }
    return ReportReply(Field<Pointer>(this, 0x10), std::bit_cast<int>(answer));
}

unsigned OnlinePlayerOptionsScreen::SendInvitationBody(
    OnlinePlayerOptionsScreen* self, void* const volatile* targetIncoming) {
    // Keep the accepted summary-prefix boundary. The transport argument below
    // is a separate late read of the actual incoming word, after all callbacks.
    if (*targetIncoming == Address(NFS_AT(bss_0091C39C))) {
        Global<unsigned char>(NFS_AT(bss_0091C39C) + 15u) = 0;
    }
    const unsigned outstanding = self->CountOutstandingInvitations();
    if (std::bit_cast<int>(outstanding) >= 100) {
        return reinterpret_cast<unsigned>(ShowOneButton_5989b0(
            reinterpret_cast<unsigned>(Field<Pointer>(self, 0x10)),
            NFS_AT(sharedZeroSentinel), 1, 0x417b2601u,
            0x34dc1becu, 0x34dc1becu, 0x6aa4c280u));
    }
    void* const session = SingletonAt9b4c08();
    void* const target = *targetIncoming;
    void* const transport = Field<Pointer>(session, 0xf8);
    const unsigned answer = static_cast<unsigned>(::nfs::sweep17::SendKeyed_839610(
        transport, target, reinterpret_cast<void*>(&OnlinePlayerOptionsScreen::CompleteInvitationCallback), self));
    return self->FinishOutgoingRequest(answer, 0xa948a646u, false);
}

unsigned NFS_THISCALL OnlinePlayerOptionsScreen::SendPrivateMessage(
    OnlinePlayerOptionsScreen* self) {
    void* const transport = Field<Pointer>(SingletonAt9b4c08(), 0xf8);
    const unsigned answer = static_cast<unsigned>(
        ::nfs::sweep17::SendPrivate_8382b0(
            transport, Address(NFS_AT(bss_0091C39C)), 2,
            reinterpret_cast<void*>(&OnlinePlayerOptionsScreen::CompletePrivateMessageCallback), self));
    return self->FinishOutgoingRequest(answer, 0x4b14af4eu, true);
}
}  // namespace nfs::frontend
