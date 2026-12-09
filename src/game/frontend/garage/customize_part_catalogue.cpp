#include "game/car/original_data/car_resource_slots.h"
#include "game/init/build_identity.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/car/render/car_part_name_resolver.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/customization_part_offers.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/car/parts/carpart.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned char Any_576700(unsigned, int, int, unsigned, unsigned char);
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);
}
namespace nfs::render { void* NFS_THISCALL FindRecord_500bc0(void*, unsigned); }
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::sweep22 { unsigned char AnyRecordCheck_58a8d0(unsigned, unsigned, void*, unsigned, unsigned); }

namespace nfs::frontend {
namespace {
struct __attribute__((may_alias)) RideSelector {
    unsigned char unk_00[0x10];
    unsigned char recordIndex;
};
static_assert(offsetof(RideSelector, recordIndex) == 0x10);

struct __attribute__((may_alias)) CustomizationState {
    unsigned char unk_00[0xAC];
    unsigned catalogueFlags;
    unsigned char unk_B0[0x364];
    unsigned char recordTable[1];
};
static_assert(offsetof(CustomizationState, catalogueFlags) == 0xAC);
static_assert(offsetof(CustomizationState, recordTable) == 0x414);

struct __attribute__((may_alias)) CustomizationWorld {
    unsigned char unk_00[0x10];
    CustomizationState* state;
};
static_assert(offsetof(CustomizationWorld, state) == 0x10);

struct __attribute__((may_alias)) PartLevels {
    unsigned char unk_00[0x134];
    unsigned bits;
    unsigned Tier(unsigned category) const {
        // The native category is not range checked; preserve DWORD wrapping.
        return *reinterpret_cast<const volatile unsigned*>(
            reinterpret_cast<unsigned>(this) + 0x118u + category * 4u);
    }
};
static_assert(offsetof(PartLevels, bits) == 0x134);

struct __attribute__((may_alias)) CatalogueGuard {
    unsigned char unk_00[0xC];
    unsigned mask;
};
static_assert(offsetof(CatalogueGuard, mask) == 0xC);

using FirstPart = void* NFS_THISCALL(void*, unsigned, unsigned, int, int);
using NextPart = void* NFS_THISCALL(void*, void*, unsigned, unsigned, int, int);
using Group = unsigned(int, int);
using Field = unsigned NFS_THISCALL(void*, unsigned, unsigned);
using VinylHash = unsigned(void*, unsigned, int);
using Score = unsigned NFS_THISCALL(void*, void*);

unsigned Live(const unsigned& value) { return static_cast<const volatile unsigned&>(value); }

CustomizationState* CurrentState() {
    auto* world = *reinterpret_cast<CustomizationWorld* volatile*>(NFS_AT(bss_0091CF90));
    return static_cast<volatile CustomizationWorld*>(world)->state;
}

void* RideBucket(CustomizationState* state, void* ride) {
    const unsigned char which = static_cast<volatile RideSelector*>(ride)->recordIndex;
    return RecordAt_56f100(reinterpret_cast<void*>(reinterpret_cast<unsigned>(state) + 0x414u), which);
}

bool CatalogueContains(void* part) {
    auto* guard = *reinterpret_cast<CatalogueGuard* volatile*>(NFS_AT(data_00905E9C));
    return (reinterpret_cast<unsigned>(part) & static_cast<volatile CatalogueGuard*>(guard)->mask) != 0;
}

bool MatchesKindFilter(void* part, unsigned rank, unsigned kind, const unsigned& wantedArgument) {
    constexpr unsigned nameKey = 0xebb03e66u;
    if (kind == 0x17u) {
        const unsigned hash = ::nfs::car::CarPartNameResolver::ForPart(
            static_cast<const ::nfs::car::CarPart*>(part), 0, 1);
        return hash != 0 && render::FindRecord_500bc0(
            ::nfs::file::StreamPackLoaderState::Solid(), hash) != nullptr;
    }
    if (kind == 0x42u) {
        const unsigned wanted = Live(wantedArgument);
        return wanted == 0 || CodeAt<Field>(0x00747ae0u)(part, nameKey, 0) == wanted;
    }
    if (kind == 0x4Du) {
        const unsigned layer = CodeAt<VinylHash>(0x007493a0u)(part, rank, 1);
        const bool known = render::FindRecord_500bc0(
            ::nfs::file::StreamPackLoaderState::Texture(), layer) != nullptr;
        const unsigned name = CodeAt<Field>(0x00747ae0u)(part, nameKey, 0);
        const bool restricted = name == str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008B516C)));
        if (!known) return false;
        const unsigned wanted = Live(wantedArgument);
        const unsigned char flags = static_cast<volatile car::CarPart*>(part)->field_5;
        if ((flags & 0x1Fu) != wanted) return false;
        return !restricted || init::BuildIdentity::BlackEditionFlag() != 0;
    }
    return true;
}

bool IsTierGroup(unsigned group) {
    return group == 0x2Cu || group == 0x2Eu || group == 0x30u;
}

unsigned TierForGroup(unsigned group) {
    return group == 0x2Cu ? 1u : (group == 0x2Eu ? 2u : 3u);
}

bool CanOfferPart(void* part, unsigned kind, unsigned group) {
    if (IsTierGroup(group)) {
        const unsigned tier = TierForGroup(group);
        return ::nfs::frontend::customization_mode::IsBackRoom() == 0 || Any_576700(2, group, tier, 0, 1) != 0;
    }
    if (::nfs::frontend::customization_mode::IsBackRoom() != 0)
        return sweep22::AnyRecordCheck_58a8d0(2, kind, part, 0, 1) != 0;
    const unsigned flags = static_cast<volatile CustomizationState*>(CurrentState())->catalogueFlags;
    if ((flags & (1u << 14)) != 0) return true;
    return (static_cast<volatile car::CarPart*>(part)->field_5 & 0xE0u) != 0xE0u;
}

SelectablePartRecord* CreateCatalogueRow(void* part, unsigned kind, unsigned group) {
    auto* row = static_cast<SelectablePartRecord*>(::nfs::memory::runtime::Allocate(0x2C));
    if (row != nullptr) {
        // The ordinary tier byte is read after the allocation callback.
        const unsigned tier = IsTierGroup(group) ? TierForGroup(group)
            : static_cast<volatile car::CarPart*>(part)->field_5 >> 5;
        row->InitializeCataloguePart(part, kind, tier);
    }
    // Native allocation failure still runs selection/scoring and the stores.
    return ::nfs::Opaque(row);
}
}  // namespace

bool CarCustomizeManager::IsInstalledPart(SelectablePartRecord* row, unsigned& kind,
                                         const unsigned& kindArgument) {
    auto* fields = static_cast<volatile CarCustomizeManager*>(this);
    auto* part = static_cast<volatile SelectablePartRecord*>(row);
    if (part->disabled == 0) {
        CustomizationState* state = CurrentState();
        void* ride = fields->field_4;
        const unsigned slot = part->code;
        void* bucket = RideBucket(state, ride);
        void* currentRide = fields->field_4;
        const unsigned rank = FindCarRenderRecordIndex(currentRide);
        void* installed = ElementForIndex_56f250(bucket, rank, slot);
        void* candidate = part->record;
        // Native borrows EBP for the bucket, then restores the caller's kind.
        kind = Live(kindArgument);
        return installed == candidate;
    }
    const unsigned char bitField = part->bitField;
    const unsigned category = part->category;
    CustomizationState* state = CurrentState();
    void* ride = fields->field_4;
    auto* bucket = static_cast<PartLevels*>(RideBucket(state, ride));
    if (bitField != 0)
        return (static_cast<volatile PartLevels*>(bucket)->bits & (1u << (category & 31u))) != 0;
    const unsigned tier = part->kind;
    return tier == bucket->Tier(category);
}

void CarCustomizeManager::FinishSelectablePart(SelectablePartRecord* row, unsigned& kind,
                                              const unsigned& kindArgument,
                                              SelectablePartList* const& listArgument) {
    unsigned flags = 1;
    if (CustomizationPartOffers::SelectionStatus(row, 0) != 0) {
        flags = 2;
    } else if (static_cast<unsigned char>(
                   CustomizationPartOffers::ProgressStatus(row, 0)) != 0) {
        flags = 3;
    }
    if (row != nullptr && IsInstalledPart(row, kind, kindArgument)) flags |= 0x10;
    else if (FindMatchingPart(row) != nullptr) flags |= 0x20;
    auto* fields = static_cast<volatile SelectablePartRecord*>(row);
    fields->flags = flags;
    const unsigned score = CodeAt<Score>(0x007aef70u)(Instance(), row);
    auto* list = static_cast<SelectablePartList* const volatile&>(listArgument);
    fields->score = score;
    list->Append(row);
}

void CarCustomizeManager::CollectSelectableParts(const unsigned& kindArgument,
                                                SelectablePartList* const& listArgument,
                                                const unsigned& wantedArgument) {
    auto* singleton = static_cast<volatile CarCustomizeManager*>(Instance());
    void* ride = singleton->field_4;
    const unsigned rank = ride != nullptr ? FindCarRenderRecordIndex(ride) : 0xFFFFFFFFu;
    unsigned kind = Live(kindArgument);
    void* catalogue = reinterpret_cast<void*>(NFS_AT(carPartTableCatalog));
    void* part = CodeAt<FirstPart>(0x00747e10u)(catalogue, rank, kind, 0, -1);
    const unsigned group = CodeAt<Group>(0x005768a0u)(kind, 0);
    while (CatalogueContains(part)) {
        if (MatchesKindFilter(part, rank, kind, wantedArgument) && CanOfferPart(part, kind, group)) {
            SelectablePartRecord* row = CreateCatalogueRow(part, kind, group);
            FinishSelectablePart(row, kind, kindArgument, listArgument);
        }
        part = CodeAt<NextPart>(0x00747e30u)(catalogue, part, rank, kind, 0, -1);
    }
}
void NFS_THISCALL CollectPartRows_7af4f0(void* self, unsigned kind, void* list,
                                       unsigned wanted) {
    static_cast<CarCustomizeManager*>(self)->CollectSelectableParts(
        kind, reinterpret_cast<SelectablePartList* const&>(list), wanted);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007af4f0, nfs::frontend::CollectPartRows_7af4f0);
NFS_DIAGNOSTIC_CODE(0x007af4f0, nfs::frontend::CollectPartRows_7af4f0);
