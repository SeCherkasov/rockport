#include "game/race/status/race_publication.h"
#include "core/hook.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/race/objects/gameplay_object.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/parameters/race_parameters.h"
#include "core/original.h"
#include "core/hash.h"
#include "core/original_data/shared/objects.h"


namespace nfs::race {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
void Reload(attrib::GameplayVault* item) {
    // A callback may replace the loader or the second item. Neither is cached
    // across a call to the first item's loader.
    ::nfs::attrib::GameplayManager::Current()->LoadVault(
        item);
}
}

void NFS_THISCALL RaceParameters::RefreshEntry(RaceParameters* parameters) {
    parameters->Refresh();
}

unsigned RaceParameters::DependencyReadinessReply() const {
    const auto* state = static_cast<const volatile RaceParameters*>(this);
    const unsigned first = reinterpret_cast<unsigned>(state->firstPending);
    if (first != 0 && Global<const volatile unsigned>(first) == 0) {
        return first & 0xffffff00u;
    }
    const unsigned second = reinterpret_cast<unsigned>(state->secondPending);
    const unsigned ready = second == 0 || Global<const volatile unsigned>(second) != 0;
    // Native MOV/XOR AL retain the final pending pointer's upper three bytes.
    return (second & 0xffffff00u) | ready;
}

bool RaceParameters::DependenciesReady() const {
    return static_cast<unsigned char>(DependencyReadinessReply()) != 0;
}

unsigned NFS_THISCALL RaceParameters::DependenciesReadyEntry(const RaceParameters* self) {
    return self->DependencyReadinessReply();
}

void RaceParameters::Refresh() const {
    if (attrib::GameplayVault* const first = firstPending) {
        if (first->image == nullptr) { Reload(first); }
    }
    if (attrib::GameplayVault* const second = secondPending) {
        if (second->image == nullptr) { Reload(second); }
    }
}

const void* RaceParameters::Attribute(unsigned key, int index,
                                      unsigned width) const {
    if (void* const value = ::nfs::attrib::GetValuePtr(attributes, key, index)) {
        return value;
    }
    return ::nfs::attrib::DefaultValuePtr(width);
}

unsigned char RaceParameters::ReadFlag(unsigned key, unsigned bit) const {
    if (const PackedRaceRecord* const packed = record) {
        return static_cast<unsigned char>((packed->flags >> bit) & 1u);
    }
    return Read<unsigned char>(key);
}

unsigned RaceParameters::CollectionKey() const {
    if (const PackedRaceRecord* const packed = record) {
        return packed->collectionKey;
    }
    Refresh();
    return attributes->Key();
}

unsigned char RaceParameters::IsCollectorsEdition() const {
    if (const PackedRaceRecord* const packed = record) {
        // This entry reads a byte, unlike the other packed flag readers.
        return reinterpret_cast<const unsigned char*>(&packed->flags)[2] & 1u;
    }
    return Read<unsigned char>(0x637584feu);
}

long double RaceParameters::ForceHeatLevel() const {
    return static_cast<long double>(Read<int>(0xe4211f4fu));
}

void* RaceParameters::Shortcut(int index) const {
    const unsigned key = Read<unsigned>(0x7b6d296eu, index);
    return GameplayObjectRegistry::FindRoute(key);
}

void* RaceParameters::LinkedRoute(int index) const {
    const unsigned key = Read<unsigned>(0xf380286bu, index);
    return GameplayObjectRegistry::FindRoute(key);
}

const char* RaceParameters::BarrierName(int index) const {
    const char* name = Read<const char*>(0xe244f26bu, index);
    if (name != nullptr && *name == '*') { ++name; }
    return name;
}

unsigned char RaceParameters::BarrierHasPrefix(int index) const {
    const char* const name = Read<const char*>(0xe244f26bu, index);
    if (name == nullptr) { return 0; }
    return static_cast<unsigned char>(*name == '*');
}

unsigned RaceParameters::KnockoutsPerLap() const {
    return Read<unsigned>(0x181462dau);
}

unsigned NFS_THISCALL RaceParameters::KnockoutsPerLapEntry(
    const RaceParameters* parameters) {
    return parameters->KnockoutsPerLap();
}

void* RaceParameters::Activity() const {
    if (const PackedRaceRecord* const packed = record) {
        return GameplayObjectRegistry::FindActivity(packed->collectionKey);
    }
    Refresh();
    const unsigned key = ::nfs::attrib::HandleGetCollectionKey(attributes);
    return GameplayObjectRegistry::FindActivity(key);
}

void* RaceParameters::OpponentCharacter(int index) const {
    Refresh();
    // OverrideOpponents deliberately performs its own refresh when no packed
    // record exists; the callback sequence is observable.
    if (OverrideOpponents() != 0 &&
        *reinterpret_cast<const int*>(
            static_cast<const char*>(Global<const void*>(::nfs::race::PublishedRaceStatus::Address())) + 0x1964) != 2) {
        return GameplayObjectRegistry::FindCharacter(
            ::nfs::HashStringLower(reinterpret_cast<const char*>(NFS_AT(rdata_008A3BA4))));
    }
    const unsigned key = *static_cast<const unsigned*>(Attribute(0x5839fa1au, index, 4));
    return GameplayObjectRegistry::FindCharacter(key);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005fa920, nfs::race::RaceParameters::RefreshEntry);
NFS_DIAGNOSTIC_CODE(0x005fa920, nfs::race::RaceParameters::RefreshEntry);
NFS_BIND_CODE(0x005fa960, nfs::race::RaceParameters::RefreshEntry);
NFS_DIAGNOSTIC_CODE(0x005fa960, nfs::race::RaceParameters::RefreshEntry);
NFS_BIND_CODE(0x005fc6e0, nfs::race::RaceParameters::KnockoutsPerLapEntry);
NFS_DIAGNOSTIC_CODE(0x005fc6e0, nfs::race::RaceParameters::KnockoutsPerLapEntry);

NFS_BIND_CODE(0x005e3a00, nfs::race::RaceParameters::DependenciesReadyEntry);
NFS_DIAGNOSTIC_CODE(0x005e3a00, nfs::race::RaceParameters::DependenciesReadyEntry);
