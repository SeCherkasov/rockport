#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/package_manager.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL FindByName_5b5b70(void* self, const char* name);
void* NFS_THISCALL FindByName_5b7580(void* self, const char* name);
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



// 0x5584D0, 1082B, void thiscall0. The selected offset is held before
// obtaining the service; the per-record difference is read again after query.
// The native first buffer reset is dead before its second reset. The accepted
// source spells only the second out; keep that policy and the seven word stores.
// POS lookup retains the native inline registry path, distinct from row lookup.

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


// 0x00591D90: that lookup. thiscall, `ret 0x4`. Its own body never touches
// ecx, but 0x00585820 under it reads it as the table, so the table has to
// arrive there -- see the note over nfs::frontend::LookupField20, which is what
// stands at this address now, hence CodeAt.
using ByTableFn = void* NFS_THISCALL(void* table, const char* name);

// 0x005B5B70 and 0x005B7580: the other two places a screen name is looked up
// in. Both thiscall, both `ret 0x4`. Replaced by
// nfs::frontend::FindByName_5b5b70 and _5b7580, hence CodeAt.
using ByNameFn = void* NFS_THISCALL(void* owner, const char* name);

// 0x005AF1C0: bStringHash of an upper-cased name. cdecl, one word, bare `ret`.
// Replaced by nfs::str::HashUpperUnsigned, hence CodeAt.
using HashFn = unsigned(const char* text);

// 0x00573140: the same hash of a formatted name. cdecl, variadic, bare `ret`.
// Replaced by nfs::str::HashFormatted, hence CodeAt.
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

// 0x007935B0: one record of the board. thiscall, `ret 0xC`. Still the game's
// own, hence OriginalAt.
using RecordFn = void* NFS_THISCALL(void* board, void* kind, int flag,
                                    int index);

// The four steps, written once. The original inlines them four times inside
// the loop; each of its five `je` to one label is a refusal that drops the
// rest.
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

}  // namespace

// All scratch remains alive through the complete publication operation.
// No value-initialization: each old seven-word reset stays at its original point.
struct OnlineRankingBoard::Publication {
    Class_0089F044* self;
    int selected;
    void* board;
    unsigned fields[7];
    char text[0x20];
    unsigned headerFields[7];

    void PublishVisibleRows();
    void PublishEmptyRow(int row);
    void PublishRecordRow(void* record, int row);
    void PublishSelection();
    void PublishHeader();
};

void OnlineRankingBoard::Publication::PublishVisibleRows() {
    for (int row = 1; row <= 10; ++row) {
        void* const record = ::nfs::CodeAt<RecordFn>(0x007935b0u)(
            board, At<void*>(self, 0x38), 0,
            self->field_33c + row - 2);
        if (record == nullptr) {
            PublishEmptyRow(row);
            continue;
        }
        PublishRecordRow(record, row);
    }
}

void OnlineRankingBoard::Publication::PublishEmptyRow(int row) {
    const unsigned key = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(
        Text(NFS_AT(rdata_0089E0C4)));  // "UNHIGHLIGHT"

    ::nfs::frontend::FormatPackageText(
        At<const char*>(self, 0x10),
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0B0)),
                                                 row), "");
    ::nfs::frontend::FormatPackageText(
        At<const char*>(self, 0x10),
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0A4)),
                                                 row),
        "");

    // The key is recomputed for each of the two, as the original
    // recomputes it at 0x00558715 and 0x00558774.
    SelectAndClear(
        At<const char*>(self, 0x10),
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0B0)),
                                                 row), key);
    SelectAndClear(
        At<const char*>(self, 0x10),
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0A4)),
                                                 row),
        key);

    OnlineRankingBoard::PublishStatisticColumns(self, nullptr, row, key);
}

void OnlineRankingBoard::Publication::PublishRecordRow(void* record, int row) {
    // 0x0055853F: the difference is taken again here, not carried over
    // from the one computed at 0x005584D7 for the "POS%d" line.
    const int here = self->field_340 - self->field_33c;
    const unsigned key = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(
        (here == row - 1) ? Text(NFS_AT(rdata_0089E0B8)) : Text(NFS_AT(rdata_0089E0C4)));

    fields[0] = 0u;
    fields[1] = 0u;
    fields[2] = 0u;
    fields[3] = 0u;
    fields[4] = 0u;
    fields[5] = 0u;
    fields[6] = 0u;
    ::nfs::Named<UnpackFn>(&::nfs::net::UnpackFields_83b8a0)(
        static_cast<const char*>(record) + 0x1c, fields, 0x1c, "l*");

    ::nfs::frontend::FormatPackageText(
        At<const char*>(self, 0x10),
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0B0)),
                                                 row), "%d",
        At<int>(record, 0x4));
    ::nfs::frontend::FormatPackageText(
        At<const char*>(self, 0x10),
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0A4)),
                                                 row), "%s",
        static_cast<unsigned char*>(record) + 0xc);

    SelectAndClear(At<const char*>(self, 0x10),
                   ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(
                       Text(NFS_AT(rdata_0089E0B0)), row),
                   key);
    SelectAndClear(
        At<const char*>(self, 0x10),
        ::nfs::Named<HashFormatFn>(&::nfs::str::HashFormatted)(Text(NFS_AT(rdata_0089E0A4)),
                                                 row), key);

    OnlineRankingBoard::PublishStatisticColumns(self, fields, row, key);
}

void OnlineRankingBoard::Publication::PublishSelection() {
    ::nfs::Named<FormatFn>(&::nfs::str::FormatIgnoringSize)(text, 0x20, Text(NFS_AT(rdata_0089C32C)),
                                         selected + 1);
    const unsigned cursor = ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text);

    // 0x0055881D: 0x00516AF0 written out where the original wrote it out.
    const char* const screen = At<const char*>(self, 0x10);
    if (screen != nullptr && ::nfs::TextLength(screen) != 0u) {
        void* owner;
        if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
            owner = ::nfs::CodeAt<ByTableFn>(0x00591d90u)(
                FEPackageManager::Current(), screen);
        } else {
            void* const root = At<void*>(NFS_OBJ(publishedFrontendController), 0x0);
            owner = ::nfs::Named<ByNameFn>(&::nfs::frontend::FindByName_5b5b70)(
                static_cast<unsigned char*>(root) + 0xd8, screen);
            if (owner == nullptr) {
                owner = ::nfs::Named<ByNameFn>(&::nfs::frontend::FindByName_5b7580)(root, screen);
            }
        }

        if (owner != nullptr) {
            void* const found =
                static_cast<FEPackage*>(owner)->FindObjectByHash(0xdaf7u);
            if (found != nullptr) {
                void* const entry =
                    static_cast<::nfs::frontend::FEObject*>(found)->FindScript(reinterpret_cast<const void*>(cursor));
                if (entry != nullptr) {
                    static_cast<::nfs::frontend::FEObject*>(found)->MakeScriptCurrent(entry, 0);
                    At<unsigned>(entry, 0x10) = 0u;
                }
            }
        }
    }
}

void OnlineRankingBoard::Publication::PublishHeader() {
    // The header row. The record is the one at index 0 taken with the flag
    // set, and the key handed to the third column is zero, not a hash.
    void* const header = ::nfs::CodeAt<RecordFn>(0x007935b0u)(
        board, At<void*>(self, 0x38), 1, 0);

    headerFields[0] = 0u;
    headerFields[1] = 0u;
    headerFields[2] = 0u;
    headerFields[3] = 0u;
    headerFields[4] = 0u;
    headerFields[5] = 0u;
    headerFields[6] = 0u;
    if (header != nullptr) {
        ::nfs::Named<UnpackFn>(&::nfs::net::UnpackFields_83b8a0)(
            static_cast<const char*>(header) + 0x1c, headerFields, 0x1c, "l*");
    }

    OnlineRankingBoard::PublishStatisticColumns(self, headerFields, 0xb, 0u);
}

void NFS_THISCALL OnlineRankingBoard::PublishRows(Class_0089F044* self) {
    Publication publication;
    publication.self = self;
    publication.selected = self->field_340 - self->field_33c;
    publication.board = ::nfs::Named<ContextFn>(&::nfs::sweep13::GetSingleton_799f50)();
    publication.PublishVisibleRows();
    publication.PublishSelection();
    publication.PublishHeader();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005584d0, nfs::frontend::OnlineRankingBoard::PublishRows);
NFS_DIAGNOSTIC_CODE(0x005584d0, nfs::frontend::OnlineRankingBoard::PublishRows);
