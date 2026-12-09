#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/postraceresultsscreen.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void ClearSubtree(void*);
void* SelectByName(const char*, const void*);
void* NFS_THISCALL Construct_5951e0(void*, unsigned, unsigned, unsigned, unsigned);
namespace {
struct SummaryRow {
    unsigned table;
    unsigned char unk_4[0x50];
    unsigned unit;
    union { float number; unsigned numberWord; };
    unsigned format;
};
static_assert(offsetof(SummaryRow, unit) == 0x54);
static_assert(offsetof(SummaryRow, number) == 0x58);
static_assert(offsetof(SummaryRow, format) == 0x5c);
struct RowCredit {
    PostRaceResultsScreen* screen;
    bool speedRows;
    unsigned unit;
    void* volatile allocation = nullptr;
    volatile int stage = -1;
};
void ReleaseRow(void* payload) {
    auto& state = *static_cast<RowCredit*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage < 0) return;
    ::nfs::memory::runtime::Release(state.allocation);
}
PostRaceRacer* RecordWithPlace(int wanted) {
    unsigned index = 0;
    auto* record = post_race::RacerAt(0);
    while (static_cast<volatile PostRaceRacer*>(record)->place != wanted)
        record = post_race::RacerAt(index++);
    return record;
}
unsigned char Units() {
    auto* const profile = static_cast<volatile post_race::Database*>(post_race::CurrentDatabase())->profile;
    return static_cast<volatile post_race::Profile*>(profile)->metric;
}
}
void PostRaceResultsScreen::PublishSummaryHeadings() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    const unsigned headings[] = {0x586ab4a6u, 0x44ac8987u, 0x30ee5e68u};
    for (unsigned key : headings)
        ClearSubtree(SelectByName(fields->base.packageName, reinterpret_cast<const void*>(key)));
    const int kind = fields->raceKind;
    if (kind >= 0 && (kind <= 3 || kind == 5)) {
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), 0x586ab4a6u, 0x96b05f47u);
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), 0x44ac8987u, 0xce678ad3u);
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), 0x30ee5e68u,
                                kind == 5 ? 0x7540fb04u : 0xb67da102u);
    }
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), 0x2d691760u, 0xff115fffu);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), fields->titleKey, 0xd0b8aa33u);
}
void PostRaceResultsScreen::BuildSummaryRows(bool speedRows, unsigned unit) {
    RowCredit state{this, speedRows, unit};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<RowCredit*>(payload);
        auto* const self = state.screen;
        auto* const fields = static_cast<volatile PostRaceResultsScreen*>(self);
        int place = 1;
        for (;;) {
            auto* const racer = RecordWithPlace(place);
            union Number { float value; unsigned word; };
            volatile Number number;
            if (state.speedRows) {
                number.word = static_cast<volatile PostRaceRacer*>(racer)->speedWord;
                if (Units() == 0) {
                    const long double wide = static_cast<long double>(number.value) *
                        *reinterpret_cast<volatile float*>(NFS_AT(rdata_008A0294)) *
                        *reinterpret_cast<volatile float*>(NFS_AT(sharedMilesPerHourPerMetrePerSecond));
                    number.value = static_cast<float>(wide);
                }
            }
            state.allocation = ::nfs::memory::runtime::Allocate(state.speedRows ? 0x60 : 0x54);
            state.stage = state.speedRows ? 1 : 0;
            auto* const row = static_cast<SummaryRow*>(state.allocation);
            if (row != nullptr) {
                const char* const third = post_race::ColumnWidget(self->summary, NFS_AT(rdata_008A1C84));
                const char* const second = post_race::ColumnWidget(self->summary, NFS_AT(rdata_008A1CDC));
                const char* const first = post_race::ColumnWidget(self->summary, NFS_AT(rdata_008A1C94));
                Construct_5951e0(row, reinterpret_cast<unsigned>(second),
                    reinterpret_cast<unsigned>(third), reinterpret_cast<unsigned>(first),
                    reinterpret_cast<unsigned>(racer));
                auto* const data = static_cast<volatile SummaryRow*>(row);
                data->table = state.speedRows ? NFS_AT(rdata_008A1970, 0xe0) : NFS_AT(rdata_008A1970, 0x118);
                if (state.speedRows) {
                    data->unit = state.unit;
                    data->numberWord = number.word;
                    data->format = NFS_AT(rdata_0089D89C);
                }
            }
            if (state.speedRows) {
                void* volatile argument = row;
                state.stage = -1;
                post_race::Append(self->summary, argument);
            } else {
                // 596855..8A7 holds the allocated row across the group callback;
                // unlike 57D6A0, it does not reload a caller argument afterwards.
                post_race::SelectRowGroupDisarming(self->summary, state.stage);
                post_race::Splice(self->summary, row);
            }
            const int bound = fields->racerCount;
            const int seen = place++;
            if (seen >= bound) return;
        }
    }, ReleaseRow, &state);
}
void PostRaceResultsScreen::BuildSummary() {
    PublishSummaryHeadings();
    const unsigned unit = Units() == 1 ? 0x8569a25fu : 0x8569ab44u;
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    const int kind = fields->raceKind;
    if (kind < 0 || kind > 5 || fields->racerCount <= 0) return;
    BuildSummaryRows(kind == 5, unit);
}
} // namespace nfs::frontend
