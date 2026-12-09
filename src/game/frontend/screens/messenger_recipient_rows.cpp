#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/messenger_recipient_screen.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/selected_identity_storage.h"

#include <bit>
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int Compare(const char*, const char*);
char* Copy(char*, const char*);
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashUpperUnsigned(const char*);
}
namespace nfs::frontend {
void* SingletonAt9b4c08();
char* EntryOfContainer_8370c0(void*, int);
bool NFS_THISCALL ResetToFirst_59b710(void*, unsigned char);
void MarkSubtree(void*);
namespace {
template <class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
using StoreCaption = int(const char*, unsigned, const char*, ...);

// Only the observed package-element prefix, with borrowed child links.
struct __attribute__((may_alias)) RecipientWidget {
    OptionWidget element;
    unsigned flags;
    unsigned char unk_20[0x40];
    int childCount;
    void* children;
};
static_assert(offsetof(RecipientWidget, flags) == 0x1c);
static_assert(offsetof(RecipientWidget, childCount) == 0x60);
static_assert(offsetof(RecipientWidget, children) == 0x64);

char* RecipientName(int index) {
    // The singleton and container are both asked again for every index.
    void* const source = SingletonAt9b4c08();
    return EntryOfContainer_8370c0(At<void*>(source, 0xf8), index);
}
int CountRecipients() {
    unsigned count = 0;
    while (RecipientName(std::bit_cast<int>(count)) != nullptr) ++count;
    return std::bit_cast<int>(count);
}
void HideWidget(void* widget) {
    if (widget == nullptr) return;
    auto* const fields = static_cast<volatile RecipientWidget*>(widget);
    const unsigned flags = fields->flags;
    const unsigned kind = fields->element.kind;
    fields->flags = flags | 0x02400001u;
    if (kind != 5) return;
    void* child = fields->children;
    int remaining = fields->childCount;
    if (remaining <= 0) return;
    do {
        MarkSubtree(child);
        child = At<void*>(child, 4);
        --remaining;
    } while (remaining != 0);
}
}
MessengerRecipientDatum* MessengerRecipientDatum::Allocate() {
    auto* datum = static_cast<MessengerRecipientDatum*>(
        ::nfs::memory::runtime::Allocate(sizeof(MessengerRecipientDatum)));
    if (datum != nullptr) {
        auto* const fields = static_cast<volatile MessengerRecipientDatum*>(datum);
        fields->text.columns.next = &datum->text.columns;
        fields->text.columns.previous = &datum->text.columns;
        fields->ordinal = 0;
        fields->text.enabled = 1;
        fields->text.table = NFS_AT(rdata_0089E29C);
    }
    return Opaque(datum);
}
void MessengerRecipientScreen::BuildVisibleRows() {
    int remaining = CountRecipients();
    if (remaining >= 8) remaining = 8;
    if (remaining <= 0) return;
    unsigned number = 1;
    OptionRows widgets(this);
    do {
        OptionRow* const row = OptionRow::Allocate();
        auto* const caption = static_cast<OptionWidget*>(widgets.FindInlineNumberedWidget(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089DB94)), number, 0x20));
        void* const text = caption != nullptr && static_cast<volatile OptionWidget*>(caption)->kind == 2
            ? caption : nullptr;
        OptionRow::AppendWidget(row, text, true);
        void* const mouse = widgets.FindInlineNumberedWidget(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089E16C)), number, 0x20);
        static_cast<volatile OptionRow*>(row)->mouseWidget = mouse;
        recipients.AdoptRow(row);
        ++number;
        --remaining;
    } while (remaining != 0);
}
void MessengerRecipientScreen::AppendRecipient(const char* name) {
    auto* const fields = static_cast<volatile MessengerRecipientScreen*>(this);
    MessengerRecipientDatum* const datum = MessengerRecipientDatum::Allocate();
    char label[0x20];
    str::FormatIgnoringSize(label, 0x20,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089DB94)),
        static_cast<unsigned>(fields->recipientCount) + 1u);
    const char* const package = fields->base.packageName;
    const unsigned key = str::HashUpperUnsigned(label);
    ::nfs::frontend::FormatPackageText(package, key,
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), name);
    OptionTextDatum::AppendColumn(datum, name);
    static_cast<volatile MessengerRecipientDatum*>(datum)->ordinal =
        static_cast<unsigned>(fields->recipientCount);
    str::Copy(reinterpret_cast<char*>(reinterpret_cast<unsigned>(datum) + 0x18u), name);
    recipients.AppendDatum(datum);
    recipients.EnableDatum(datum);
    fields->recipientCount = std::bit_cast<int>(static_cast<unsigned>(fields->recipientCount) + 1u);
}
void MessengerRecipientScreen::HideUnusedRows() {
    // 540B17..20 asks the count once. Callbacks inside this loop do not
    // re-evaluate it; only the local row number controls the remaining walk.
    const int count = static_cast<volatile MessengerRecipientScreen*>(this)->recipientCount;
    if (count >= 8) return;
    OptionRows widgets(this);
    for (int row = count + 1; row < 9; ++row) {
        HideWidget(widgets.FindInlineNumberedWidget(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089E2AC)),
            static_cast<unsigned>(row), 0x20));
    }
}
void MessengerRecipientScreen::SettleRecipients() {
    auto* const fields = static_cast<volatile MessengerRecipientScreen*>(this);
    if (fields->recipientCount != 0) {
        ResetToFirst_59b710(&recipients, 1);
        OptionRow* const row = fields->recipients.selectedRow;
        if (row != nullptr) row->SelectScript(0x249db7b7u);
    }
    recipients.RefreshLayout(1);
}
void MessengerRecipientScreen::RebuildRecipients() {
    recipients.DropData();
    auto* const fields = static_cast<volatile MessengerRecipientScreen*>(this);
    fields->recipientCount = 0;
    unsigned offset = 0;
    const int total = CountRecipients();
    while (fields->recipientCount < total) {
        const int index = std::bit_cast<int>(static_cast<unsigned>(fields->firstRecipient) + offset);
        char* const name = RecipientName(index);
        if (name == nullptr) break;
        void* const user = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
        const char* const ownName = ::nfs::frontend::SelectedIdentityStorage(
            reinterpret_cast<void*>(reinterpret_cast<unsigned>(user) + 0x134u));
        if (str::Compare(name, ownName) != 0) AppendRecipient(name);
        ++offset;
    }
    HideUnusedRows();
    SettleRecipients();
}
}  // namespace nfs::frontend
