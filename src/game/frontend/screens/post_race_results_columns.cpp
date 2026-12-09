#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/postraceresultsscreen.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::race {
int NFS_THISCALL Rank_5dc320(void*, int, int, int);
void NFS_THISCALL GRaceStatus_SortCheckPointRankings(void*);
}
namespace nfs::frontend {
void ClearSubtree(void*);
void* SelectByName(const char*, const void*);
namespace {
using Session = post_race::Session;
struct TimedRowCall {
    void* row;
    const char* first;
    const char* third;
    const char* second;
    unsigned number;
    unsigned extra;
    Session* status;
    int index;
    int column;
};
static_assert(offsetof(TimedRowCall, extra) == 20);
static_assert(offsetof(TimedRowCall, status) == 24);
static_assert(offsetof(TimedRowCall, column) == 32);
// Rank/checkpoint/1 is physically pending while the time provider executes.
// ST0 is narrowed directly into the constructor's float argument, not earlier.
__attribute__((naked, noinline)) void* ConstructLapRow(const TimedRowCall*) {
    asm volatile(
        "pushl %esi\n\tmovl 8(%esp), %esi\n\tpushl 20(%esi)\n\tpushl $0\n\t"
        "pushl 32(%esi)\n\tpushl 28(%esi)\n\tmovl 24(%esi), %ecx\n\t"
        "call " NFS_ASM_CODE(6144640) "\n\tpushl %ecx\n\tfstps (%esp)\n\t"
        "pushl 16(%esi)\n\tpushl 12(%esi)\n\tpushl 8(%esi)\n\tpushl 4(%esi)\n\t"
        "movl (%esi), %ecx\n\tcall " NFS_ASM_CODE(5854480) "\n\tpopl %esi\n\tret\n\t");
}
__attribute__((naked, noinline)) void* ConstructCheckpointRow(const TimedRowCall*) {
    asm volatile(
        "pushl %esi\n\tmovl 8(%esp), %esi\n\tpushl 20(%esi)\n\t"
        "pushl 32(%esi)\n\tpushl 28(%esi)\n\tmovl 24(%esi), %ecx\n\t"
        "call " NFS_ASM_CODE(6144928) "\n\tpushl %ecx\n\tfstps (%esp)\n\t"
        "pushl 16(%esi)\n\tpushl 12(%esi)\n\tpushl 8(%esi)\n\tpushl 4(%esi)\n\t"
        "movl (%esi), %ecx\n\tcall " NFS_ASM_CODE(5855168) "\n\tpopl %esi\n\tret\n\t");
}
__attribute__((naked, noinline)) void* ConstructTimedRow(const TimedRowCall*) {
    asm volatile(
        "pushl %esi\n\tmovl 8(%esp), %esi\n\tpushl 20(%esi)\n\t"
        "pushl 32(%esi)\n\tpushl 28(%esi)\n\tmovl 24(%esi), %ecx\n\t"
        "call " NFS_ASM_CODE(6145664) "\n\tpushl %ecx\n\tfstps (%esp)\n\t"
        "pushl 16(%esi)\n\tpushl 12(%esi)\n\tpushl 8(%esi)\n\tpushl 4(%esi)\n\t"
        "movl (%esi), %ecx\n\tcall " NFS_ASM_CODE(5855456) "\n\tpopl %esi\n\tret\n\t");
}
struct WordRowCall {
    void* row;
    const char* first;
    const char* third;
    StatsPanel* panel;
    unsigned number;
    unsigned value;
    unsigned extra;
    unsigned timed;
};
static_assert(offsetof(WordRowCall, panel) == 12);
static_assert(offsetof(WordRowCall, extra) == 24);
static_assert(offsetof(WordRowCall, timed) == 28);
// The last three row words are already pending during the final widget lookup.
__attribute__((naked, noinline)) void* ConstructWordRow(const WordRowCall*) {
    asm volatile(
        "pushl %esi\n\tpushl %ebx\n\tmovl 12(%esp), %esi\n\tmovl 12(%esi), %ebx\n\t"
        "pushl 24(%esi)\n\tpushl 20(%esi)\n\tpushl 16(%esi)\n\t"
        "pushl 12(%ebx)\n\tpushl $" NFS_ASM_AT(rdata_008A1CDC, +0x0, 0x008a1cdc) "\n\t"
        "pushl $" NFS_ASM_AT(numberedNameFormat, +0x0, 0x008a0dac) "\n\tcall " NFS_ASM_CODE(5714240) "\n\t"
        "movl 20(%ebx), %edx\n\tpushl %eax\n\tpushl %edx\n\t"
        "call " NFS_ASM_CODE(5394912) "\n\taddl $20, %esp\n\t"
        "pushl %eax\n\tpushl 8(%esi)\n\tpushl 4(%esi)\n\tmovl (%esi), %ecx\n\t"
        "cmpl $0, 28(%esi)\n\tjne 1f\n\tcall " NFS_ASM_CODE(5854832) "\n\tjmp 2f\n\t"
        "1:\n\tcall " NFS_ASM_CODE(5855456) "\n\t"
        "2:\n\tpopl %ebx\n\tpopl %esi\n\tret\n\t");
}
enum class RowKind { Split, FinishSplit, Lap, Checkpoint, Timed, FinishTimed };
struct RowConstruction {
    StatsPanel* panel;
    RowKind kind;
    volatile unsigned* allocationCell;
    volatile unsigned* scratchCell;
    volatile unsigned* timeCell;
    PostRaceRacer* racer;
    const volatile unsigned* split;
    const volatile unsigned* splitPlace;
    int index;
    int column;
    unsigned label;
    volatile bool armed = false;
};
void ReleaseRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    const bool armed = state.armed;
    state.armed = false;
    if (!armed) return;
    ::nfs::memory::runtime::Release(reinterpret_cast<void*>(*state.allocationCell));
}
void BuildRow(RowConstruction& state) {
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<RowConstruction*>(payload);
        void* const allocation = ::nfs::memory::runtime::Allocate(0x60);
        *state.allocationCell = reinterpret_cast<unsigned>(allocation);
        state.armed = true;
        void* row = nullptr;
        if (allocation != nullptr) {
            auto& panel = *state.panel;
            if (state.kind == RowKind::Split || state.kind == RowKind::FinishSplit ||
                state.kind == RowKind::FinishTimed) {
                const unsigned firstLine = post_race::CurrentLine(panel);
                unsigned value = 0;
                unsigned extra;
                if (state.kind == RowKind::Split) {
                    value = state.split[0];
                    extra = state.splitPlace[0];
                } else if (state.kind == RowKind::FinishSplit)
                    extra = static_cast<volatile PostRaceRacer*>(state.racer)->place;
                else extra = 1;
                // The timed final row holds the fresh count before any widget callback.
                int count = 0;
                if (state.kind == RowKind::FinishTimed)
                    count = static_cast<volatile Session*>(post_race::CurrentSession())->timeRowCount;
                const char* const third = post_race::ColumnWidgetAtLine(panel, NFS_AT(rdata_008A1C84), firstLine);
                const char* const first = post_race::ColumnWidget(panel, NFS_AT(rdata_008A1C94));
                unsigned number;
                if (state.kind == RowKind::Split) number = *state.scratchCell;
                else {
                    value = *state.timeCell;
                    number = state.kind == RowKind::FinishSplit ? 4u : static_cast<unsigned>(count + 1);
                }
                const WordRowCall call{allocation, first, third, &panel, number, value, extra,
                    state.kind == RowKind::FinishTimed ? 1u : 0u};
                row = ConstructWordRow(&call);
            } else {
                // Checkpoint time uses the session held before the first widget;
                // the checkpoint rank asks a fresh session after all three.
                Session* held = nullptr;
                const unsigned firstLine = post_race::CurrentLine(panel);
                if (state.kind == RowKind::Checkpoint) held = post_race::CurrentSession();
                const char* const second = post_race::ColumnWidgetAtLine(panel, NFS_AT(rdata_008A1CDC), firstLine);
                const char* const third = post_race::ColumnWidget(panel, NFS_AT(rdata_008A1C84));
                const char* const first = post_race::ColumnWidget(panel, NFS_AT(rdata_008A1C94));
                TimedRowCall call{allocation, first, third, second,
                    static_cast<unsigned>(state.index + 1), 1, nullptr,
                    state.index, state.column};
                if (state.kind == RowKind::Lap) {
                    call.status = post_race::CurrentSession();
                    call.extra = *state.scratchCell;
                    row = ConstructLapRow(&call);
                } else if (state.kind == RowKind::Checkpoint) {
                    using Rank = int NFS_THISCALL(void*, int, int);
                    call.extra = CodeAt<Rank>(0x005dc3c0u)(post_race::CurrentSession(), state.index, state.column);
                    call.status = held;
                    row = ConstructCheckpointRow(&call);
                } else {
                    call.status = post_race::CurrentSession();
                    row = ConstructTimedRow(&call);
                }
            }
        }
        state.armed = false;
        void* volatile argument = row;
        post_race::Append(*state.panel, argument);
    }, ReleaseRow, &state);
}
}

void PostRaceResultsScreen::PublishColumnHeadings() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), fields->titleKey, 0x8159a0b2u);
    const unsigned kind = fields->raceKind;
    const auto tell = [fields](unsigned key, unsigned hash) {
        ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields->base.packageName), key, hash);
    };
    const auto show = [fields](unsigned key) {
        ClearSubtree(SelectByName(fields->base.packageName, reinterpret_cast<const void*>(key)));
    };
    switch (kind) {
    case 0: case 1: case 2: case 3: {
        const bool laps = kind == 1 || kind == 3;
        tell(0x2d691760u, laps ? 0x9c8d7fe8u : 0x34ba50ffu);
        show(0x586ab4a6u); show(0x44ac8987u); show(0x30ee5e68u);
        tell(0x586ab4a6u, laps ? 0x0000bf9cu : 0xe8b7d527u);
        tell(0x44ac8987u, 0x96b05f47u); tell(0x30ee5e68u, 0xb67da102u);
        break;
    }
    case 5: {
        auto* const session = post_race::CurrentSession();
        if (session != nullptr) race::GRaceStatus_SortCheckPointRankings(session);
        tell(0x2d691760u, 0xecd0e6a6u);
        show(0x586ab4a6u); show(0x44ac8987u); show(0x30ee5e68u);
        tell(0x586ab4a6u, 0xee1edc76u); tell(0x44ac8987u, 0x96b05f47u);
        tell(0x30ee5e68u, 0x7540fb04u);
        break;
    }
    case 4:
        tell(0x2d691760u, 0xd10a8ea2u);
        show(0x586ab4a6u); show(0x30ee5e68u);
        tell(0x586ab4a6u, 0xa15e4505u); tell(0x30ee5e68u, 0xb67da102u);
        tell(fields->titleKey, 0xd0b8aa33u);
        break;
    default: break;
    }
}
void PostRaceResultsScreen::BuildSplitRows(StatsPanel& panel, PostRaceRacer* racer,
    volatile unsigned& columnCell, volatile unsigned& racerCell) {
    volatile unsigned allocation = 0;
    auto* split = static_cast<volatile PostRaceRacer*>(racer)->splits;
    auto* splitPlace = static_cast<volatile PostRaceRacer*>(racer)->splitPlaces;
    columnCell = 0;
    do {
        RowConstruction state{&panel, RowKind::Split, &allocation, &columnCell, nullptr,
            racer, split, splitPlace, 0, 0, NFS_AT(rdata_008A1D10)};
        BuildRow(state);
        const unsigned next = columnCell + 1;
        split = reinterpret_cast<volatile unsigned*>(reinterpret_cast<unsigned>(split) + 4u);
        splitPlace = reinterpret_cast<volatile unsigned*>(reinterpret_cast<unsigned>(splitPlace) + 4u);
        columnCell = next;
    } while (columnCell < 4u);
    auto* const finalRacer = reinterpret_cast<PostRaceRacer*>(racerCell);
    const unsigned char finished = static_cast<volatile PostRaceRacer*>(finalRacer)->finished;
    columnCell = 0;
    if (finished != 0) {
        using Time = long double NFS_THISCALL(void*);
        reinterpret_cast<volatile float&>(columnCell) = static_cast<float>(
            CodeAt<Time>(0x005ddec0u)(finalRacer->timer));
    }
    RowConstruction final{&panel, RowKind::FinishSplit, &racerCell, nullptr, &columnCell,
        finalRacer, nullptr, nullptr, 0, 0, NFS_AT(rdata_008A1D10)};
    BuildRow(final);
}
void PostRaceResultsScreen::BuildCheckpointRows(StatsPanel& panel, int column) {
    int index = 0;
    while (index < static_cast<volatile Session*>(post_race::CurrentSession())->checkpointCount) {
        volatile unsigned allocation = 0;
        RowConstruction state{&panel, RowKind::Checkpoint, &allocation, nullptr, nullptr,
            nullptr, nullptr, nullptr, index, column, NFS_AT(rdata_008A1CFC)};
        BuildRow(state);
        ++index;
    }
}
void PostRaceResultsScreen::BuildTimedRows(StatsPanel& panel, PostRaceRacer*, int column,
    volatile unsigned& columnCell, volatile unsigned& racerCell) {
    int index = 0;
    auto* session = post_race::CurrentSession();
    int count = static_cast<volatile Session*>(session)->timeRowCount;
    while (index < count) {
        volatile unsigned allocation = 0;
        RowConstruction state{&panel, RowKind::Timed, &allocation, nullptr, nullptr,
            nullptr, nullptr, nullptr, index, column, NFS_AT(rdata_008A1CEC)};
        BuildRow(state);
        session = post_race::CurrentSession();
        count = static_cast<volatile Session*>(session)->timeRowCount;
        ++index;
    }
    auto* const racer = reinterpret_cast<PostRaceRacer*>(racerCell);
    const unsigned char finished = static_cast<volatile PostRaceRacer*>(racer)->finished;
    racerCell = 0;
    if (finished != 0) {
        using Remaining = long double NFS_THISCALL(void*);
        reinterpret_cast<volatile float&>(racerCell) = static_cast<float>(CodeAt<Remaining>(0x005fe090u)(session));
    }
    RowConstruction final{&panel, RowKind::FinishTimed, &columnCell, nullptr, &racerCell,
        nullptr, nullptr, nullptr, 0, 0, NFS_AT(rdata_008A1CEC)};
    BuildRow(final);
}
void PostRaceResultsScreen::BuildDetailedColumn(volatile unsigned& columnCell, volatile unsigned& racerCell) {
    PublishColumnHeadings();
    // 59752C/530: hold the arguments only after all heading callbacks.
    const int column = static_cast<int>(columnCell);
    auto* const racer = reinterpret_cast<PostRaceRacer*>(racerCell);
    auto& panel = Panel(static_cast<unsigned>(column));
    static_cast<volatile StatsPanel*>(&panel)->field_10 =
        reinterpret_cast<char*>(static_cast<volatile PostRaceRacer*>(racer)->name);
    const unsigned kind = static_cast<volatile PostRaceResultsScreen*>(this)->raceKind;
    switch (kind) {
    case 0: case 2: BuildSplitRows(panel, racer, columnCell, racerCell); break;
    case 1: case 3: {
        int lap = 0;
        while (lap < static_cast<int>(static_cast<volatile Session*>(post_race::CurrentSession())->parameters->LapCount())) {
            const int rank = race::Rank_5dc320(post_race::CurrentSession(), lap, column, 1);
            auto* const currentRacer = reinterpret_cast<volatile PostRaceRacer*>(racerCell);
            const unsigned char retired = currentRacer->retired;
            columnCell = static_cast<unsigned>(rank);
            if (retired != 0 && rank <= 1) columnCell = ~0u;
            volatile unsigned allocation = 0;
            RowConstruction state{&panel, RowKind::Lap, &allocation, &columnCell, nullptr,
                nullptr, nullptr, nullptr, lap, column, NFS_AT(rdata_008A1D08)};
            BuildRow(state);
            ++lap;
        }
        break;
    }
    case 5: BuildCheckpointRows(panel, column); break;
    case 4: BuildTimedRows(panel, racer, column, columnCell, racerCell); break;
    default: break;
    }
}
} // namespace nfs::frontend
