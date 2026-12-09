#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/country_catalog.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/settings/online_profile_settings_row.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned Length(const char* text);
}

namespace nfs::frontend {
void* NFS_THISCALL MemberFor_56e320(void* member);
void* NFS_THISCALL MemberFor_56e360(void* member);
void NFS_THISCALL FormatDate_574ed0(void* row);

namespace {
constexpr unsigned kDirtyText = 0x00400000u;
constexpr unsigned kBlankText = 0xbb298a80u;
constexpr unsigned kDecrease = 0x9120409eu;
constexpr unsigned kIncrease = 0xb5971bf1u;

struct __attribute__((may_alias)) ProfileDraft {
    unsigned char unk_00[0x3c];
    char text3c[0x40];
    unsigned char field7c[0x20];
    unsigned char field9c[0x20];
    unsigned char unk_bc[0x40];
    char textFc[0x40];
    unsigned nameIndex;
    unsigned birthday;
    unsigned unk_144;
    unsigned unk_148;
    unsigned char field14c;
    unsigned char field14d;
};
static_assert(offsetof(ProfileDraft, text3c) == 0x3c);
static_assert(offsetof(ProfileDraft, field7c) == 0x7c);
static_assert(offsetof(ProfileDraft, field9c) == 0x9c);
static_assert(offsetof(ProfileDraft, textFc) == 0xfc);
static_assert(offsetof(ProfileDraft, nameIndex) == 0x13c);
static_assert(offsetof(ProfileDraft, birthday) == 0x140);
static_assert(offsetof(ProfileDraft, field14c) == 0x14c);
static_assert(offsetof(ProfileDraft, field14d) == 0x14d);

struct __attribute__((may_alias)) ProfileOwner {
    unsigned char unk_00[0x12c];
    unsigned flags;
    unsigned char unk_130[4];
    unsigned char member[0xd];
    unsigned char field141;
    unsigned char unk_142[0x26];
    unsigned mode;
};
static_assert(offsetof(ProfileOwner, flags) == 0x12c);
static_assert(offsetof(ProfileOwner, member) == 0x134);
static_assert(offsetof(ProfileOwner, field141) == 0x141);
static_assert(offsetof(ProfileOwner, mode) == 0x168);

struct __attribute__((may_alias)) ProfileRowLabel {
    unsigned table;
    unsigned char unk_04[0x18];
    unsigned flags;
    unsigned char unk_20[0x40];
    unsigned textHash;
};
static_assert(offsetof(ProfileRowLabel, flags) == 0x1c);
static_assert(offsetof(ProfileRowLabel, textHash) == 0x60);

using KeyCallback = void NFS_THISCALL(void*, unsigned);
using DrawCallback = unsigned NFS_THISCALL(void*);
struct RowCallbacks {
    void* unk_00[3];
    DrawCallback* draw;
    void* unk_10[10];
    KeyCallback* accept;
};
static_assert(offsetof(RowCallbacks, draw) == 0xc);
static_assert(offsetof(RowCallbacks, accept) == 0x38);

ProfileDraft* CurrentDraft() {
    return *reinterpret_cast<ProfileDraft* volatile*>(NFS_AT(bss_0091CA68));
}

ProfileOwner* CurrentOwner() {
    return *reinterpret_cast<ProfileOwner* volatile*>(NFS_AT(bss_0091CF90));
}

// The accepted listener is void; retain only the physical terminal EAX here.
unsigned PublishLabel(volatile ProfileRowLabel* label, unsigned hash,
                      unsigned opaqueEax, bool flagsReply, bool hashFirst = false) {
    if (label == nullptr) {
        return opaqueEax;
    }
    if (hashFirst) {
        label->textHash = hash;
        label->flags = label->flags | kDirtyText;
    } else {
        label->flags = label->flags | kDirtyText;
        label->textHash = hash;
    }
    void* const listener = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091DD08));
    if (listener != nullptr) {
        using Notify = void NFS_THISCALL(void*, volatile ProfileRowLabel*);
        auto* const table = *reinterpret_cast<Notify***>(listener);
        table[0](listener, label);
        asm volatile("" : "=a"(opaqueEax) : : "memory");
    }
    const unsigned flags = (label->flags & ~2u) | kDirtyText;
    label->flags = flags;
    return flagsReply ? flags : opaqueEax;
}

volatile ProfileRowLabel* Secondary(OnlineProfileSettingsRow* self) {
    return static_cast<ProfileRowLabel*>(
        static_cast<volatile OnlineProfileSettingsRow*>(self)->row.secondaryElement);
}

void* MutableLabel(volatile ProfileRowLabel* label) {
    return const_cast<ProfileRowLabel*>(label);
}

const char* TextFormat() {
    return reinterpret_cast<const char*>(NFS_AT(singleStringFormat));
}

const char* PresenceFormat() {
    return reinterpret_cast<const char*>(NFS_AT(rdata_0089C69C));
}
}  // namespace

unsigned OnlineProfileSettingsRow::PublishTitleOpaque(unsigned title,
                                                      unsigned incomingEax) {
    auto* const label = static_cast<ProfileRowLabel*>(
        static_cast<volatile OnlineProfileSettingsRow*>(this)->row.primaryElement);
    return PublishLabel(label, title, incomingEax, false);
}

unsigned OnlineProfileSettingsRow::DrawTitleOpaque(unsigned title,
                                                   unsigned incomingEax) {
    return PublishTitleOpaque(title, incomingEax);
}

unsigned OnlineProfileSettingsRow::DrawProfileText(OnlineProfileText field) {
    const bool first = field == OnlineProfileText::Field3c;
    PublishTitleOpaque(first ? 0x65929d97u : 0x0020747cu, 0u);
    ProfileDraft* const draft = CurrentDraft();
    char* const text = first ? draft->text3c : draft->textFc;
    const char initial = *reinterpret_cast<volatile char*>(text);
    auto* const label = Secondary(this);
    if (initial == '\0') {
        return PublishLabel(label, kBlankText, reinterpret_cast<unsigned>(text), true);
    }
    return static_cast<unsigned>(::nfs::frontend::FEString::Format(MutableLabel(label), TextFormat(), text));
}

unsigned OnlineProfileSettingsRow::DrawPresenceOpaque(OnlineProfilePresence field,
                                                       unsigned incomingEax) {
    const bool first = field == OnlineProfilePresence::Field7c;
    unsigned opaqueEax = PublishTitleOpaque(first ? 0x0903e809u : 0x99659496u,
                                           incomingEax);
    auto* const draft = static_cast<volatile ProfileDraft*>(CurrentDraft());
    const unsigned char present = first ? draft->field7c[0] : draft->field9c[0];
    opaqueEax = (opaqueEax & 0xffffff00u) | present;
    auto* const label = Secondary(this);
    if (present == 0u) {
        return PublishLabel(label, kBlankText, opaqueEax, false);
    }
    return static_cast<unsigned>(::nfs::frontend::FEString::Format(MutableLabel(label), PresenceFormat()));
}

unsigned OnlineProfileSettingsRow::DrawOwnedText() {
    PublishTitleOpaque(0x05b2b70fu, 0u);
    const char* const text =
        reinterpret_cast<volatile OnlineProfileOwnedTextRow*>(this)->text;
    if (text != nullptr && *reinterpret_cast<const volatile char*>(text) == '\0') {
        return PublishLabel(Secondary(this), kBlankText, reinterpret_cast<unsigned>(text), true);
    }
    return static_cast<unsigned>(::nfs::frontend::FEString::Format(MutableLabel(Secondary(this)), TextFormat(), text));
}

unsigned OnlineProfileSettingsRow::DrawMemberText() {
    PublishTitleOpaque(0x6b6538a1u, 0u);
    const unsigned length = str::Length(static_cast<const char*>(
        MemberFor_56e320(CurrentOwner()->member)));
    if (length == 0u) {
        return PublishLabel(Secondary(this), kBlankText, length, true);
    }
    ProfileOwner* const owner = CurrentOwner();
    auto* const heldLabel = Secondary(this);
    const char* const text = static_cast<const char*>(MemberFor_56e320(owner->member));
    return static_cast<unsigned>(::nfs::frontend::FEString::Format(MutableLabel(heldLabel), text));
}

unsigned OnlineProfileSettingsRow::DrawMemberPresence() {
    PublishTitleOpaque(0xb34ab032u, 0u);
    const unsigned length = str::Length(static_cast<const char*>(
        MemberFor_56e360(CurrentOwner()->member)));
    auto* const label = Secondary(this);
    if (length == 0u) {
        return PublishLabel(label, kBlankText, length, true);
    }
    return static_cast<unsigned>(::nfs::frontend::FEString::Format(MutableLabel(label), PresenceFormat()));
}

unsigned OnlineProfileSettingsRow::DrawBirthday() {
    PublishTitleOpaque(0x1492d7beu, 0u);
    const unsigned value = static_cast<volatile ProfileDraft*>(CurrentDraft())->birthday;
    if (value == 0u) {
        return PublishLabel(Secondary(this), kBlankText, value, false);
    }
    FormatDate_574ed0(this);
    unsigned opaqueEax;
    asm volatile("" : "=a"(opaqueEax) : : "memory");
    return opaqueEax;
}

unsigned OnlineProfileSettingsRow::DrawIndexedName() {
    PublishTitleOpaque(0xf7b1f3f3u, 0u);
    const unsigned index = static_cast<volatile ProfileDraft*>(CurrentDraft())->nameIndex;
    auto* const heldLabel = Secondary(this);
    unsigned hash = kBlankText;
    unsigned opaqueEax = index;
    if (index != 0xffffffffu) {
        hash = CountryCatalog::TextKey(index);
        opaqueEax = hash;
    }
    return PublishLabel(heldLabel, hash, opaqueEax, false, true);
}

unsigned OnlineProfileSettingsRow::AcceptAndRedraw(unsigned key) {
    auto* const fields = static_cast<volatile OnlineProfileSettingsRow*>(this);
    auto* const heldTable = reinterpret_cast<RowCallbacks*>(fields->row.table);
    fields->row.accepted = 1u;
    heldTable->accept(this, key);
    auto* const freshTable = reinterpret_cast<RowCallbacks*>(fields->row.table);
    return freshTable->draw(this);
}

unsigned OnlineProfileSettingsRow::ToggleFlag(OnlineProfileFlag field, unsigned key) {
    if (key == kDecrease || key == kIncrease) {
        if (field == OnlineProfileFlag::OwnerField141) {
            auto* const owner = static_cast<volatile ProfileOwner*>(CurrentOwner());
            owner->field141 = owner->field141 == 0u ? 1u : 0u;
        } else {
            auto* const draft = static_cast<volatile ProfileDraft*>(CurrentDraft());
            volatile unsigned char& flag = field == OnlineProfileFlag::Field14c
                ? draft->field14c : draft->field14d;
            flag = flag == 0u ? 1u : 0u;
        }
    }
    return AcceptAndRedraw(key);
}

unsigned OnlineProfilePreferences::ApplyModeMessage(unsigned kind, unsigned mode,
                                                    unsigned incomingEax) {
    if (kind != 0x0c407210u) {
        return incomingEax;
    }
    static_cast<volatile ProfileOwner*>(CurrentOwner())->mode = mode;
    auto* const freshOwner = static_cast<volatile ProfileOwner*>(CurrentOwner());
    const unsigned flags = freshOwner->flags;
    freshOwner->field141 = static_cast<unsigned char>(~(flags >> 6) & 1u);
    return reinterpret_cast<unsigned>(const_cast<ProfileOwner*>(freshOwner));
}
}  // namespace nfs::frontend
