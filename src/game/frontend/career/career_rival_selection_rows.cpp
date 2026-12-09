#include "game/frontend/career/rival_reward_catalog.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/career/career_rival_selection_detail.h"

namespace nfs::frontend {
using namespace rival_selection_detail;

RivalRewardPick* CareerRivalSelectionScreen::Pick(int index) {
    // Preserve native wrapped record arithmetic without adding a bounds policy.
    return reinterpret_cast<RivalRewardPick*>(Field(this, 0x74u + unsigned(index) * 12u));
}

int CareerRivalSelectionScreen::CountSelected() const {
    const int count = pickCount;
    int selectedCount = 0;
    const auto* row = picks;
    for (int index = 0; index < count; ++index, ++row) {
        if (row->identifier != 0 && row->selected != 0) {
            ++selectedCount;
        }
    }
    return selectedCount;
}

void CareerRivalSelectionScreen::CollectRewardPicks(volatile unsigned& counter) {
    const unsigned rivals[4] = {0xbdaa5794u, 0xe69d4f7cu, 0x73272ed2u, 0xc61c8d3au};
    unsigned record[3];
    // Import the existing stack bits as an opaque compiler-defined value.
    // The output-memory boundary emits no store; each pass clears only its low byte.
    asm volatile("" : "=m"(record[2]));
    counter = 0;
    do {
        const unsigned rival = At<unsigned>(rivals, counter * 4u);
        for (unsigned index = 0; index != 6; ++index) {
            reinterpret_cast<volatile unsigned char*>(&record[2])[0] = 0;
            record[0] = 0;
            record[1] = 0;
            MarkerRecordBank(RewardRegistry()).ReadSecondary(index, &record[0], &record[1]);
            const unsigned identifier = At<unsigned>(record);
            if (identifier == 0) {
                continue;
            }
            // The original reads the rival word at +8 even when lookup misses.
            const volatile auto* const match =
                ::nfs::Opaque(RivalRewardCatalog::Find(identifier));
            if (rival != match->rivalAndUnselectedIcon) {
                continue;
            }
            auto* const destination = Pick(pickCount);
            destination->identifier = identifier;
            destination->amount = At<unsigned>(record, 4);
            destination->selectionBits = At<unsigned>(record, 8);
            pickCount = __builtin_bit_cast(int, unsigned(pickCount) + 1u);
        }
        const unsigned next = counter + 1u;
        counter = next;
        if (__builtin_bit_cast(int, next) >= 4) {
            break;
        }
    } while (true);
}

void CareerRivalSelectionScreen::ShuffleRewardPicks(volatile unsigned& counter) {
    auto* row = picks;
    counter = 3;
    do {
        const unsigned index = math::RandomBelow(3);
        const unsigned identifier = row->identifier;
        const unsigned amount = row->amount;
        const unsigned selection = row->selectionBits;
        auto* const other = Pick(__builtin_bit_cast(int, index));
        row->identifier = other->identifier;
        row->amount = other->amount;
        row->selectionBits = other->selectionBits;
        other->identifier = identifier;
        other->amount = amount;
        other->selectionBits = selection;
        const unsigned remaining = counter;
        ++row;
        counter = remaining - 1u;
        if (remaining == 1u) {
            break;
        }
    } while (true);
}
}  // namespace nfs::frontend
