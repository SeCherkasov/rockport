#include "game/frontend/online/online_contact_ui_state.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/online/ea_messenger.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str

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



using EntryFn = void* NFS_THISCALL(void* widget, unsigned key);

using CurrentFn = void NFS_THISCALL(void* widget, void* entry, char force);

using HashFn = unsigned(const char* text);

using HashFormatFn = unsigned(const char* format, ...);

using SetFn = void(const char* screen, unsigned widget, unsigned value);


using RosterFn = void*();

using TakenFn = char NFS_THISCALL(void* roster, const char* name);

constexpr unsigned kChallengeSent = 0x04u / 4u;   // record+0x04
constexpr unsigned kChallengeFlag = 0x08u / 4u;   // record+0x08
constexpr unsigned kAnyChallenge  = 0x18u / 4u;   // record+0x18
constexpr unsigned kFriend        = 0x1cu / 4u;   // record+0x1C
constexpr unsigned kFriendSent    = 0x20u / 4u;   // record+0x20
constexpr unsigned kGroupFlag     = 0x28u / 4u;   // record+0x28
constexpr unsigned kBlocked       = 0x30u / 4u;   // record+0x30
constexpr unsigned kVoiceAllowed  = 0x3cu / 4u;   // record+0x3C
constexpr unsigned kMail          = 0x48u / 4u;   // record+0x48
constexpr unsigned kBits          = 0x50u / 4u;   // record+0x50
constexpr unsigned kName          = 0x5cu / 4u;   // record+0x5C, a text buffer

void SelectAndClear(const char* screen, unsigned widget, unsigned key) {
    if (screen == nullptr) {
        return;
    }
    void* const owner = ScreenPackageStack::FindCurrentPackage(screen);
    if (owner == nullptr) {
        return;
    }
    void* const found = static_cast<FEPackage*>(owner)->FindObjectByHash(widget);
    if (found == nullptr) {
        return;
    }
    void* const entry = static_cast<::nfs::frontend::FEObject*>(found)->FindScript(reinterpret_cast<const void*>(key));
    if (entry == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(found)->MakeScriptCurrent(entry, 0);
    At<unsigned>(entry, 0x10) = 0u;
}

void PublishText(void* self, unsigned widget, const char* text) {
    const char* const screen = At<const char*>(self, 0x10);
    ::nfs::CodeAt<SetFn>(0x00527ee0u)(
        screen, widget, ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text));
}

}  // namespace

void OnlineEAMessenger::PublishStatus(volatile unsigned& index, const volatile OptionSessionSummary& record) {
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);
    void* const self = this;

    const int row = __builtin_bit_cast(int, index + 1u);

    const unsigned statusA = ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E21C)), row);   // "STATUS_%dA"
    const unsigned status = ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089DD60)), row);   // "STATUS_%d"
    const unsigned groupFlag = ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E20C)), row);   // "GROUP_FLAG_%d"

    SelectAndClear(fields->base.packageName, statusA, 0x0016a259u);
    SelectAndClear(fields->base.packageName, status, 0x0016a259u);
    SelectAndClear(fields->base.packageName, groupFlag, 0x0016a259u);

    // 0x0053EEFE: the gamertag lives in the record, and an empty one is a row
    // that carries nothing.
    const char* const name =
        reinterpret_cast<const char*>(const_cast<const unsigned*>(&record.words[kName]));
    const bool emptyName = *reinterpret_cast<const volatile char*>(name) == '\0';
    // Native 53EF09 clears the physical index byte even on the empty arm.
    // Keep the name test held across this potentially aliased publication.
    reinterpret_cast<volatile unsigned char&>(index) = 0;
    if (emptyName) {
        return;
    }

    bool published = false;   // `bl`

    if (record.words[kGroupFlag] != 0u) {
        SelectAndClear(fields->base.packageName, groupFlag, 0x001ca7c0u);
    }

    if (record.words[kFriendSent] != 0u) {
        // "OL_FRIEND_SENT"
        PublishText(self, status, reinterpret_cast<const char*>(NFS_AT(rdata_0089E1FC)));
        published = true;
    }

    if (record.words[kMail] != 0u) {
        // "OL_MAIL"
        PublishText(self, status, reinterpret_cast<const char*>(NFS_AT(rdata_0089E1F4)));
        published = true;
        fields->hasMail = 1u;
    }

    if (record.words[kFriend] != 0u) {
        // "OL_FRIEND"
        PublishText(self, status, reinterpret_cast<const char*>(NFS_AT(rdata_0089E1E8)));
        published = true;
    }

    if (record.words[kAnyChallenge] != 0u) {
        if (record.words[kChallengeFlag] != 0u ||
            (record.words[kBits] & 0x20000u) != 0u) {
            // "OL_CHALLENGE_SENT"
            PublishText(self, status,
                        reinterpret_cast<const char*>(NFS_AT(rdata_0089E1D4)));
            published = true;
        }
    }

    void* const profile = NFS_OBJ(bss_0091CF90, .field_00);
    if (At<unsigned char>(profile, 0x176) == 0u &&
        record.words[kAnyChallenge] != 0u) {
        if (record.words[kChallengeSent] != 0u) {
            // "OL_CHALLENGE"
            PublishText(self, status,
                        reinterpret_cast<const char*>(NFS_AT(rdata_0089E1C4)));
            published = true;
            fields->hasChallenge = 1u;
        }
        if ((record.words[kBits] & 0x400000u) != 0u) {
            // "OL_CHALLENGE" again -- the same text under a different reason,
            // and the original writes it out twice as well.
            PublishText(self, status,
                        reinterpret_cast<const char*>(NFS_AT(rdata_0089E1C4)));
            published = true;
            fields->hasChallenge = 1u;
        }
        if (::nfs::frontend::OnlineContactUiState::InvitationMode() == 2) {
            void* const roster = ::nfs::Named<RosterFn>(&::nfs::frontend::SingletonAt9b4c08)();
            if (::nfs::CodeAt<TakenFn>(0x0078c900u)(roster, name) != 0) {
                // "OL_VOICE_REQUEST", and into the other widget of the pair.
                // `published` is deliberately left alone here.
                PublishText(self, statusA,
                            reinterpret_cast<const char*>(NFS_AT(rdata_0089E1B0)));
                reinterpret_cast<volatile unsigned char&>(index) = 1;
                fields->hasChallenge = 1u;
            }
        }
    } else if (record.words[kChallengeSent] != 0u ||
               (record.words[kBits] & 0x400000u) != 0u) {
        if (NFS_OBJ(bss_0091C358) != 0u) {
            // "OL_CHALLENGE"
            PublishText(self, status,
                        reinterpret_cast<const char*>(NFS_AT(rdata_0089E1C4)));
            published = true;
            fields->hasChallenge = 1u;
        }
    }

    if (record.words[kBlocked] != 0u) {
        // "OL_BLOCKED"
        PublishText(self, status, reinterpret_cast<const char*>(NFS_AT(rdata_0089E1A4)));
        published = true;
    }

    if (*reinterpret_cast<const volatile unsigned char*>(&index) != 0 && record.words[kVoiceAllowed] != 0u) {
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(fields->base.packageName, statusA, 0x001ca7c0u, 1u);
    }

    if (published) {
        SelectAndClear(fields->base.packageName, status, 0x001ca7c0u);
    }

}
} // namespace nfs::frontend
