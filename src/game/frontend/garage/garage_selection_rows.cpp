#include "game/frontend/garage/garage_selection_detail.h"
#include "game/frontend/flow/content_mode.h"
#include "core/opaque.h"

namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56ecf0(void*, int);
}

namespace nfs::frontend {
using namespace garage_selection_detail;
namespace {
int PopulationMode(void* database) {
    if ((At<unsigned char>(database, 0x12c) & 1u) != 0) {
        return 2;
    }
    const unsigned flags = At<unsigned>(database, 0x12c);
    if ((flags & 4u) != 0) {
        return 1;
    }
    return (flags & 0x48u) != 0 ? 7 : 1;
}
}
void GarageScreen::AppendCar(void* record, unsigned char locked) {
    auto* node = static_cast<GarageCarRow*>(
        memory::runtime::Allocate(sizeof(GarageCarRow)));
    if (node != nullptr) {
        // The record remains held across Allocate, but its handle is fresh.
        const unsigned handle = At<unsigned>(record, 0);
        At<unsigned>(node, 8) = handle;
        At<unsigned char>(node, 0xc) = locked;
    }
    node = Opaque(node);
    auto* const tail = entries.previous;
    tail->next = reinterpret_cast<GarageRingLink*>(node);
    entries.previous = reinterpret_cast<GarageRingLink*>(node);
    At<GarageRingLink*>(node, 4) = tail;
    At<GarageRingLink*>(node, 0) = &entries;
}
void GarageScreen::RebuildCars() {
    // Reuse the accepted lifecycle's same owned-ring drain.
    EmptyEntries(this);
    if ((carFilterLow & 8u) != 0) {
        BuildRewardRows();
        return;
    }
    const int heldPlayer = player;
    void* const database = Database();
    void* table = nullptr;
    if (heldPlayer >= 0 && heldPlayer < 2) {
        table = Field(At<void*>(database,
                              0x10 + static_cast<unsigned>(heldPlayer) * 4u),
                      0x414);
    }
    const int populationMode = PopulationMode(database);
    for (int index = 0; index < 0xc8; ++index) {
        void* const record = RecordAt_56ecf0(table, index);
        if (At<int>(record, 0) == -1) {
            continue;
        }
        const unsigned filter = carFilter;
        if (CodeAt<unsigned char NFS_THISCALL(void*, unsigned)>(
                0x0056f180u)(record, filter) == 0) {
            continue;
        }
        const int currentPlayer = player;
        const unsigned handle = At<unsigned>(record, 0);
        const unsigned char allowed = CodeAt<unsigned char(int, unsigned, int)>(
            0x0058a9f0u)(populationMode, handle, currentPlayer);
        if (::nfs::frontend::ContentMode::Current() != 0) {
            const unsigned freshFilter = carFilter;
            if (CodeAt<unsigned char(void*, unsigned)>(0x007a3df0u)(
                    record, freshFilter) == 0) {
                continue;
            }
        }
        AppendCar(record, allowed == 0 ? 1 : 0);
    }
    const unsigned category = carFilter & 0xffffu;
    if (category == 1 || category == 2 || category == 8 || category == 0x10) {
        CodeAt<void NFS_THISCALL(void*, void*)>(0x00462830u)(
            &entries, CodeAddress<void*>(0x007ae450u));
    }
    (void)player; // Retain the native ignored-argument field read.
    RefreshCarSelection();
}
} // namespace nfs::frontend
