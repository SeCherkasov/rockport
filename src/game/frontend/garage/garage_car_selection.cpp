#include "game/world/original_data/world_object_slots.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/garage_car_details_detail.h"
#include "game/world/streaming/carloader.h"

namespace nfs::frontend {
using namespace garage_car_details;

void GarageScreen::SelectCar(GarageCarRow* row, unsigned slot) {
    SelectCarIncoming(row, &slot);
}

void GarageScreen::SelectCarIncoming(GarageCarRow* row, const volatile unsigned* slot) {
    selectedCar = row;
    void* const database = Database();
    const unsigned gate = At<unsigned>(database, 0x12c);
    if ((gate & 1u) != 0 && (gate & 0x8000u) == 0) {
        if (row == nullptr) {
            return;
        }
        OpenNameEntry_7ad730(&textures, SelectedCarRecord());
    }
    if (row == nullptr) {
        return;
    }

    const unsigned category = FilterCategory();
    selectedHandles[category] = At<unsigned>(row, 8);
    void* const screen = FieldOfNamed_591e90(Text(NFS_AT(rdata_0089B2C8)));
    void* const panelOwner = At<void*>(screen, 0x34);
    if (panelOwner != nullptr) {
        At<unsigned>(panelOwner, 0x574) = 0;
    }
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), const_cast<void*>(Key(0xa05a328eu)), nullptr,
        0);
    Emit(this, 0x9c0a27ebu);
    flag1A4 = 1;

    void* const freshDatabase = Database();
    const unsigned flags = At<unsigned>(freshDatabase, 0x12c);
    if ((flags & 1u) != 0) {
        if ((flags & 0x8000u) == 0) {
            At<unsigned>(At<void*>(freshDatabase, 0x10), 0xa8) = At<unsigned>(row, 8);
        }
    } else if ((flags & 0x20u) == 0) {
        const unsigned handle = At<unsigned>(row, 8);
        void* const records = RecordAt_56dbe0(freshDatabase, 11);
        // Native 7AE43A reads the real second formal only after RecordAt.
        At<unsigned>(records, 0x10 + *slot * 4u) = handle;
    }
    selectionTick = Global<unsigned>(NFS_AT(publishedWallClockTicks));
}

bool GarageScreen::MatchesSelectedCar(void* database, GarageCarRow* row) {
    const unsigned marker = Global<unsigned>(NFS_AT(data_00905E2C));
    const unsigned handle = At<unsigned>(row, 8);
    if (marker != 0xffffffffu) {
        return handle == marker;
    }
    const unsigned category = FilterCategory();
    if (handle == selectedHandles[category]) {
        return true;
    }
    if ((At<unsigned char>(database, 0x12c) & 1u) != 0) {
        return handle == At<unsigned>(At<void*>(database, 0x10), 0xa8);
    }
    const unsigned slot = mode;
    void* const records = RecordAt_56dbe0(database, 11);
    return At<unsigned>(row, 8) == At<unsigned>(records, 0x10 + slot * 4u);
}

void GarageScreen::RefreshCarSelection() {
    void* const database = Database();
    auto* const head = reinterpret_cast<GarageCarRow*>(&entries);
    GarageCarRow* found = nullptr;
    for (auto* row = At<GarageCarRow*>(&entries); row != head;
         row = At<GarageCarRow*>(row)) {
        if (MatchesSelectedCar(database, row)) {
            found = row;
            break;
        }
    }
    if ((At<unsigned>(database, 0x12c) & 0x8000u) != 0 &&
        Global<unsigned>(NFS_AT(data_00905E2C)) == 0xffffffffu) {
        void* screen = nullptr;
        if (NameExists_516b50(Engine(), Text(NFS_AT(rdata_0089B2C8)))) {
            screen = FieldOfNamed_591e90(Text(NFS_AT(rdata_0089B2C8)));
        }
        screen = Opaque(screen); // The native absent-screen store is unguarded.
        At<unsigned>(screen, 0x54) = 1;
        void* const owner = At<void*>(screen, 0x2c);
        if (At<unsigned char>(owner, 0x620) != 0) {
            ::nfs::world::CarLoader::ReleaseRideByKey(
                reinterpret_cast<::nfs::world::CarLoader*>(NFS_AT(carLoaderStorage)),
                __builtin_bit_cast(int, At<void*>(owner, 0x624)));
        }
        found = At<GarageCarRow*>(&entries);
        previousCar = At<unsigned>(found, 8);
    }
    Global<unsigned>(NFS_AT(data_00905E2C)) = 0xffffffffu;
    if (found == nullptr) {
        auto* const first = At<GarageCarRow*>(&entries);
        if (first != head) {
            found = first;
        }
    }
    SelectCar(found, mode);
    PublishCarDetails();
}

void GarageScreen::StepCar(int direction) {
    auto* const current = selectedCar;
    if (current == nullptr) {
        return;
    }
    auto* const head = reinterpret_cast<GarageCarRow*>(&entries);
    auto* next = At<GarageCarRow*>(current, 4);
    if (next == head) {
        next = At<GarageCarRow*>(head, 4);
    }
    if (direction == 1) {
        next = At<GarageCarRow*>(current);
        if (next == head) {
            next = At<GarageCarRow*>(head);
        }
    }
    if (next != current) {
        SelectCar(next, mode);
        PublishCarDetails();
    }
}
} // namespace nfs::frontend
