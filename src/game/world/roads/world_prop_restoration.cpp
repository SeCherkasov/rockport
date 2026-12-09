#include "game/car/physics/vehicle_registries.h"
#include "game/race/status/race_publication.h"
#include "game/array/original_data/impact_object_registry.h"
#include "game/world/roads/world_prop_restoration.h"
#include "game/anim/world_scene/animated_prop_reset.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include <cstddef>

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::world {
namespace {

struct WorldProp;
struct RestorationInterface;
using RestoreInterfaceFn = void NFS_THISCALL(RestorationInterface*);
using RequestRestoreFn = unsigned char NFS_THISCALL(RestorationInterface*, int);
using RestorePropFn = void NFS_THISCALL(WorldProp*);

// These are witnessed prefixes and slots, not allocation-size declarations.
struct RestorationTable {
    unsigned char unk_0[8];
    RestoreInterfaceFn* restore;
    unsigned char unk_c[8];
    RequestRestoreFn* requestsRestore;
};
struct __attribute__((may_alias)) RestorationInterface {
    const RestorationTable* volatile table;
};
struct WorldPropTable {
    unsigned char unk_0[0x60];
    RestorePropFn* restore;
};
struct __attribute__((may_alias)) WorldProp {
    const WorldPropTable* volatile table;
    void* volatile interfaces;
};
struct __attribute__((may_alias)) PropRegistryPrefix {
    unsigned unk_0;
    WorldProp* volatile* entries;
    unsigned unk_8;
    int count;
};
struct __attribute__((may_alias)) WorldStatePrefix {
    unsigned char unk_0[0x1960];
    int mode;
};
static_assert(offsetof(RestorationTable, restore) == 8);
static_assert(offsetof(RestorationTable, requestsRestore) == 0x14);
static_assert(offsetof(WorldPropTable, restore) == 0x60);
static_assert(offsetof(WorldProp, interfaces) == 4);
static_assert(offsetof(PropRegistryPrefix, entries) == 4);
static_assert(offsetof(PropRegistryPrefix, count) == 0xc);
static_assert(offsetof(WorldStatePrefix, mode) == 0x1960);
static_assert(sizeof(unsigned) == 4 && sizeof(int) == 4);

struct PropBounds {
    unsigned begin;
    unsigned end;
};

struct PropRange {
    unsigned cursor;
    unsigned end;

    bool Empty() const { return cursor == end; }
    WorldProp* Current() const {
        return *reinterpret_cast<WorldProp* volatile*>(cursor);
    }
    void Advance(unsigned nextEnd) {
        cursor += 4u;
        end = nextEnd;
    }
};

class PropRegistryView {
public:
    explicit PropRegistryView(unsigned address)
        : registry_(reinterpret_cast<volatile PropRegistryPrefix*>(address)) {}

    unsigned Begin() const {
        return reinterpret_cast<unsigned>(registry_->entries);
    }
    PropBounds SampleBounds() const {
        const unsigned begin = Begin();
        return CountedBounds(begin);
    }
    PropBounds CountedBounds(unsigned begin) const {
        const int count = registry_->count;
        // Native LEA/equality also covers negative counts and address wrapping.
        return {begin, begin + static_cast<unsigned>(count) * 4u};
    }

private:
    volatile PropRegistryPrefix* registry_;
};

RestorationInterface* FindRestorationInterface(WorldProp* object, unsigned key) {
    using FindFn = void* NFS_THISCALL(void*, unsigned);
    return static_cast<RestorationInterface*>(
        Named<FindFn>(&nfs::stl::SortedFindValue8)(object->interfaces, key));
}

struct RegistryPass {
    unsigned finalBegin;
    bool hadEntries;
};

RegistryPass RestoreInterfaces(PropRegistryView registry, unsigned key) {
    PropBounds bounds = registry.SampleBounds();
    PropRange range{bounds.begin, bounds.end};
    const bool hadEntries = !range.Empty();
    while (!range.Empty()) {
        auto* const found = FindRestorationInterface(range.Current(), key);
        if (found != nullptr) found->table->restore(found);

        // The cursor is held, but both bounds are fresh after each callback.
        bounds = registry.SampleBounds();
        range.Advance(bounds.end);
    }
    return {bounds.begin, hadEntries};
}

void RestoreRequestingProps(PropRange range, unsigned key) {
    while (!range.Empty()) {
        auto* const object = range.Current();
        auto* const found = FindRestorationInterface(object, key);
        if (found != nullptr && found->table->requestsRestore(found, 4) != 0)
            object->table->restore(object);
        range.Advance(range.end);
    }
}

}  // namespace

__attribute__((noipa)) void WorldPropRestoration::RestoreBeforeFinalCallback() {
    const PropRegistryView primary(NFS_AT(worldModelRegistry));
    const PropRegistryView secondary(NFS_AT(impactObjectRegistry));
    const unsigned primaryKey = CodeAddress(0x00620fe0u);

    const RegistryPass primaryPass = RestoreInterfaces(primary, primaryKey);
    const RegistryPass secondaryPass = RestoreInterfaces(
        secondary, CodeAddress(0x00402830u));

    // 74D3AF is reached only after a nonempty secondary pass. Otherwise EAX
    // carries the primary begin sampled by the first pass's final bound test.
    unsigned primaryBegin = primaryPass.finalBegin;
    if (secondaryPass.hadEntries) primaryBegin = primary.Begin();
    auto* const state = *reinterpret_cast<WorldStatePrefix* volatile*>(
        ::nfs::race::PublishedRaceStatus::Address());
    if (state != nullptr && static_cast<volatile WorldStatePrefix*>(state)->mode == 1) {
        // Native takes the primary count only after the state predicate, and
        // freezes this third range across all of its callbacks.
        const PropBounds bounds = primary.CountedBounds(primaryBegin);
        RestoreRequestingProps({bounds.begin, bounds.end}, primaryKey);
    }

    nfs::attrib::GameplayManager::Current()->RestorePursuitBreakerIcons(-1);
    anim::AnimatedPropReset::CloseTollBoothArms();
}

// No arguments or pending words: keep the caller's return address and the
// final callee's raw answer without assigning it an unproved return type.
__attribute__((naked)) void WorldPropRestoration::RestoreAll() {
    asm volatile("call %P[stages]\n\tjmp " NFS_ASM_CODE(6758912)
                 : : [stages] "i"(&RestoreBeforeFinalCallback) : "memory");
}

}  // namespace nfs::world
