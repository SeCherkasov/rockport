#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::str {
int FormatIgnoringSize(char* destination, int , const char* format, ...);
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

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

const void* Key(unsigned hash) { return reinterpret_cast<const void*>(hash); }

// 0x00515E20: nfs::str::FormatIgnoringSize, cdecl and variadic.
using FormatFn = int(char* destination, int size, const char* format, ...);

// 0x005AF1C0: nfs::str::HashUpperUnsigned, cdecl, plain `ret`.
using HashFn = unsigned(const char* text);

// 0x00516AF0: nfs::frontend::LookupName, thiscall, `ret 0x4`.

// 0x005B8550: nfs::frontend::FindByMatcher, thiscall, `ret 0x4`.

// 0x005B1360: nfs::frontend::FindEntryByKey, thiscall, `ret 0x4`.
using FindEntryFn = void* NFS_THISCALL(void* self, const void* key);

// 0x005B8400: nfs::frontend::MakeEntryCurrent, thiscall, `ret 0x8`.
using MakeCurrentFn = void NFS_THISCALL(void* self, void* entry, char force);

// 0x005252D0: put a formatted value into a named field of a screen. cdecl and
// variadic, and ours (frontend/fengprintf.cpp), hence CodeAt -- spelled here
// the way frontend/refreshpartinfo.cpp already spells it.
using SetFieldFn = int (void* screen, unsigned key, const char* format, ...);

constexpr auto kColumnThree = NFS_DATA_LOCATION(rdata_0089E098);  // "COLUMN3_%d"
constexpr auto kColumnFour = NFS_DATA_LOCATION(rdata_0089E378);   // "COLUMN4_%d"
constexpr auto kColumnFive = NFS_DATA_LOCATION(rdata_0089E36C);   // "COLUMN5_%d"
constexpr auto kColumnSix = NFS_DATA_LOCATION(rdata_0089E360);    // "COLUMN6_%d"
constexpr auto kEmpty = NFS_DATA_LOCATION(sharedZeroSentinel);        // ""

// The row's own screen name, then the named node, then the entry the key
// picks out of it: retire that entry and put its +0x10 back to zero. Every
// step bails on a null answer, exactly as the original's five branches do.
__attribute__((always_inline)) inline void ClearColumn(void* self,
                                                       unsigned name,
                                                       unsigned key) {
    void* const screen = At<void*>(self, 0x10);
    if (screen == nullptr) {
        return;
    }
    void* const owner = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(screen));
    if (owner == nullptr) {
        return;
    }
    void* const node =
        static_cast<FEPackage*>(owner)->FindObjectByHash(reinterpret_cast<unsigned>(Key(name)));
    if (node == nullptr) {
        return;
    }
    void* const entry =
        static_cast<::nfs::frontend::FEObject*>(node)->FindScript(Key(key));
    if (entry == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(node)->MakeScriptCurrent(entry, 0);
    At<unsigned>(entry, 0x10) = 0;
}

unsigned NameOf(char* text, unsigned format, int number) {
    ::nfs::Named<FormatFn>(&::nfs::str::FormatIgnoringSize)(text, 0x20, Text(format), number);
    return ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(text);
}

}  // namespace

// A publication borrows one board and one counter record. Its name scratch
// remains alive through both retirement passes and every field callback.
struct OnlineRankingBoard::StatisticColumns {
    Class_0089F044* self;
    void* counters;
    unsigned key;
    char text[0x20];
    unsigned third;
    unsigned fourth;
    unsigned fifth;
    unsigned sixth;

    void ResolveNames(int number);
    void RetireSelection();
    void PublishWindow();
    void PublishEmpty();
};

void OnlineRankingBoard::StatisticColumns::ResolveNames(int number) {
    third = NameOf(text, NFS_LOCATION_ADDRESS(kColumnThree), number);
    fourth = NameOf(text, NFS_LOCATION_ADDRESS(kColumnFour), number);
    fifth = NameOf(text, NFS_LOCATION_ADDRESS(kColumnFive), number);
    sixth = NameOf(text, NFS_LOCATION_ADDRESS(kColumnSix), number);
}

void OnlineRankingBoard::StatisticColumns::RetireSelection() {
    ClearColumn(self, third, key);
    ClearColumn(self, fourth, key);
    ClearColumn(self, fifth, key);
    ClearColumn(self, sixth, key);
}

void OnlineRankingBoard::StatisticColumns::PublishWindow() {
    // The native window test is unsigned, including negative raw field3C bits.
    switch (static_cast<unsigned>(self->field_3c)) {
        case 0u:
            OnlineRankingBoard::PublishPercentage(self, third, counters);
            OnlineRankingBoard::PublishSpeed(self, fourth,
                                             At<int>(counters, 0x10));
            OnlineRankingBoard::PublishAverage(self, fifth, counters);
            OnlineRankingBoard::PublishCount(self, sixth,
                                             At<unsigned>(counters, 0x18));
            return;

        case 1u:
            OnlineRankingBoard::PublishSpeed(self, third,
                                             At<int>(counters, 0x10));
            OnlineRankingBoard::PublishAverage(self, fourth, counters);
            OnlineRankingBoard::PublishCount(self, fifth,
                                             At<unsigned>(counters, 0x18));
            OnlineRankingBoard::PublishShare(self, sixth, counters);
            return;

        case 2u:
            OnlineRankingBoard::PublishAverage(self, third, counters);
            OnlineRankingBoard::PublishCount(self, fourth,
                                             At<unsigned>(counters, 0x18));
            OnlineRankingBoard::PublishShare(self, fifth, counters);
            OnlineRankingBoard::PublishCount(
                self, sixth,
                At<unsigned>(counters, 0x08) + At<unsigned>(counters, 0x04));
            return;

        case 3u:
            OnlineRankingBoard::PublishCount(self, third,
                                             At<unsigned>(counters, 0x18));
            OnlineRankingBoard::PublishShare(self, fourth, counters);
            OnlineRankingBoard::PublishCount(
                self, fifth,
                At<unsigned>(counters, 0x08) + At<unsigned>(counters, 0x04));
            OnlineRankingBoard::PublishCount(self, sixth,
                                             At<unsigned>(counters, 0x04));
            return;

        case 4u:
            OnlineRankingBoard::PublishShare(self, third, counters);
            OnlineRankingBoard::PublishCount(
                self, fourth,
                At<unsigned>(counters, 0x08) + At<unsigned>(counters, 0x04));
            OnlineRankingBoard::PublishCount(self, fifth,
                                             At<unsigned>(counters, 0x04));
            OnlineRankingBoard::PublishCount(self, sixth,
                                             At<unsigned>(counters, 0x08));
            return;

        default:
            return;
    }
}

void OnlineRankingBoard::StatisticColumns::PublishEmpty() {
    void* const screen = self->field_10;
    ::nfs::frontend::FormatPackageText(screen, third, Text(NFS_LOCATION_ADDRESS(kEmpty)));
    ::nfs::frontend::FormatPackageText(self->field_10, fourth,
                                               Text(NFS_LOCATION_ADDRESS(kEmpty)));
    ::nfs::frontend::FormatPackageText(self->field_10, fifth,
                                               Text(NFS_LOCATION_ADDRESS(kEmpty)));
    ::nfs::frontend::FormatPackageText(self->field_10, sixth,
                                               Text(NFS_LOCATION_ADDRESS(kEmpty)));
}

// 0x54DFA0: whole board ECX, three DWORDs, void RET0xC. Keep the five
// direct-call windows and the two differently conditioned retirement passes.
void NFS_THISCALL OnlineRankingBoard::PublishStatisticColumns(
    Class_0089F044* self, void* counters, int row, unsigned key) {
    StatisticColumns columns;
    columns.self = self;
    columns.counters = counters;
    columns.key = key;
    columns.ResolveNames(row);

    if (key != 0u) {
        columns.RetireSelection();
    }
    if (counters != nullptr) {
        columns.PublishWindow();
        return;
    }
    columns.PublishEmpty();
    columns.RetireSelection();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054dfa0, nfs::frontend::OnlineRankingBoard::PublishStatisticColumns);
NFS_DIAGNOSTIC_CODE(0x0054dfa0, nfs::frontend::OnlineRankingBoard::PublishStatisticColumns);
