#include "game/render/textures/replacement_texture_tables.h"

#include "core/opaque.h"
#include "game/render/legacy/defragfixer.h"

namespace nfs::render {
namespace {

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

struct __attribute__((may_alias)) Registration {
    ReplacementTextureRecord* volatile records;
    unsigned short volatile count;
    unsigned short volatile references;
};

static_assert(sizeof(Registration) == 8);
static_assert(offsetof(Registration, count) == 4);
static_assert(offsetof(Registration, references) == 6);

constexpr unsigned kRegistrationCount = 182;

constinit Registration replacementTextureRegistrations[kRegistrationCount]{};
constinit unsigned replacementTextureRegistrationCount{};

Registration* RegistrationAt(unsigned index) {
    return ::nfs::Opaque(replacementTextureRegistrations + index);
}

volatile unsigned& LiveCount() {
    return replacementTextureRegistrationCount;
}

int RecordCount(const Registration& entry) {
    return static_cast<short>(entry.count);
}

}  // namespace

void ReplacementTextureTables::Add(void* table, unsigned short count) {
    Registration* freeEntry = nullptr;
    for (unsigned index = 0; index < kRegistrationCount; ++index) {
        auto* const entry = RegistrationAt(index);
        if (freeEntry == nullptr && entry->records == nullptr) {
            freeEntry = entry;
            continue;
        }
        if (entry->records == table) {
            const unsigned short references = entry->references;
            entry->references = static_cast<unsigned short>(references + 1u);
            return;
        }
    }
    // A full registry follows the original null-slot write. Do not create a
    // new capacity policy at this resource-compatibility boundary.
    const unsigned liveCount = LiveCount();
    LiveCount() = liveCount + 1u;
    freeEntry->records = static_cast<ReplacementTextureRecord*>(table);
    freeEntry->count = count;
    freeEntry->references = 1;
}

void ReplacementTextureTables::Remove(void* table) {
    for (unsigned index = 0; index < kRegistrationCount; ++index) {
        auto* const entry = RegistrationAt(index);
        if (entry->records == table) {
            const unsigned short references =
                static_cast<unsigned short>(entry->references - 1u);
            entry->references = references;
            if (references == 0) {
                entry->records = nullptr;
                const unsigned liveCount = LiveCount();
                LiveCount() = liveCount - 1u;
            }
            return;
        }
    }
}

void ReplacementTextureTables::Invalidate(unsigned textureAddress) {
    for (unsigned slot = 0; slot < kRegistrationCount; ++slot) {
        auto* const entry = RegistrationAt(slot);
        if (entry->records == nullptr || RecordCount(*entry) <= 0) continue;
        int index = 0;
        do {
            // Both cells are reloaded: the write may alias the registry.
            auto* const record = reinterpret_cast<volatile ReplacementTextureRecord*>(
                reinterpret_cast<unsigned>(entry->records) +
                static_cast<unsigned>(index) * sizeof(ReplacementTextureRecord));
            if (record->textureAddress == textureAddress)
                record->textureAddress = 0xffffffffu;
            ++index;
        } while (index < RecordCount(*entry));
    }
}

void ReplacementTextureTables::Rebase() {
    for (unsigned slot = 0; slot < kRegistrationCount; ++slot) {
        auto* const entry = RegistrationAt(slot);
        if (entry->records == nullptr) continue;
        for (int index = 0; index < RecordCount(*entry); ++index) {
            auto* const record = reinterpret_cast<volatile ReplacementTextureRecord*>(
                reinterpret_cast<unsigned>(entry->records) +
                static_cast<unsigned>(index) * sizeof(ReplacementTextureRecord));
            const unsigned value = record->textureAddress;
            unsigned moved = value;
            const volatile DefragRelocationMap& map = CurrentDefragRelocationMap();
            if (value >= map.bounds.low && value < map.bounds.high) {
                const int count = map.bounds.rangeCount;
                unsigned rangeAddress = ::nfs::Opaque(reinterpret_cast<unsigned>(map.ranges));
                for (int rangeIndex = 0; rangeIndex < count;
                     ++rangeIndex, rangeAddress += sizeof(DefragRange)) {
                    auto* const range = reinterpret_cast<const volatile DefragRange*>(rangeAddress);
                    if (value >= range->low && value < range->high) {
                        moved = range->delta + value;
                        break;
                    }
                }
            }
            // Native 0x005013E0 writes the address even when it did not move.
            record->textureAddress = moved;
        }
    }
}

}  // namespace nfs::render
