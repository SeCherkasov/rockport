#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/race/status/race_status.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/screens/postraceresultsscreen.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race { void* NFS_THISCALL RecordAt_5dbed0(void*, unsigned); }
namespace nfs::stl { void* FindPairByKey_5d51f0(const void*, const void*, unsigned); }
namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::frontend {
void ClearSubtree(void*);
void MarkSubtree(void*);
void* SelectByName(const char*, const void*);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
bool CurrentChildHasKey_524a10(const char*, const void*, const void*);
void NFS_THISCALL StatsPanel_Draw(void*, unsigned);
namespace {
using Dispose = void NFS_THISCALL(void*, int);
using Rebuild = void NFS_THISCALL(void*, unsigned, void*);
struct Pair { unsigned key; void* object; };
static_assert(offsetof(Pair, object) == 4);
Pair* FindRacer(unsigned key) {
    const int count = *reinterpret_cast<volatile int*>(NFS_AT(bss_0092FEB0, 0xc));
    auto* const first = *reinterpret_cast<Pair* volatile*>(NFS_AT(bss_0092FEB0, 4));
    const auto end = reinterpret_cast<const void*>(reinterpret_cast<unsigned>(first) +
        static_cast<unsigned>(count) * 8u);
    return static_cast<Pair*>(stl::FindPairByKey_5d51f0(first, end, key));
}
void* Screens() { return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController)); }
struct Construction {
    PostRaceResultsScreen* screen;
    void* setup;
    volatile int stage = -1;
};
void ReleaseRemaining(void*);
void ReleaseOne(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 2) state.screen->summary.Destroy();
    else if (stage == 1) {
        ::nfs::array::DestroyElements(state.screen->panels, 0x18, 16,
                                    &StatsPanel::DestroyElement);
    } else if (stage == 0) state.screen->base.Destroy();
}
void ReleaseRemaining(void* payload) {
    if (static_cast<Construction*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}
const void* Key(unsigned value) { return reinterpret_cast<const void*>(value); }
// Keeps the last two lookup words pending across the variadic formatter.
// The package is read after Hash, as in 57D6B8 and 596879.
__attribute__((naked, noinline)) void LookupRowGroup(StatsPanel*) {
    asm volatile(
        "pushl %esi\n\tmovl 8(%esp), %esi\n\t"
        "pushl $1\n\tmovl 12(%esi), %eax\n\tpushl $0x1744b3\n\t"
        "pushl %eax\n\tpushl $" NFS_ASM_AT(rdata_008A0EFC, +0x0, 0x008a0efc) "\n\t"
        "call " NFS_ASM_CODE(5714240) "\n\t"
        "movl 20(%esi), %ecx\n\taddl $8, %esp\n\t"
        "pushl %eax\n\tpushl %ecx\n\t"
        "call " NFS_ASM_CODE(5392672) "\n\t"
        "addl $16, %esp\n\tpopl %esi\n\tret\n\t");
}
// The inlined plain-summary path loads count before disarming its row credit.
__attribute__((naked, noinline)) void LookupRowGroupDisarming(StatsPanel*, volatile int*) {
    asm volatile(
        "pushl %esi\n\tmovl 8(%esp), %esi\n\tmovl 12(%esp), %edx\n\t"
        "movl 12(%esi), %eax\n\tpushl $1\n\tpushl $0x1744b3\n\t"
        "pushl %eax\n\tpushl $" NFS_ASM_AT(rdata_008A0EFC, +0x0, 0x008a0efc) "\n\t"
        "movl $-1, (%edx)\n\tcall " NFS_ASM_CODE(5714240) "\n\t"
        "addl $8, %esp\n\tpushl %eax\n\tpushl 20(%esi)\n\t"
        "call " NFS_ASM_CODE(5392672) "\n\t"
        "addl $16, %esp\n\tpopl %esi\n\tret\n\t");
}
__attribute__((naked, noinline)) const char* LookupColumn(StatsPanel*, unsigned, unsigned) {
    asm volatile(
        "pushl %esi\n\tmovl 8(%esp), %esi\n\tmovl 12(%esp), %edx\n\t"
        "movl 16(%esp), %eax\n\tpushl %eax\n\tpushl %edx\n\t"
        "pushl $" NFS_ASM_AT(numberedNameFormat, +0x0, 0x008a0dac) "\n\t"
        "call " NFS_ASM_CODE(5714240) "\n\t"
        "movl 20(%esi), %ecx\n\tpushl %eax\n\tpushl %ecx\n\t"
        "call " NFS_ASM_CODE(5394912) "\n\t"
        "addl $20, %esp\n\tpopl %esi\n\tret\n\t");
}
// 5A1A13 leaves child/flag pending while the held package's row is hashed.
__attribute__((naked, noinline)) void SelectVisibleRow(const char*, int) {
    asm volatile(
        "pushl %esi\n\tmovl 8(%esp), %esi\n\tmovl 12(%esp), %eax\n\t"
        "pushl $1\n\tpushl $0x16a259\n\tpushl %eax\n\t"
        "pushl $" NFS_ASM_AT(rdata_008A0EFC, +0x0, 0x008a0efc) "\n\tcall " NFS_ASM_CODE(5714240) "\n\t"
        "addl $8, %esp\n\tpushl %eax\n\tpushl %esi\n\t"
        "call " NFS_ASM_CODE(5392672) "\n\taddl $16, %esp\n\tpopl %esi\n\tret\n\t");
}
}

namespace post_race {
Session* CurrentSession() { return *reinterpret_cast<Session* volatile*>(::nfs::race::PublishedRaceStatus::Address()); }
Database* CurrentDatabase() { return *reinterpret_cast<Database* volatile*>(NFS_AT(bss_0091CF90)); }
PostRaceRacer* RacerAt(unsigned index) {
    return static_cast<PostRaceRacer*>(race::RecordAt_5dbed0(CurrentSession(), index));
}
bool IsOnline() {
    const unsigned flags = static_cast<volatile Database*>(CurrentDatabase())->flags;
    return (flags & 0x48u) != 0;
}
void ResetPanel(StatsPanel& panel) {
    auto* const anchor = reinterpret_cast<Link*>(&panel.field_4);
    auto* node = static_cast<volatile Link*>(anchor)->next;
    while (node != anchor) {
        auto* const fields = static_cast<volatile Link*>(node);
        auto* const next = fields->next;
        auto* const previous = fields->previous;
        static_cast<volatile Link*>(previous)->next = next;
        static_cast<volatile Link*>(next)->previous = previous;
        auto* const carrier = Opaque(reinterpret_cast<unsigned char*>(node) - 4);
        if (carrier != nullptr) {
            auto* const table = *reinterpret_cast<Dispose** volatile*>(carrier);
            table[0](carrier, 1);
        }
        node = static_cast<volatile Link*>(anchor)->next;
    }
    *reinterpret_cast<volatile unsigned*>(panel.pad_8 + 4) = 1;
}
void SelectRowGroup(StatsPanel& panel) { LookupRowGroup(&panel); }
void SelectRowGroupDisarming(StatsPanel& panel, volatile int& credit) {
    LookupRowGroupDisarming(&panel, &credit);
}
void* Splice(StatsPanel& panel, void* entry) {
    auto* const node = Opaque(entry != nullptr ? reinterpret_cast<Link*>(
        static_cast<unsigned char*>(entry) + 4) : nullptr);
    auto* const anchor = reinterpret_cast<Link*>(&panel.field_4);
    auto* const tail = static_cast<volatile Link*>(anchor)->previous;
    static_cast<volatile Link*>(tail)->next = node;
    static_cast<volatile Link*>(anchor)->previous = node;
    static_cast<volatile Link*>(node)->previous = tail;
    static_cast<volatile Link*>(node)->next = anchor;
    auto* const count = reinterpret_cast<volatile unsigned*>(panel.pad_8 + 4);
    *count = *count + 1;
    return node;
}
void* Append(StatsPanel& panel, void* const volatile& entryCell) {
    SelectRowGroup(panel);
    // 57D6C5: the actual caller cell is loaded only after Select returns.
    void* const entry = entryCell;
    return Splice(panel, entry);
}
const char* ColumnWidget(StatsPanel& panel, unsigned columnName) {
    const unsigned line = CurrentLine(panel);
    return ColumnWidgetAtLine(panel, columnName, line);
}
unsigned CurrentLine(StatsPanel& panel) {
    return *reinterpret_cast<volatile unsigned*>(panel.pad_8 + 4);
}
const char* ColumnWidgetAtLine(StatsPanel& panel, unsigned columnName, unsigned line) {
    return LookupColumn(&panel, columnName, line);
}
}

void PostRaceResultsScreen::InitializeSummary() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    fields->field_1ac = NFS_AT(rdata_008A15B4, 8);
    fields->field_1b0 = &summary.field_4;
    fields->field_1b4 = &summary.field_4;
    fields->field_1b8 = 1;
    fields->field_1bc = NFS_AT(sharedZeroSentinel);
    fields->field_1c0 = NFS_AT(sharedZeroSentinel);
    fields->waitingDialog = 0;
    fields->stateByte = 0;
}
void PostRaceResultsScreen::InitializeRaceState(post_race::Session* session) {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    fields->racerCount = ::nfs::race::RaceStatus::ReadRacerCount(
        reinterpret_cast<const ::nfs::race::RaceStatus*>(session));
    fields->winner = -1;
    fields->selectedRacer = -1;
    fields->lapCount = static_cast<volatile post_race::Session*>(post_race::CurrentSession())->parameters->LapCount();
    fields->unk_1dc = 0;
    const auto* const parameters = static_cast<volatile post_race::Session*>(post_race::CurrentSession())->parameters;
    const int kind = parameters != nullptr ? static_cast<int>(parameters->RaceType()) : -1;
    fields->raceKind = kind;
    fields->page = 0;
    fields->selectedRecord = nullptr;
    fields->visibleRows = 11;
    fields->finalByte = 0;
    fields->titleKey = 0x6f2315c4u;
    fields->base.field_c = 0;
    if (kind == 4) fields->page = 2;
}
void PostRaceResultsScreen::ChooseInitialRacer() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    for (int index = 0; index < fields->racerCount; ++index) {
        auto* const racer = post_race::RacerAt(index);
        auto* const record = static_cast<volatile PostRaceRacer*>(racer);
        const unsigned key = record->key;
        if (key == 0) continue;
        auto* const found = FindRacer(key);
        if (found == nullptr || static_cast<volatile Pair*>(found)->object == nullptr ||
            fields->selectedRacer != -1) continue;
        void* object = nullptr;
        const unsigned freshKey = record->key;
        if (freshKey != 0) {
            auto* const again = FindRacer(freshKey);
            if (again != nullptr) object = static_cast<volatile Pair*>(again)->object;
        }
        object = Opaque(object);
        using Ask = unsigned char NFS_THISCALL(void*);
        auto* const table = *reinterpret_cast<Ask** volatile*>(object);
        if (table[0x24 / 4](object) != 0) {
            fields->selectedRecord = racer;
            fields->selectedRacer = index;
            break;
        }
    }
}
void PostRaceResultsScreen::PublishInitialState() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    for (unsigned index = 0; index != 16; ++index)
        static_cast<volatile StatsPanel*>(&panels[index])->field_14 = const_cast<char*>(fields->base.packageName);
    fields->summary.field_14 = const_cast<char*>(fields->base.packageName);
    Refresh();
    if (post_race::IsOnline()) {
        const char* const package = fields->base.packageName;
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(Screens()), 0x5e5b26a1u, package, 0);
        SelectChildByKey_524920(fields->base.packageName, Key(0x7d913050u), Key(0x1ca7c0u), 0);
        SelectChildByKey_524920(fields->base.packageName, Key(0x77ce0364u), Key(0x3826a28u), 0);
    }
}
PostRaceResultsScreen* PostRaceResultsScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        auto* const self = state.screen;
        self->base.Initialize(state.setup);
        state.stage = 0;
        static_cast<volatile PostRaceResultsScreen*>(self)->base.table = NFS_AT(rdata_008A16D0, 0x38);
        ::nfs::array::ConstructElements(self->panels, 0x18, 16,
            CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x0058e0c0u),
            &StatsPanel::DestroyElement);
        self->InitializeSummary();
        // 5A6F48 precedes arm2; vector/list credits become active together.
        auto* const session = post_race::CurrentSession();
        asm volatile("" : : "r"(session) : "memory");
        state.stage = 2;
        self->InitializeRaceState(session);
        self->ChooseInitialRacer();
        self->PublishInitialState();
        state.stage = -1;
    }, ReleaseRemaining, &state);
    return this;
}

void PostRaceResultsScreen::FindFinishedRacer() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    for (int index = 0; index < fields->racerCount; ++index) {
        auto* const racer = static_cast<volatile PostRaceRacer*>(post_race::RacerAt(index));
        if (racer->finished != 0 && racer->place == 1) {
            fields->winner = index;
            break;
        }
    }
}
void PostRaceResultsScreen::PublishRowVisibility() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    if (static_cast<int>(fields->visibleRows) > 0) {
        for (int index = 1;; ++index) {
            const char* const package = fields->base.packageName;
            SelectVisibleRow(package, index);
            const unsigned kind = fields->page;
            const bool hide = kind == 1 || (kind == 2 && fields->raceKind == 4);
            const char* const owner = fields->base.packageName;
            const unsigned key = str::HashFormatted(reinterpret_cast<const char*>(NFS_AT(rdata_008A26BC)), index);
            void* const column = SelectByName(owner, Key(key));
            if (hide) MarkSubtree(column); else ClearSubtree(column);
            const int bound = static_cast<int>(fields->visibleRows);
            if (index >= bound) break;
        }
    }
    const unsigned keys[] = {0x586ab4a6u, 0x44ac8987u, 0x30ee5e68u};
    for (unsigned key : keys)
        MarkSubtree(SelectByName(fields->base.packageName, Key(key)));
}
void PostRaceResultsScreen::RebuildPage() {
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    const unsigned kind = fields->page;
    if (kind > 2) return;
    StatsPanel* panel;
    if (kind == 0) {
        panel = &summary;
        post_race::ResetPanel(*panel);
        BuildSummary();
    } else {
        panel = &Panel(static_cast<unsigned>(fields->selectedRacer));
        post_race::ResetPanel(*panel);
        PostRaceRacer* racer = post_race::RacerAt(fields->selectedRacer);
        int column = fields->selectedRacer;
        if (kind == 2) {
            // Own native boundary's scratch cells still exist as the two words
            // passed by this caller; public fronts pass the external originals.
            unsigned columnCell = static_cast<unsigned>(column);
            unsigned racerCell = reinterpret_cast<unsigned>(racer);
            BuildDetailedColumn(columnCell, racerCell);
        } else CodeAt<Rebuild>(0x005970e0u)(this, column, racer);
        panel = &Panel(static_cast<unsigned>(fields->selectedRacer));
    }
    StatsPanel_Draw(panel, fields->racerCount);
}
StatsPanel& PostRaceResultsScreen::Panel(unsigned index) {
    // Native LEA uses wrapping 32-bit arithmetic, including selectedRacer == -1.
    return *Opaque(reinterpret_cast<StatsPanel*>(reinterpret_cast<unsigned>(this) +
        0x2cu + index * 0x18u));
}
void PostRaceResultsScreen::PublishOfflineSelection() {
    if (post_race::IsOnline()) return;
    auto* const fields = static_cast<volatile PostRaceResultsScreen*>(this);
    if (!CurrentChildHasKey_524a10(fields->base.packageName, Key(0x445a862bu), Key(0x5079c8f8u)))
        SelectChildByKey_524920(fields->base.packageName, Key(0x445a862bu), Key(0x5079c8f8u), 1);
}
void PostRaceResultsScreen::Refresh() {
    FindFinishedRacer();
    PublishRowVisibility();
    RebuildPage();
    PublishOfflineSelection();
}
} // namespace nfs::frontend
