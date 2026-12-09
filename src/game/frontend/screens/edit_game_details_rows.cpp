#include "core/original_data/shared/online_mixed_operands.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/packages/package_manager.h"
#include "core/hook.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/feobject.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/frontend/screens/edit_game_details.h"

#include "core/fill.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned char Allowed_576a20(unsigned);
unsigned char Any_576790(unsigned, unsigned, unsigned);
void MarkSubtree(void*);
void* NFS_THISCALL FindByName_5b5b70(void*, const char*);
void* NFS_THISCALL FindByName_5b7580(void*, const char*);
void* NFS_THISCALL SlotAt1c_78bcc0(void*);
void* NFS_THISCALL SlotAt_5dc930(void*, unsigned);
}
namespace nfs::str {
int FormatIgnoringSize(char*, int, const char*, ...);
int ParseInt(const char*, int);
unsigned HashUpperUnsigned(const char*);
}
namespace nfs::sweep09 { unsigned NFS_THISCALL SumFields04(void*); }
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }

namespace nfs::frontend {
namespace {

__attribute__((naked, noipa))
void NFS_THISCALL RestoreRaceModeChoiceDispatch(RaceModeChoice*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(rdata_0089CAA0, 0x38)) : "memory");
}

template<class T> volatile T& Borrow(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(Opaque(base)) + offset);
}
void* Profile() { return *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90)); }
void* TrackDatabase() { return *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceDatabase::Address()); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }

// Each inline lookup captures the stack before strlen; fallback reads that
// captured stack again after FindByName. This differs from holding the engine.
void* InlineOwner(const char* name, void* capturedStack, bool* nonempty = nullptr) {
    if (nonempty != nullptr) *nonempty = false;
    if (name == nullptr) return nullptr;
    auto** stack = static_cast<void**>(capturedStack);
    const char* walk = name;
    while (*walk != '\0') { ++walk; asm("" : "+r"(walk)); }
    if (walk == name) return nullptr;
    if (nonempty != nullptr) *nonempty = true;
    if (*reinterpret_cast<volatile int*>(NFS_AT(bss_0091D218)) > 0) {
        using Find = void* NFS_THISCALL(void*, const char*);
        return CodeAt<Find>(0x00591d90u)(FEPackageManager::Current(), name);
    }
    void* engine = *static_cast<void* volatile*>(static_cast<void*>(stack));
    void* found = FindByName_5b5b70(reinterpret_cast<void*>(reinterpret_cast<unsigned>(engine) + 0xd8), name);
    if (found != nullptr) return found;
    return FindByName_5b7580(*static_cast<void* volatile*>(static_cast<void*>(stack)), name);
}
void ClearOnOwner(void* owner, unsigned widgetKey, unsigned entryKey) {
    if (owner == nullptr) return;
    void* widget = static_cast<FEPackage*>(owner)->FindObjectByHash(widgetKey);
    if (widget == nullptr) return;
    using Entry = void* NFS_THISCALL(void*, unsigned);
    void* entry = static_cast<::nfs::frontend::FEObject*>(widget)->FindScript(reinterpret_cast<const void*>(entryKey));
    if (entry == nullptr) return;
    static_cast<::nfs::frontend::FEObject*>(widget)->MakeScriptCurrent(entry, 0);
    static_cast<volatile OptionWidgetEntry*>(entry)->elapsed = 0;
}
bool ArmInlineControl(const char* package, unsigned key, void* stack) {
    bool nonempty;
    void* owner = InlineOwner(package, stack, &nonempty);
    if (owner == nullptr) return nonempty;
    void* widget = static_cast<FEPackage*>(owner)->FindObjectByHash(key);
    if (widget == nullptr) return nonempty;
    const unsigned flags = Borrow<unsigned>(widget, 0x1c);
    const int kind = Borrow<int>(widget, 0x18);
    Borrow<unsigned>(widget, 0x1c) = flags | 0x02400001u;
    if (kind != 5) return nonempty;
    void* child = Borrow<void*>(widget, 0x64);
    int left = Borrow<int>(widget, 0x60);
    while (left > 0) {
        MarkSubtree(child);
        child = Borrow<void*>(child, 4);
        --left;
    }
    return nonempty;
}
}

void EditGameDetails::Append(OptionRowLink* head, OptionRowLink* link) {
    head = Opaque(head);
    link = Opaque(link);
    OptionRowLink* tail = static_cast<volatile OptionRowLink*>(head)->previous;
    static_cast<volatile OptionRowLink*>(tail)->next = link;
    static_cast<volatile OptionRowLink*>(head)->previous = link;
    static_cast<volatile OptionRowLink*>(link)->previous = tail;
    static_cast<volatile OptionRowLink*>(link)->next = head;
}
RaceModeChoice* EditGameDetails::ModeOf(OptionRowLink* link) {
    return link != nullptr ? reinterpret_cast<RaceModeChoice*>(reinterpret_cast<unsigned>(link) - 4u) : nullptr;
}
OptionRowLink* EditGameDetails::LinkOf(RaceModeChoice* choice) {
    return choice != nullptr ? &choice->link : nullptr;
}
OptionRowLink* EditGameDetails::StepLink(OptionRowLink* link, OptionRowLink* head, bool forward) {
    link = Opaque(link);
    OptionRowLink* next = forward ? static_cast<volatile OptionRowLink*>(link)->next
                                 : static_cast<volatile OptionRowLink*>(link)->previous;
    if (next == head)
        next = forward ? static_cast<volatile OptionRowLink*>(head)->next
                       : static_cast<volatile OptionRowLink*>(head)->previous;
    return next;
}
void EditGameDetails::BuildOptionRows(char* text) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    for (int number = 1; number <= 10; ++number) {
        OptionRow* row = OptionRow::Allocate();
        str::FormatIgnoringSize(text, 0x20, Text(NFS_AT(rdata_0089DB94)), number);
        const char* const package = fields->base.packageName;  // Before hashing.
        const unsigned key = str::HashUpperUnsigned(text);
        void* widget = nullptr;
        if (void* owner = package != nullptr ? InlineOwner(package, CurrentOptionScreenStack()) : nullptr) {
            void* found = static_cast<FEPackage*>(owner)->FindObjectByHash(key);
            if (found != nullptr && Borrow<unsigned>(found, 0x18) == 2) widget = found;
        }
        // 53B042 writes link.next before link.previous, even for a null link.
        OptionRow::AppendWidget(row, widget, false);
        options.AdoptRow(row);
    }
}
void EditGameDetails::BuildModes() {
    for (unsigned kind = 0; kind < 3; ++kind) {
        auto* choice = static_cast<RaceModeChoice*>(::nfs::memory::runtime::Allocate(sizeof(RaceModeChoice)));
        if (choice != nullptr) {
            static_cast<volatile RaceModeChoice*>(choice)->table = NFS_AT(rdata_0089CAA0, 0x38);
            static_cast<volatile RaceModeChoice*>(choice)->kind = kind;
        }
        auto* fields = static_cast<volatile RaceModeChoice*>(Opaque(choice));
        switch (fields->kind) {
            case 0: fields->nameKey = 0xb94fd70e; fields->widgetTag = 0x2521e5eb; break;
            case 1: fields->nameKey = 0x034fa2c1; fields->widgetTag = 0xe9638d3e; break;
            case 2: fields->nameKey = 0x6f547e4c; fields->widgetTag = 0xaaab31e9; break;
        }
        // Unlike iterator conversion, construction adds four on null too.
        Append(&modes, reinterpret_cast<OptionRowLink*>(reinterpret_cast<unsigned>(Opaque(choice)) + 4u));
    }
}
void EditGameDetails::BuildTrackCatalogues() {
    for (unsigned index = 0; index < sweep09::SumFields04(TrackDatabase()); ++index) {
        auto* track = static_cast<const race::RaceParameters*>(SlotAt_5dc930(TrackDatabase(), index));
        if (Any_576790(4, track->EventHash(), 0) == 0) continue;
        if (Allowed_576a20(track->EventHash()) == 0) continue;
        OptionRowLink* head;
        if (track->RaceType() == 1) head = &circuits;
        else if (track->RaceType() == 0) head = &sprints;
        else if (track->RaceType() == 2) head = &drags;
        else continue;
        auto* choice = static_cast<RaceTrackChoice*>(::nfs::memory::runtime::Allocate(sizeof(RaceTrackChoice)));
        if (choice != nullptr) {
            auto* fields = static_cast<volatile RaceTrackChoice*>(choice);
            fields->track = track;
            fields->enabled = 1;
            fields->unk_10 = 0;
        }
        Append(head, reinterpret_cast<OptionRowLink*>(Opaque(choice)));
    }
}
EditGameDetails::RoomSettings EditGameDetails::ReadRoomSettings() {
    void* session = SlotAt1c_78bcc0(sweep13::GetSingleton_79bac0());
    const char* settings = reinterpret_cast<const char*>(reinterpret_cast<unsigned>(session) + 0x90u);
    const int tag = str::ParseInt(::nfs::net::ParameterLookup::Find(settings, Text(NFS_AT(onlineEventKey))), 0);
    const unsigned char laps = static_cast<unsigned char>(str::ParseInt(
        ::nfs::net::ParameterLookup::Find(settings, Text(NFS_AT(onlineLapCountKey))), 0));
    const unsigned char racers = static_cast<unsigned char>(str::ParseInt(
        ::nfs::net::ParameterLookup::Find(settings, Text(NFS_AT(onlineMSettingKey))), 0));
    auto* database = static_cast<race::RaceDatabase*>(TrackDatabase());
    return {database->FindByEventHash(static_cast<unsigned>(tag)), tag, laps, racers};
}
void EditGameDetails::RestoreMode(const race::RaceParameters* chosen) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    fields->mode = ModeOf(fields->modes.next);
    for (;;) {
        const unsigned kind = chosen->RaceType();
        if (static_cast<volatile RaceModeChoice*>(Opaque(fields->mode))->kind == kind) break;
        fields->mode = ModeOf(StepLink(LinkOf(fields->mode), &modes, true));
    }
    const char* const package = fields->base.packageName;
    const unsigned mark = static_cast<volatile RaceModeChoice*>(Opaque(fields->mode))->widgetTag;
    if (void* owner = package != nullptr ? InlineOwner(package, CurrentOptionScreenStack()) : nullptr) {
        auto* widget = reinterpret_cast<RaceModeWidget*>(static_cast<FEPackage*>(owner)->FindObjectByHash(
            0xceb82625u));
        if (widget != nullptr) {
            auto* record = static_cast<volatile RaceModeWidget*>(widget);
            if (record->kind == 1 && record->tag != mark) {
                const unsigned flags = record->flags | 0x02400000u;
                record->tag = mark;
                record->flags = flags;
            }
        }
    }
    auto* datum = OptionTextDatum::Allocate();
    const unsigned key = static_cast<volatile RaceModeChoice*>(Opaque(fields->mode))->nameKey;
    OptionTextDatum::AppendColumn(datum, ::nfs::frontend::language::LookupText(key));
    options.AppendDatum(datum);
    options.EnableDatum(datum);
}
void EditGameDetails::RestoreTrack(const RoomSettings& settings) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    auto* firstDrag = reinterpret_cast<RaceTrackChoice*>(fields->drags.next);
    auto* firstCircuit = reinterpret_cast<RaceTrackChoice*>(fields->circuits.next);
    auto* firstSprint = reinterpret_cast<RaceTrackChoice*>(fields->sprints.next);
    fields->drag = firstDrag;
    fields->circuit = firstCircuit;
    fields->sprint = firstSprint;
    fields->selectedTrack = nullptr;
    switch (settings.chosen->RaceType()) {
        case 0: fields->selectedTrack = fields->sprint; break;
        case 1: fields->selectedTrack = fields->circuit; break;
        case 2: fields->selectedTrack = fields->drag; break;
    }
    while (static_cast<int>(static_cast<volatile RaceTrackChoice*>(Opaque(fields->selectedTrack))->track->EventHash()) != settings.tag) {
        OptionRowLink* head;
        switch (settings.chosen->RaceType()) {
            case 0: head = &sprints; break;
            case 1: head = &circuits; break;
            case 2: head = &drags; break;
            default: continue;
        }
        fields->selectedTrack = reinterpret_cast<RaceTrackChoice*>(StepLink(
            reinterpret_cast<OptionRowLink*>(fields->selectedTrack), head, true));
    }
}
void EditGameDetails::AddCaption(const char* text, bool enabled) {
    auto* datum = OptionTextDatum::Allocate();
    OptionTextDatum::AppendColumn(datum, text);
    options.AppendDatum(datum);
    if (enabled) options.EnableDatum(datum);
    else options.DisableDatum(datum);
}
void EditGameDetails::ClearWidgetEntry(unsigned widgetKey, unsigned entryKey) {
    const char* package = static_cast<volatile EditGameDetails*>(this)->base.packageName;
    if (package == nullptr) return;
    void* stack = CurrentOptionScreenStack();
    ClearOnOwner(ScreenPackageStack::FindPackage(
        static_cast<const ScreenPackageStack*>(stack), package), widgetKey, entryKey);
}
void* EditGameDetails::ClearInlineWidgetPair(unsigned first, unsigned second, unsigned entry,
                                           bool prepareControls) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    const char* package = fields->base.packageName;
    void* stack = nullptr;
    bool nonempty = false;
    if (package != nullptr) {
        stack = CurrentOptionScreenStack();
        ClearOnOwner(InlineOwner(package, stack, &nonempty), first, entry);
    }
    // Empty-name edges retain the captured stack; other edges reload before
    // the second package load (53B678/53B67E and the matching later pairs).
    if (package == nullptr || nonempty) stack = CurrentOptionScreenStack();
    package = fields->base.packageName;
    ClearOnOwner(InlineOwner(package, stack, &nonempty), second, entry);
    if (prepareControls && nonempty) stack = CurrentOptionScreenStack();
    return stack;
}
void* EditGameDetails::PublishFlags() {
    const unsigned offsets[] = {0x142, 0x15f, 0x143};
    unsigned char* flags[] = {&traffic, &catchUp, &collision};
    void* stack = nullptr;
    for (unsigned index = 0; index < 3; ++index) {
        *static_cast<volatile unsigned char*>(flags[index]) = Borrow<unsigned char>(Profile(), offsets[index]);
        auto* datum = OptionTextDatum::Allocate();
        const unsigned key = Borrow<unsigned char>(Profile(), offsets[index]) != 0 ? 0x417b2604u : 0x70dfe5c2u;
        OptionTextDatum::AppendColumn(datum, ::nfs::frontend::language::LookupText(key));
        options.AppendDatum(datum);
        const bool enabled = Borrow<unsigned char>(Profile(), 0x141) == 0;
        if (enabled) options.EnableDatum(datum); else options.DisableDatum(datum);
        const unsigned entry = enabled ? 0x6ebbfb68u : 0x00163c76u;
        stack = ClearInlineWidgetPair(0x4709e256u + index, 0x4b4e388eu + index, entry, index == 2);
    }
    return stack;
}
void EditGameDetails::PublishInitialCaptions(const RoomSettings& settings, char* text) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    FormatTrackName(text, 0x20);
    AddCaption(text, true);
    fields->racers = settings.racers;
    str::FormatIgnoringSize(text, 0x20, Text(NFS_AT(rdata_0089D748, 0x1c)), settings.racers);
    AddCaption(text, true);
    ClearInlineWidgetPair(0x4709e252, 0x4b4e388a, 0x6ebbfb68);
    auto* profileDatum = OptionTextDatum::Allocate();
    const unsigned key = Borrow<unsigned char>(Profile(), 0x141) != 0 ? 0x70e01038u : 0x417b25e4u;
    OptionTextDatum::AppendColumn(profileDatum, ::nfs::frontend::language::LookupText(key));
    options.AppendDatum(profileDatum);
    options.DisableDatum(profileDatum);
    ClearInlineWidgetPair(0x4709e253, 0x4b4e388b, 0x00163c76);
    FormatTrackLength(text, 0x20);
    AddCaption(text, false);
    ClearInlineWidgetPair(0x4709e254, 0x4b4e388c, 0x00163c76);
    fields->laps = settings.laps;
    str::FormatIgnoringSize(text, 0x20, Text(NFS_AT(rdata_0089D748, 0x1c)), settings.laps);
    auto* datum = OptionTextDatum::Allocate();
    const char* caption = settings.chosen->RaceType() == 1 ? text : ::nfs::frontend::language::LookupText(0x7f2f7ad6u);
    OptionTextDatum::AppendColumn(datum, caption);
    options.AppendDatum(datum);
    const bool enabled = settings.chosen->RaceType() == 1 && Borrow<unsigned char>(Profile(), 0x141) == 0;
    if (enabled) options.EnableDatum(datum); else options.DisableDatum(datum);
    const unsigned entry = enabled ? 0x6ebbfb68u : 0x00163c76u;
    ClearInlineWidgetPair(0x4709e255, 0x4b4e388d, entry);
}
void EditGameDetails::ArmControls(void* stack) {
    auto* fields = static_cast<volatile EditGameDetails*>(this);
    const char* package = fields->base.packageName;
    if (ArmInlineControl(package, 0x28462c80u, stack)) stack = CurrentOptionScreenStack();
    package = fields->base.packageName;
    ArmInlineControl(package, 0xb51549b8u, stack);
    auto* child = static_cast<volatile SliderRowList*>(&options)->selectedRow;
    if (child != nullptr) child->SelectScript(0x249db7b7u);
    options.RefreshLayout(1);
}
void EditGameDetails::SetupRows() {
    char text[0x20];
    ZeroWordsBlock(text, 8);
    BuildOptionRows(text);
    BuildModes();
    BuildTrackCatalogues();
    const RoomSettings settings = ReadRoomSettings();
    RestoreMode(settings.chosen);
    RestoreTrack(settings);
    PublishInitialCaptions(settings, text);
    void* stack = PublishFlags();
    ArmControls(stack);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00523190, nfs::frontend::RestoreRaceModeChoiceDispatch);
NFS_DIAGNOSTIC_CODE(0x00523190, nfs::frontend::RestoreRaceModeChoiceDispatch);
NFS_BIND_CODE(0x00523170,
    nfs::memory::DeleteOwnedStorage<0x00523170, &nfs::frontend::RestoreRaceModeChoiceDispatch>);
NFS_DIAGNOSTIC_CODE(0x00523170,
    nfs::memory::DeleteOwnedStorage<0x00523170, &nfs::frontend::RestoreRaceModeChoiceDispatch>);
