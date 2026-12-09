#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/screens/overall_rankings_screen.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::net {
int UnpackFields_83b8a0(const char* text, void* buffer, int size, const char* format);
}  // namespace nfs::net
namespace nfs::str {
int FormatIgnoringSize(char* destination, int , const char* format, ...);
unsigned HashFormatted(const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* GetSingleton_799f50();
}  // namespace nfs::sweep13

namespace nfs::frontend {
namespace {
// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00516AF0: the owner of a screen name. thiscall, `ret 0x4`. Replaced by
// nfs::frontend::LookupName, hence CodeAt.

// 0x005B8550: the widget of that owner carrying one key. thiscall, `ret 0x4`.
// Replaced by nfs::frontend::FindByMatcher, hence CodeAt.

// 0x005B1360: the entry of that widget carrying one key. thiscall, `ret 0x4`.
// Replaced by nfs::frontend::FindEntryByKey, hence CodeAt.
using EntryFn = void* NFS_THISCALL(void* widget, unsigned key);

// 0x005B8400: make that entry the current one. thiscall, `ret 0x8`. Replaced
// by nfs::frontend::MakeEntryCurrent, hence CodeAt.
using CurrentFn = void NFS_THISCALL(void* widget, void* entry, char force);

// 0x005AF1C0: bStringHash of an upper-cased name. cdecl, one word. Replaced by
// nfs::str::HashUpperUnsigned, hence CodeAt.
using HashFn = unsigned(const char* text);

// 0x00573140: the same hash of a formatted name. cdecl, variadic. Replaced by
// nfs::str::HashFormatted, hence CodeAt.
using HashFormatFn = unsigned(const char* format, ...);

// 0x005252D0: publish one formatted value on a named screen. cdecl, variadic,
// bare `ret`. Still the game's own, hence OriginalAt.
using StoreFn = int(const char* screen, unsigned key, const char* format, ...);

// 0x00515E20: formats and ignores the size. cdecl, variadic. Replaced by
// nfs::str::FormatIgnoringSize, hence CodeAt.
using FormatFn = int(char* destination, int size, const char* format, ...);

// 0x0083B8A0: read fields out of a text under a format. cdecl, bare `ret`.
// Replaced by nfs::net::UnpackFields_83b8a0, hence CodeAt.
using UnpackFn = int(const char* text, void* buffer, int size,
                     const char* format);

// 0x00799F50: the board singleton. cdecl, nothing on the stack. Replaced by
// nfs::sweep13::GetSingleton_799f50, hence CodeAt.
using ContextFn = void*();

// 0x007935B0: one record of the board. thiscall, `ret 0xC` -- three words on
// the stack, the object in ecx. Still the game's own, hence OriginalAt.
using RecordFn = void* NFS_THISCALL(void* board, void* kind, int flag,
                                    int index);

// The four steps, written once. Every refusal drops the rest, exactly as the
// original's five `je` to one label do.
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

// These two operations originally used plain word accesses. Other screen
// entry paths retain their existing volatile view; do not add volatile reads
// here. Counter keeps the original signed representation of the unsigned cells.
template<class T> T& Plain(volatile T& value) { return const_cast<T&>(value); }
int& Counter(volatile unsigned& value) {
    return *reinterpret_cast<int*>(const_cast<unsigned*>(&value));
}
}  // namespace

struct OverallRankingsScreen::RowPublication {
    OverallRankingsScreen* self;
    int selected;
    void PublishEmptyRow(int row);
    void PublishRecordRow(int row, void* record);
    void PublishCursor();
};
void OverallRankingsScreen::RowPublication::PublishEmptyRow(int row) {
    ::nfs::frontend::FormatPackageText(
        self->base.packageName,
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0B0)),
                                                 row), " ");
    ::nfs::frontend::FormatPackageText(
        self->base.packageName,
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0A4)),
                                                 row),
        " ");
    ::nfs::frontend::FormatPackageText(
        self->base.packageName,
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E098)),
                                                 row),
        " ");

    // The key is recomputed for each of the three, as the original
    // recomputes it at 0x0053D8D8, 0x0053D945 and 0x0053D9B2.
    SelectAndClear(
        self->base.packageName,
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0B0)),
                                                 row),
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_0089E0C4))));
    SelectAndClear(
        self->base.packageName,
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0A4)),
                                                 row),
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_0089E0C4))));
    SelectAndClear(
        self->base.packageName,
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E098)),
                                                 row),
        ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_AT(rdata_0089E0C4))));
}
// The seven-word scratch remains live until the selected-name publication,
// after all three widget values and all three selection callbacks for this row.
void OverallRankingsScreen::RowPublication::PublishRecordRow(int row, void* record) {
    // One key for all three widgets of a row: 0x0053DA2C picks the name
    // and 0x0053DA43 hashes it once.
    const unsigned key = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(
        (selected == row - 1) ? Text(NFS_AT(rdata_0089E0B8)) : Text(NFS_AT(rdata_0089E0C4)));

    unsigned fields[7];
    fields[0] = 0u;
    fields[1] = 0u;
    fields[2] = 0u;
    fields[3] = 0u;
    fields[4] = 0u;
    fields[5] = 0u;
    fields[6] = 0u;
    ::nfs::Named<UnpackFn>(&::nfs::net::UnpackFields_83b8a0)(
        static_cast<const char*>(record) + 0x1d, fields, 0x1c, "l*");

    ::nfs::frontend::FormatPackageText(
        self->base.packageName,
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0B0)),
                                                 row), "%d",
        At<int>(record, 0x4));
    ::nfs::frontend::FormatPackageText(
        self->base.packageName,
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0A4)),
                                                 row), "%s",
        static_cast<unsigned char*>(record) + 0xc);
    ::nfs::frontend::FormatPackageText(
        self->base.packageName,
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E098)),
                                                 row), "%d",
        At<int>(record, 0x0));

    SelectAndClear(self->base.packageName,
                   ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(
                       Text(NFS_AT(rdata_0089E0B0)), row),
                   key);
    SelectAndClear(
        self->base.packageName,
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0A4)),
                                                 row), key);
    SelectAndClear(
        self->base.packageName,
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E098)),
                                                 row), key);

    if (selected == row - 1) {
        Plain(self->selectedName) = reinterpret_cast<const char*>(static_cast<unsigned char*>(record) + 0xc);
    }
}
void OverallRankingsScreen::RowPublication::PublishCursor() {
    char text[0x20];
    ::nfs::Named<FormatFn>(&::nfs::str::FormatIgnoringSize)(text, 0x20, Text(NFS_AT(rdata_0089C32C)),
                                         selected + 1);
    SelectAndClear(self->base.packageName, 0xdaf7u,
                   ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text));
}

// Native53D810: whole screen ECX, void RET0. Clear selectedName before the
// refusal, hold selected/board, and keep firstRow/package reads at each callback.
void NFS_THISCALL OverallRankingsScreen::PublishRows(OverallRankingsScreen* self) {
    Plain(self->selectedName) = nullptr;
    if (Plain(self->selectedEntry) == nullptr) {
        return;
    }

    const int selected = Counter(self->selectedRow) - Counter(self->firstRow);
    void* const board = ::nfs::Named<ContextFn>(&::nfs::sweep13::GetSingleton_799f50)();

    RowPublication publication{self, selected};
    for (int row = 1; row <= 12; ++row) {
        void* const record = ::nfs::CodeAt<RecordFn>(0x007935b0u)(
            board, At<void*>(self, 0x34), 0,
            Counter(self->firstRow) + row - 2);

        if (record == nullptr) {
            publication.PublishEmptyRow(row);
            continue;
        }
        publication.PublishRecordRow(row, record);
    }
    publication.PublishCursor();
}

// Native54B810: signed movement, thiscall1 RET4. Cell2E4 remains the exact
// borrowed signed count word even though another existing view names it pointer.
void NFS_THISCALL OverallRankingsScreen::ScrollRows(OverallRankingsScreen* self, int delta) {
    if (At<int>(self, 0x2e4) == 0) {
        return;
    }
    static_cast<void>(::nfs::sweep13::GetSingleton_799f50());
    if (delta < 0) {
        int position = Counter(self->selectedRow) + delta;
        Counter(self->selectedRow) = position;
        if (position < 1) {
            Counter(self->selectedRow) = 1;
        }
        position = Counter(self->selectedRow);
        if (Counter(self->firstRow) > position) {
            Counter(self->firstRow) = position;
        }
    } else if (delta > 0) {
        int position = Counter(self->selectedRow) + delta;
        const int limit = At<int>(self, 0x2e4);
        Counter(self->selectedRow) = position;
        if (position > limit) {
            Counter(self->selectedRow) = limit;
        }
        position = Counter(self->selectedRow) - 11;
        if (Counter(self->firstRow) < position) {
            Counter(self->firstRow) = position;
        }
    }
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(&self->slider)->Update(
        0x0c, At<int>(self, 0x2e4), Counter(self->firstRow), Counter(self->selectedRow));
    PublishRows(self);
}

}  // namespace nfs::frontend
NFS_BIND_CODE(0x0053d810, nfs::frontend::OverallRankingsScreen::PublishRows);
NFS_DIAGNOSTIC_CODE(0x0053d810, nfs::frontend::OverallRankingsScreen::PublishRows);
NFS_BIND_CODE(0x0054b810, nfs::frontend::OverallRankingsScreen::ScrollRows);
NFS_DIAGNOSTIC_CODE(0x0054b810, nfs::frontend::OverallRankingsScreen::ScrollRows);
