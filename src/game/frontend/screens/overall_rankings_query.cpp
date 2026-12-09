#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/frontend/screens/overall_rankings_screen.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::sweep13 { void* GetSingleton_799f50(); }
namespace nfs::frontend {
unsigned FindOrFallback(unsigned);
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
// Preserve the old plain word view of this protocol. Other owner operations
// retain their existing volatile reads. Cell2E4 remains a count/pointer overlap.
template<class T> T& Plain(volatile T& value) { return const_cast<T&>(value); }
int& Counter(volatile unsigned& value) {
    return *reinterpret_cast<int*>(const_cast<unsigned*>(&value));
}
using AskPointerFn = void*();
using AskEntryFn = void* NFS_THISCALL(void*, unsigned, int, int);
using DecodeFn = int(const void*, void*, unsigned, const char*);
using SetFieldFn = int(void*, unsigned, const char*, ...);
using PublishTextFn = int (void*, unsigned, const char*);
inline void PublishText(void* screen, unsigned field, const char* text) {
    ::nfs::frontend::FormatPackageText(screen, field, text);
}

inline const char* LocalText(unsigned key) {
    return reinterpret_cast<const char*>(::nfs::frontend::FindOrFallback(
        key));
}

}  // namespace

struct OverallRankingsScreen::QueryPublication {
    OverallRankingsScreen* self;
    unsigned char* row;
    unsigned char* last;
    void* table;
    void CountRows();
    void PublishSelectedEntry();
};
void OverallRankingsScreen::QueryPublication::CountRows() {
    for (int taken = 0; taken < 0xf; ++taken) {
        void* const entry = ::nfs::CodeAt<AskEntryFn>(0x007935b0u)(
            table, At<unsigned>(self, 0x34), 0,
            static_cast<int>(Plain(self->firstRow)) + taken - 1);
        if (entry == nullptr) {
            break;
        }
        At<unsigned>(row, 0x00) = 0;
        At<unsigned>(row, 0x04) = 0;
        At<unsigned>(row, 0x08) = 0;
        At<unsigned>(row, 0x0c) = 0;
        At<unsigned>(row, 0x10) = 0;
        At<unsigned>(row, 0x14) = 0;
        At<unsigned>(row, 0x18) = 0;
        ::nfs::CodeAt<DecodeFn>(0x0083b8a0u)(Byte(entry, 0x1c), row, 0x1c,
                                             Text(NFS_AT(longListFilterFormat)));
        At<unsigned>(self, 0x2e4) = At<unsigned>(self, 0x2e4) + 1;
    }
}
void OverallRankingsScreen::QueryPublication::PublishSelectedEntry() {
    void* const entry = ::nfs::CodeAt<AskEntryFn>(0x007935b0u)(
        table, At<unsigned>(self, 0x34), 1, 0);
    At<unsigned>(last, 0x00) = 0;
    At<unsigned>(last, 0x04) = 0;
    At<unsigned>(last, 0x08) = 0;
    At<unsigned>(last, 0x0c) = 0;
    At<unsigned>(last, 0x10) = 0;
    At<unsigned>(last, 0x14) = 0;
    At<unsigned>(last, 0x18) = 0;
    if (entry != nullptr) {
        ::nfs::CodeAt<DecodeFn>(0x0083b8a0u)(Byte(entry, 0x1c), last, 0x1c,
                                             Text(NFS_AT(longListFilterFormat)));
        ::nfs::frontend::FormatPackageText(const_cast<char*>(self->base.packageName),
                                               0x0e01061fu, Text(NFS_AT(rdata_0089D748, 0x1c)),
                                               At<unsigned>(entry, 4));
        ::nfs::frontend::FormatPackageText(
            const_cast<char*>(self->base.packageName), 0x92d8775bu,
            static_cast<const char*>(Byte(entry, 0xc)));
        ::nfs::frontend::FormatPackageText(const_cast<char*>(self->base.packageName),
                                               0x72346254u, Text(NFS_AT(rdata_0089D748, 0x1c)),
                                               At<unsigned>(entry, 0));
    } else {
        ::nfs::frontend::FormatPackageText(const_cast<char*>(self->base.packageName),
                                               0x0e01061fu, Text(NFS_AT(rdata_0089C320, 0x8)));
        void* const field = ::nfs::frontend::SelectedIdentityStorage(
            Byte(Global<void*>(NFS_AT(bss_0091CF90)), 0x134));
        ::nfs::frontend::FormatPackageText(
            const_cast<char*>(self->base.packageName), 0x92d8775bu,
            static_cast<const char*>(field));
        ::nfs::frontend::FormatPackageText(const_cast<char*>(self->base.packageName),
                                               0x72346254u, Text(NFS_AT(rdata_0089C2BC, 0x14)),
                                               0);
    }
}

// The two seven-word buffers remain in the canonical frame across all providers
// and publications. Only the two original algorithm phases borrow them.
int NFS_THISCALL OverallRankingsScreen::RefreshSlotRows(OverallRankingsScreen* self, int /*ignored*/) {
    // Two records of 0x1C bytes, each zeroed a word at a time before the
    // reader below fills it.
    unsigned char row[0x1c];
    unsigned char last[0x1c];
    void* const table = ::nfs::Named<AskPointerFn>(&::nfs::sweep13::GetSingleton_799f50)();
    At<unsigned>(self, 0x2e4) = 0;
    if (Plain(self->sessionSlot) == -1) {
        return 0;
    }
    Plain(self->firstRow) = 1;
    Plain(self->selectedRow) = 1;
    QueryPublication publication{self, row, last, table};
    publication.CountRows();
    publication.PublishSelectedEntry();
    ::nfs::frontend::OverallRankingsScreen::PublishRows(
        static_cast<::nfs::frontend::OverallRankingsScreen*>(self));
    const int made = static_cast<int>(At<unsigned>(self, 0x2e4));
    if (Counter(self->selectedRow) > made) {
        Counter(self->selectedRow) = made;
    }
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(&self->slider)->Update(
        0xc, made, static_cast<int>(Plain(self->firstRow)), Counter(self->selectedRow));
    return 0;
}
void NFS_THISCALL OverallRankingsScreen::ClearRows(OverallRankingsScreen* self, int first, int last) {
    if (first < 1) {
        return;
    }
    if (last > 0xf) {
        return;
    }
    if (first > last) {
        return;
    }
    for (int row = first; row <= last; ++row) {
        PublishText(const_cast<char*>(self->base.packageName),
                    ::nfs::str::HashFormatted(Text(NFS_AT(rdata_0089E0B0)), row),
                    Text(NFS_AT(rdata_0089DFA0)));
        PublishText(const_cast<char*>(self->base.packageName),
                    ::nfs::str::HashFormatted(Text(NFS_AT(rdata_0089E0A4)), row),
                    Text(NFS_AT(rdata_0089DFA0)));
        PublishText(const_cast<char*>(self->base.packageName),
                    ::nfs::str::HashFormatted(Text(NFS_AT(rdata_0089E098)), row),
                    Text(NFS_AT(rdata_0089DFA0)));
    }
}
void OverallRankingsScreen::CompleteSlotRequest(void* answer, OverallRankingsScreen* screen) {
    using BannerFn = void*(void* owner, const char* name, int kind,
                           unsigned first, unsigned second, unsigned third,
                           const char* text);  // ret

    ::nfs::frontend::OwnedDialogSession::Dismiss(Plain(screen->dialog));
    Plain(screen->dialog) = nullptr;
    ::nfs::frontend::FEManager::Current()->allowControllerPromptsDuringSimulation = 1;
    Plain(screen->sessionResult) = -1;

    if (At<unsigned>(answer, 0x0c) == 0) {
        static_cast<void>(RefreshSlotRows(screen, 0));
        return;
    }
    ::nfs::CodeAt<BannerFn>(0x00598970u)(
        const_cast<char*>(screen->base.packageName), reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1,
        0x417b2601u, 0x911ab364u, 0x911ab364u, LocalText(0x6cf6e689u));
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0054b8d0, nfs::frontend::OverallRankingsScreen::RefreshSlotRows);
NFS_DIAGNOSTIC_CODE(0x0054b8d0, nfs::frontend::OverallRankingsScreen::RefreshSlotRows);
NFS_BIND_CODE(0x0053d740, nfs::frontend::OverallRankingsScreen::ClearRows);
NFS_DIAGNOSTIC_CODE(0x0053d740, nfs::frontend::OverallRankingsScreen::ClearRows);
NFS_BIND_CODE(0x0054ba90, nfs::frontend::OverallRankingsScreen::CompleteSlotRequest);
NFS_DIAGNOSTIC_CODE(0x0054ba90, nfs::frontend::OverallRankingsScreen::CompleteSlotRequest);
