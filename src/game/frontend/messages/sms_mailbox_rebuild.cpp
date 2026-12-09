#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/messages/sms_mailbox_detail.h"

#include "core/fill.h"
#include "core/opaque.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void*, const void*);
void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned);
}
namespace nfs::frontend {
unsigned SortSMS(void*, void*);
namespace {
using namespace sms_detail;
struct RecordNode {
    RecordNode* next;
    RecordNode* previous;
    SmsRecord* record;
};
unsigned Count(const void* ring) {
    return stl::RingPositionOf(ring, nullptr);
}
void RefreshHelpScript(SmsMailboxScreen* screen, unsigned groupKey, unsigned scriptKey) {
    const char* const name = static_cast<volatile SmsMailboxScreen*>(screen)->base.packageName;
    if (name == nullptr) return;
    void* const package = ScreenPackageStack::FindCurrentPackage(name);
    if (package == nullptr) return;
    void* const group = FindWidget(package, groupKey);
    if (group == nullptr) return;
    void* const script = static_cast<::nfs::frontend::FEObject*>(group)->FindScript(reinterpret_cast<const void*>(scriptKey));
    if (script == nullptr) return;
    static_cast<::nfs::frontend::FEObject*>(group)->MakeScriptCurrent(script, 0);
    At<unsigned>(script, 0x10) = 0;
}
}
using namespace sms_detail;
struct SmsMailboxScreen::RecordRing {
    SmsMailboxScreen* screen;
    RecordNode head;
    bool credited = true;
};
void SmsMailboxScreen::ReleaseRing(void* payload) {
    auto& state = *static_cast<RecordRing*>(payload);
    while (state.head.next != &state.head) {
        RecordNode* const node = state.head.next;
        RecordNode* const following = node->next;
        RecordNode* const previous = node->previous;
        previous->next = following;
        following->previous = previous;
        memory::runtime::Release(node);
    }
    state.credited = false;
}
void SmsMailboxScreen::RebuildBody(void* payload) {
    auto& state = *static_cast<RecordRing*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(screen);
    for (int index = 149; index >= 0; --index) {
        // Current() deliberately re-reads the selected profile each turn.
        SmsRecord* const record = SmsInbox::Current().Find(static_cast<unsigned>(index));
        if (At<unsigned char>(record, 0) == 0xff ||
            (At<unsigned char>(record, 1) & 6u) == 0) continue;
        auto* const node = static_cast<RecordNode*>(memory::runtime::Allocate(0xc));
        if (node != nullptr) node->record = record;
        RecordNode* const tail = state.head.previous;
        tail->next = node;
        state.head.previous = node;
        // Native writes through null on exhausted allocation, without a new policy.
        RecordNode* const placed = Opaque(node);
        placed->previous = tail;
        placed->next = &state.head;
    }
    using Sort = void NFS_THISCALL(void*, unsigned (*)(void*, void*));
    CodeAt<Sort>(0x00462830u)(&state.head, &SortSMS);
    bool careerUnread = false;
    bool otherUnread = false;
    int index = 0;
    if (static_cast<int>(Count(&state.head)) > 0) {
        do {
            auto* const node = static_cast<RecordNode*>(
                stl::RingNodeAt_45d380(&state.head, static_cast<unsigned>(index)));
            SmsRecord* const record = node->record;
            if ((At<unsigned char>(record, 1) & 2u) != 0) {
                if (record->ShouldDisplay() != 0) careerUnread = true;
                else otherUnread = true;
            }
            const bool career = fields->careerCategory != 0;
            const bool belongs = record->ShouldDisplay() != 0;
            if (career == belongs) {
                SmsRecord* volatile recordCell = record;
                screen->AppendRecord(recordCell);
            }
            ++index;
        } while (index < static_cast<int>(Count(&state.head)));
    }
    screen->UpdateCategoryHelp(careerUnread, otherUnread);
    screen->RestoreSelection();
    ReleaseRing(payload);
}
void SmsMailboxScreen::Rebuild() {
    messages.ClearData();
    RecordRing state{this, {}};
    state.head.next = &state.head;
    state.head.previous = &state.head;
    platform::RunWithRuntimeCleanup(RebuildBody, ReleaseRing, &state);
}
void SmsMailboxScreen::UpdateCategoryHelp(bool careerUnread, bool otherUnread) {
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(this);
    // Native holds category across both lookups, but re-reads the package name.
    const bool career = fields->careerCategory != 0;
    SelectScript(fields->base.packageName, 0x19161cccu,
                 career ? (careerUnread ? 0x249db7b7u : 0x0016a259u)
                        : (careerUnread ? 0x001ca7c0u : 0x0016a259u));
    SelectScript(fields->base.packageName, 0x0d6fd6f9u,
                 career ? (otherUnread ? 0x001ca7c0u : 0x0016a259u)
                        : (otherUnread ? 0x249db7b7u : 0x0016a259u));
}
void SmsMailboxScreen::RestoreSelection() {
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(this);
    int chosen = 0;
    int index = 0;
    if (static_cast<int>(Count(&messages.data)) > 0) {
        do {
            auto* const row = static_cast<SmsMailboxRow*>(messages.DatumAt(index));
            const bool career = fields->careerCategory != 0;
            const unsigned char recordId = At<unsigned char>(row->textOrRecord, 0);
            const unsigned char wanted = career ? fields->selectedCareer : fields->selectedOther;
            if (recordId == wanted) chosen = index;
            ++index;
        } while (index < static_cast<int>(Count(&messages.data)));
    }
    messages.ScrollToIndex(chosen);
    void* const selected = fields->messages.selected;
    PublishSelected(selected != nullptr ? At<SmsRecord*>(selected, 0x18) : nullptr);
    using Refresh = void NFS_THISCALL(void*);
    const auto* const table = reinterpret_cast<Refresh* const*>(fields->messages.table);
    table[2](&messages);
}
void SmsMailboxScreen::ToggleCategory() {
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(this);
    fields->careerCategory = fields->careerCategory == 0;
    Rebuild();
}
void SmsMailboxScreen::RefreshHelp() {
    messages.Refresh();
    auto* const fields = static_cast<volatile SmsMailboxScreen*>(this);
    if (fields->careerCategory != 0) {
        RefreshHelpScript(this, 0x4a2eebc8u, 0x001b20c2u);
        RefreshHelpScript(this, 0x8a6ad1c1u, 0x249db7b7u);
        RefreshHelpScript(this, 0x8f2fad70u, 0x7ab5521au);
    } else {
        RefreshHelpScript(this, 0x4a2eebc8u, 0x001b20c3u);
        RefreshHelpScript(this, 0x8a6ad1c1u, 0x7ab5521au);
        RefreshHelpScript(this, 0x8f2fad70u, 0x249db7b7u);
    }
    if (static_cast<int>(Count(&messages.data)) <= 0)
        RefreshHelpScript(this, 0x07890734u, 0x0016a259u);
}

}  // namespace nfs::frontend
