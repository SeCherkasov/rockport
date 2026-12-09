#include "game/race/database/race_bin.h"
#include "game/race/database/race_database.h"

#include "core/original.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/instances/default_value.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_records.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
void NFS_THISCALL Register_5fa860(void* self);
}

namespace nfs::race {
namespace {
constexpr unsigned kBaselineUnlocks = 0xbaf89280u;

struct InitializeBin {
    RaceBin* bin;
    bool armed;
};

void ReleaseFailedBin(void* payload) {
    auto& operation = *static_cast<InitializeBin*>(payload);
    if (operation.armed) {
        operation.armed = false;
        operation.bin->attributes.Release();
    }
}

// Native address walks use unsigned wrap, including base minus one record.
// Keys of zero enumerate the run instead of matching one bin number.
template <class Record>
Record* NextRecord(unsigned previous, unsigned end, unsigned key) {
    for (;;) {
        previous += sizeof(Record);
        if (previous >= end) { return nullptr; }
        auto* const record = reinterpret_cast<Record*>(previous);
        if (key == 0 || record->binNumber == key) { return record; }
    }
}
}  // namespace

const unsigned* RaceBin::ValueOrDefault(unsigned key, unsigned index) {
    void* const value = attributes.ValuePointer(key, static_cast<int>(index));
    return static_cast<const unsigned*>(value != nullptr ? value
                                                       : attrib::DefaultValuePtr(4));
}

void RaceBin::RegisterVaultWithoutImage() {
    // The native caller reads the vault field separately for each stage.
    const volatile RaceBin* const current = this;
    if (current->vault != nullptr &&
        static_cast<const volatile attrib::GameplayVault*>(current->vault)->image == nullptr) {
        attrib::Register_5fa860(current->vault);
    }
}

unsigned RaceBin::BaselineUnlockCount() {
    return attrib::ValueCount<kBaselineUnlocks>(&attributes);
}

unsigned RaceBin::BaselineUnlockKey(unsigned index) {
    return *ValueOrDefault(kBaselineUnlocks, index);
}

RaceBin* RaceBin::Initialize(unsigned collectionKey) {
    attributes.BindByKey(0x5cea9d46u, collectionKey, 8, 0, nullptr);
    vault = nullptr;
    // 5e9c1b arms the handle after vault is cleared and before progress.
    InitializeBin operation{this, true};
    const auto initialize = [](void* payload) {
        auto& operation = *static_cast<InitializeBin*>(payload);
        RaceBin& bin = *operation.bin;
        const unsigned zero = 0;
        __builtin_memcpy(&bin.matched, &zero, sizeof(zero));
        const unsigned name = *bin.ValueOrDefault(0x93fd9fdau, 0);
        if (name != 0) {
            attrib::GameplayVault* const found = attrib::GameplayManager::Current()->FindVault(
                reinterpret_cast<const char*>(name));
            bin.vault = found;
            found->flags |= 2u;
        }
        operation.armed = false;
    };
    platform::RunWithRuntimeCleanup(initialize, ReleaseFailedBin, &operation);
    return this;
}

unsigned RaceBin::EventHash(unsigned listKey, unsigned index) {
    const unsigned key = *ValueOrDefault(listKey, index);
    RaceParameters* const race = RaceDatabase::Current()->FindByCollectionKey(key);
    return race != nullptr ? race->EventHash() : 0;
}

const char* RaceBin::Name(unsigned index) {
    const char* text = reinterpret_cast<const char*>(*ValueOrDefault(0xe244f26bu, index));
    if (text != nullptr && *text == '*') { ++text; }
    return text;
}

unsigned RaceBin::StoreProgress(unsigned* output) const {
    unsigned word;
    __builtin_memcpy(&word, &matched, sizeof(word));
    *output = word;
    return 4;
}

unsigned RaceBin::LoadProgress(const unsigned* input) {
    const unsigned word = *input;
    __builtin_memcpy(&matched, &word, sizeof(word));
    return 4;
}

void RaceBin::RefreshProgress() {
    unsigned enabledCount = 0;
    unsigned index = 0;
    if (attrib::ValueCount<0xa7ef40efu>(&attributes) != 0) {
        do {
            const unsigned key = *ValueOrDefault(0xa7ef40efu, index);
            RaceParameters* const race = RaceDatabase::Current()->FindByCollectionKey(key);
            const unsigned hash = race != nullptr ? race->EventHash() : 0;
            // EventHash can replace the global directory and score table.
            RaceScore* const score = RaceDatabase::Current()->FindOrClaimScore(hash);
            if ((score->flags & 2u) != 0) { ++enabledCount; }
            ++index;
        } while (index < attrib::ValueCount<0xa7ef40efu>(&attributes));
    }

    unsigned matchedCount = 0;
    const unsigned* key = ValueOrDefault(0x6ce23062u, 0);
    auto* manager = attrib::GameplayManager::Current();
    unsigned base = reinterpret_cast<unsigned>(manager->field_a8);
    unsigned count = manager->field_a4;
    auto* milestone = NextRecord<attrib::MilestoneRecord>(
        base - sizeof(attrib::MilestoneRecord), base + count * sizeof(attrib::MilestoneRecord), *key);
    while (milestone != nullptr) {
        if (milestone->phase == attrib::MilestonePhase::Reached) { ++matchedCount; }
        key = ValueOrDefault(0x6ce23062u, 0);
        manager = attrib::GameplayManager::Current();
        base = reinterpret_cast<unsigned>(manager->field_a8);
        count = manager->field_a4;
        milestone = NextRecord<attrib::MilestoneRecord>(reinterpret_cast<unsigned>(milestone),
            base + count * sizeof(attrib::MilestoneRecord), *key);
    }

    key = ValueOrDefault(0x6ce23062u, 0);
    manager = attrib::GameplayManager::Current();
    base = reinterpret_cast<unsigned>(manager->field_b0);
    count = manager->field_ac;
    auto* trap = NextRecord<attrib::SpeedTrapRecord>(
        base - sizeof(attrib::SpeedTrapRecord), base + count * sizeof(attrib::SpeedTrapRecord), *key);
    while (trap != nullptr) {
        // The original tests the low byte, not the whole flags word.
        if ((*reinterpret_cast<const unsigned char*>(&trap->flags) & 4u) != 0) { ++matchedCount; }
        key = ValueOrDefault(0x6ce23062u, 0);
        manager = attrib::GameplayManager::Current();
        count = manager->field_ac;
        base = reinterpret_cast<unsigned>(manager->field_b0);
        trap = NextRecord<attrib::SpeedTrapRecord>(reinterpret_cast<unsigned>(trap),
            base + count * sizeof(attrib::SpeedTrapRecord), *key);
    }
    // Keep the two original half-word publications in their original order.
    static_cast<volatile RaceBin*>(this)->matched = static_cast<unsigned short>(matchedCount);
    static_cast<volatile RaceBin*>(this)->enabled = static_cast<unsigned short>(enabledCount);
}
}  // namespace nfs::race
