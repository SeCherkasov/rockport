#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/packages/package_manager.h"
#include "game/net/sessions/session_record_lookup.h"
#include "core/fill.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/ea_messenger.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep17 {
int RewindRoster_8377b0(void* self);
using RewindRoster_8377b0Fn = int(void* self);
}  // namespace nfs::sweep17

namespace nfs::frontend {
void NFS_THISCALL MarkPeer_592710(void* self, void* item);
void NFS_THISCALL SelectInEveryChild_586760(void* self, const void* key);
void NFS_THISCALL SettleOptionRowWidgets_54bd20(void* self);
void* BuildRecordSummary_513bc0(void* destination, void* record);
void* NFS_THISCALL FindByName_5b5b70(void* self, const char* name);
void* NFS_THISCALL FindByName_5b7580(void* self, const char* name);
void* NFS_THISCALL PushEntry_5868e0(void* self, void* node);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::str {
int Compare(const char* left, const char* right);
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str
namespace nfs::sweep22 {
void NFS_THISCALL DropRing_586d40(void* self);
}  // namespace nfs::sweep22

namespace nfs::frontend {
namespace {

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

using RowRecord = OptionSessionSummary;

constexpr unsigned kRecord = 0x58u / 4u;
constexpr unsigned kFlag = 0x2cu / 4u;
constexpr unsigned kName = 0x5cu / 4u;

using CopyFn = char*(char* destination, const char* source);
using CompareFn = int(const char* left, const char* right);

using SingletonFn = void*();

using SelectChildFn = void NFS_THISCALL(void* self, const void* key);

using PlainFn = void NFS_THISCALL(void* self);

using BuildTextFn = void NFS_THISCALL(void* self, const char* text,
                                      unsigned second);

using PushEntryFn = void* NFS_THISCALL(void* self, void* node);

using MarkPeerFn = void NFS_THISCALL(void* self, void* item);

using HashFormattedFn = unsigned(const char* format, ...);



using FindNameFn = void* NFS_THISCALL(void* owner, const char* name);


using FindEntryFn = void* NFS_THISCALL(void* self, const void* key);

using MakeCurrentFn = void NFS_THISCALL(void* self, void* entry, char force);

using SetTextFn = int(const char* name, unsigned key, const char* format, ...);

using ActivateFn = void NFS_THISCALL(void* self, unsigned char flag);


using SummaryFn = void*(void* destination, void* record);

using IndexOfFn = unsigned NFS_THISCALL(void* self, void* item);

using SelectIndexFn = void NFS_THISCALL(void* self, int index);

using SettleFn = void NFS_THISCALL(void* self);

struct __attribute__((may_alias)) MessengerDatum {
    unsigned table;
    OptionRowLink link;
    OptionRowLink columns;
    unsigned char enabled;
    unsigned char unk_15[3];
    char name[0x20];
    int sourceIndex;
    unsigned char active;
    unsigned char unk_3d[3];
};
static_assert(sizeof(MessengerDatum) == 0x40);
static_assert(offsetof(MessengerDatum, name) == 0x18);
static_assert(offsetof(MessengerDatum, sourceIndex) == 0x38);

MessengerDatum* MakeRow() {
    auto* datum = static_cast<MessengerDatum*>(memory::runtime::Allocate(sizeof(MessengerDatum)));
    if (datum == nullptr) return Opaque(datum);
    auto* fields = static_cast<volatile MessengerDatum*>(datum);
    fields->columns.next = &datum->columns;
    fields->columns.previous = &datum->columns;
    fields->enabled = 1;
    fields->table = NFS_AT(rdata_0089E134, 0x14);
    fields->sourceIndex = -1;
    fields->active = 1;
    return datum;
}

void SelectAndClear(const char* screen, unsigned widget, unsigned key) {
    if (screen == nullptr) {
        return;
    }
    if (::nfs::TextLength(screen) == 0u) {
        return;
    }

    void* owner = nullptr;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        owner = FEPackageManager::Current()->FindPackage(screen);
    } else {
        void* const registry = At<void*>(NFS_OBJ(publishedFrontendController), 0);
        owner = ::nfs::Named<FindNameFn>(&::nfs::frontend::FindByName_5b5b70)(
            static_cast<unsigned char*>(registry) + 0xd8, screen);
        if (owner == nullptr) {
            owner = ::nfs::Named<FindNameFn>(&::nfs::frontend::FindByName_5b7580)(registry, screen);
        }
    }
    if (owner == nullptr) {
        return;
    }

    void* const node = static_cast<FEPackage*>(owner)->FindObjectByHash(widget);
    if (node == nullptr) {
        return;
    }
    void* const entry = static_cast<::nfs::frontend::FEObject*>(node)->FindScript(reinterpret_cast<const void*>(key));
    if (entry == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(node)->MakeScriptCurrent(entry, 0);
    At<unsigned>(entry, 0x10) = 0u;
}

void RebuildSummary(void* self, RowRecord& record) {
    unsigned char* const subject = At<unsigned char*>(self, 0x68) + 0x18;
    void* const asked = ::nfs::net::SessionRecordLookup::FindByKey(
        ::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)(), subject);
    ::nfs::Named<SummaryFn>(&::nfs::frontend::BuildRecordSummary_513bc0)(&record, asked);
    PublishMessengerSelection(static_cast<OnlineEAMessenger*>(self), record);
}

}  // namespace

void* OnlineEAMessenger::RebuildRoster(const volatile unsigned& announce) {
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);
    void* const self = this;

    if (At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) < 2) {
        return nullptr;
    }

    char name[0x20];
    ::nfs::FillBytes(name, 0, sizeof name);

    RowRecord record;

    unsigned char* const holder = static_cast<unsigned char*>(fields->roster.selectedDatum);
    if (holder != nullptr) {
        unsigned char* const text = ::nfs::Opaque(holder + 0x18);
        if (text != nullptr) {
            ::nfs::CodeAt<CopyFn>(0x00460c70u)(
                name, reinterpret_cast<const char*>(text));
        }
    }

    ::nfs::Named<::nfs::sweep17::RewindRoster_8377b0Fn>(&::nfs::sweep17::RewindRoster_8377b0)(
        At<void*>(::nfs::Named<SingletonFn>(&::nfs::frontend::SingletonAt9b4c08)(), 0xf8));

    if (*reinterpret_cast<const volatile unsigned char*>(&announce) != 0) {
        void* const widget = fields->roster.selectedRow;
        if (widget != nullptr) {
            ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectInEveryChild_586760)(
                widget, reinterpret_cast<const void*>(0x7ab5521au));
        }
        fields->firstRecord = 0u;
    }

    PublishCategory();
    ::nfs::Named<PlainFn>(&::nfs::sweep22::DropRing_586d40)(
        &roster);

    int index = fields->firstRecord;
    fields->visibleCount = 0u;
    fields->recordCursor = 0u;

    while (index < 0x64) {
        OptionSessionSummary* output = &record;
        NextRecord(output);
        if (record.words[kRecord] == 0u) {
            break;
        }

        MessengerDatum* const row = MakeRow();
        ::nfs::CodeAt<BuildTextFn>(0x0051dcf0u)(
            row, reinterpret_cast<const char*>(&record.words[kName]), 0u);

        static_cast<volatile MessengerDatum*>(row)->sourceIndex = index;
        ::nfs::CodeAt<CopyFn>(0x00460c70u)(
            row->name,
            reinterpret_cast<const char*>(&record.words[kName]));
        static_cast<volatile MessengerDatum*>(row)->active =
            static_cast<unsigned char>(record.words[kFlag] != 0u);

        const int built = fields->visibleCount;
        if (built <= 8) {
            unsigned rowIndex = static_cast<unsigned>(built);
            PublishMessengerStatus(this, rowIndex, record);
        }

        void* const list = &roster;
        ::nfs::Named<PushEntryFn>(&::nfs::frontend::PushEntry_5868e0)(list, row);
        ::nfs::Named<MarkPeerFn>(&::nfs::frontend::MarkPeer_592710)(list, row);

        fields->visibleCount = fields->visibleCount + 1;
        ++index;
    }

    if (fields->visibleCount <= 8) {
        for (int row = fields->visibleCount + 1; row <= 9; ++row) {
            const char* screen = fields->base.packageName;
            SelectAndClear(screen,
                           ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
                               Text(NFS_AT(rdata_0089E21C)), row),  // "STATUS_%dA"
                           0x0016a259u);

            screen = fields->base.packageName;
            SelectAndClear(screen,
                           ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
                               Text(NFS_AT(rdata_0089DD60)), row),  // "STATUS_%d"
                           0x0016a259u);

            screen = fields->base.packageName;
            SelectAndClear(screen,
                           ::nfs::Named<HashFormattedFn>(&::nfs::str::HashFormatted)(
                               Text(NFS_AT(rdata_0089E20C)), row),  // "GROUP_FLAG_%d"
                           0x0016a259u);
        }
    }

    ::nfs::frontend::FormatPackageText(
        fields->base.packageName, 0xa0ed7306u,
        reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));

    if (*reinterpret_cast<const volatile unsigned char*>(&announce) != 0) {
        void* const list = &roster;
        ::nfs::CodeAt<ActivateFn>(0x0059b710u)(list, 1);
        if (fields->visibleCount != 0) {
            void* const cursor = At<void*>(list, 0x2c);
            if (cursor != nullptr) {
                ::nfs::Named<SelectChildFn>(&::nfs::frontend::SelectInEveryChild_586760)(
                    cursor, reinterpret_cast<const void*>(0x249db7b7u));
            }
            // 0x0055F50E: the same pointer-plus-offset test the head makes.
            unsigned char* const subject =
                ::nfs::Opaque(static_cast<unsigned char*>(fields->roster.selectedDatum) + 0x18);
            if (subject != nullptr) {
                RebuildSummary(self, record);
            }
        }
    }

    if (fields->visibleCount == 0) {
        SelectAndClear(fields->base.packageName, 0x06745352u, 0x0016a259u);
    }

    // 0x0055F5F6: `jle` over a signed count, and the buffer must not be empty.
    if (fields->visibleCount > 0 && name[0] != '\0') {
        unsigned char* const first = reinterpret_cast<unsigned char*>(fields->roster.data.previous);
        unsigned char* link =
            ::nfs::Opaque(first != nullptr ? first - 4 : nullptr);

        for (unsigned step = 0u; step < fields->roster.viewPosition; ++step) {
            if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                    reinterpret_cast<const char*>(link + 0x18), name) == 0) {
                void* const list = &roster;
                const unsigned at =
                    ::nfs::CodeAt<IndexOfFn>(0x00586ca0u)(list, link);
                ::nfs::CodeAt<SelectIndexFn>(0x005a8d10u)(
                    list, static_cast<int>(at) - 1);
                break;
            }
            unsigned char* const next = At<unsigned char*>(link, 4);
            link = ::nfs::Opaque(next != nullptr ? next - 4 : nullptr);
        }
    }

    ::nfs::frontend::FormatPackageText(fields->base.packageName,
                                              0xb2037bdcu, "%d",
                                              fields->visibleCount);

    if (fields->visibleCount != 0) {
        RebuildSummary(self, record);
        ::nfs::Named<SettleFn>(&::nfs::frontend::SettleOptionRowWidgets_54bd20)(self);
    }

    return reinterpret_cast<void*>(fields->recordCount);

}
} // namespace nfs::frontend
