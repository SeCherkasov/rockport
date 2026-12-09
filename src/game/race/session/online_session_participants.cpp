#include "game/net/legacy/onlinemanager.h"
#include "core/field.h"
#include "core/original.h"
#include "game/frontend/online/onlineracer.h"
#include "game/race/racers/racerslot.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Compare(const char*, const char*); int CompareNoCase(const char*, const char*); }
namespace nfs::net {

void* OnlineManager::ParticipantAt(unsigned index) {
    return race::RacerSlotAtIndex(this, index);
}

void* OnlineManager::FindParticipant(const char* name) {
    for (unsigned index = 0; index < 4; ++index) {
        void* const slot = ParticipantAt(index);
        if (slot != nullptr &&
            nfs::str::Compare(static_cast<const ::nfs::frontend::OnlineRacer*>(slot)->field_1156.text, name) ==
                0) {
            return ParticipantAt(index);
        }
    }
    return nullptr;
}

void* OnlineManager::FirstFlaggedParticipant() {
    for (unsigned index = 0; index < 4; ++index) {
        void* const slot = ParticipantAt(index);
        if (slot != nullptr && static_cast<::nfs::frontend::OnlineRacer*>(slot)->field_1154 != 0) {
            return slot;
        }
    }
    return nullptr;
}

unsigned OnlineManager::ParticipantCount() {
    unsigned count = 0;
    if (participants[0] != nullptr) {
        count = 1;
    }
    if (participants[1] != nullptr) {
        ++count;
    }
    if (participants[2] != nullptr) {
        ++count;
    }
    if (participants[3] != nullptr) {
        ++count;
    }
    return count;
}

void OnlineManager::PromoteParticipant(unsigned index) {
    // Reject an invalid destination before moving or clearing the first slot.
    if (index >= race::kRacerSlotCount) {
        return;
    }
    // An allocation failure can leave the first slot empty. Keep the table
    // unchanged instead of moving a null record and dereferencing it.
    if (participants[0] == nullptr) {
        return;
    }
    if (index != 0) {
        // The validated destination is one of the four racer slots.
        participants[index] = participants[0];
        __asm__ volatile("" ::: "memory");
        participants[0] = nullptr;
        __asm__ volatile("" ::: "memory");
    }
    void* const slot = ParticipantAt(index);
    this->preferredParticipant = slot;
    __asm__ volatile("" ::: "memory");
    static_cast<::nfs::frontend::OnlineRacer*>(slot)->field_1148 = static_cast<unsigned char>(index);
}

void OnlineManager::MapParticipantNames() {
    for (unsigned outer = 0; outer < 4; ++outer) {
        const char* const name =
            this->name_windows[outer];
        if (*name != 0) {
            for (unsigned inner = 0; inner < 4; ++inner) {
                void* const slot = ParticipantAt(inner);
                if (slot != nullptr &&
                    nfs::str::CompareNoCase(
                        name, static_cast<const ::nfs::frontend::OnlineRacer*>(slot)->field_1156.text) == 0) {
                    static_cast<::nfs::frontend::OnlineRacer*>(slot)->field_1149 =
                        static_cast<unsigned char>(outer);
                }
            }
        }
    }

    // rep stosd of 0x10 words at +0x80. Written out rather than as a loop:
    // at -O3 a loop would become a memset, and the original makes
    // no call there.
    unsigned* const names = this->name_words;
    names[0] = 0;
    names[1] = 0;
    names[2] = 0;
    names[3] = 0;
    names[4] = 0;
    names[5] = 0;
    names[6] = 0;
    names[7] = 0;
    names[8] = 0;
    names[9] = 0;
    names[10] = 0;
    names[11] = 0;
    names[12] = 0;
    names[13] = 0;
    names[14] = 0;
    names[15] = 0;
}

OnlineManager* OnlineManager::LoadParticipantNames(const void* source) {
    volatile unsigned* const names = this->name_words;
    const volatile unsigned* const from = static_cast<const volatile unsigned*>(source);
    names[0] = from[0];
    names[1] = from[1];
    names[2] = from[2];
    names[3] = from[3];
    names[4] = from[4];
    names[5] = from[5];
    names[6] = from[6];
    names[7] = from[7];
    names[8] = from[8];
    names[9] = from[9];
    names[10] = from[10];
    names[11] = from[11];
    names[12] = from[12];
    names[13] = from[13];
    names[14] = from[14];
    names[15] = from[15];
    this->hasEntries = 0;
    this->field_112 = 0;
    return this;
}

}  // namespace nfs::net
