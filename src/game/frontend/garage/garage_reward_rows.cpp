#include "game/init/build_identity.h"
#include "game/frontend/screens/garage_screen.h"
#include "core/opaque.h"
#include "game/memory/runtime_memory.h"

namespace nfs::sweep22 {
unsigned char AnyKeyCheck_58a9f0(unsigned mask, unsigned key, unsigned player);
}

namespace nfs::frontend {
namespace {
constexpr unsigned kUnlockableCars[] = {
    0x00136253u, 0x00136252u, 0x00136251u, 0x00136250u,
    0x0013624fu, 0x0013624eu,
    0x00009666u, 0x00009665u, 0x00009664u, 0x00009663u,
    0x00009662u, 0x00009661u, 0x00009660u, 0x0000965fu,
    0x03a94520u, 0xcb6aaf2fu, 0x2cf370f0u, 0x2cf385b2u,
};
constexpr unsigned kOptionalCar = 0x34498eb2u;
constexpr unsigned kBonusCars[] = {
    0x634d1bd2u, 0xe1075862u, 0x02d642b8u, 0x03d3401au,
    0x03d8a6d1u, 0x54653c71u, 0xe115ead0u, 0x54655133u,
    0x582f21d9u, 0x363a1feau,
};
}  // namespace

void GarageScreen::AppendRewardCar(unsigned handle, unsigned char available) {
    auto* row = static_cast<GarageCarRow*>(
        memory::runtime::Allocate(sizeof(GarageCarRow)));
    if (row != nullptr) {
        // Only the handle and lock byte are initialized; trailing bytes stay opaque.
        auto* const storage = static_cast<volatile GarageCarRow*>(row);
        storage->handle = handle;
        storage->locked = available == 0 ? 1 : 0;
    }
    // Preserve the native unchecked append, including the allocation-failure path.
    row = Opaque(row);
    auto* const link = reinterpret_cast<GarageRingLink*>(row);
    auto* const tail = entries.previous;
    tail->next = link;
    entries.previous = link;
    link->previous = tail;
    link->next = &entries;
}

void GarageScreen::AppendUnlockableRewardCars() {
    for (const unsigned handle : kUnlockableCars) {
        // Callbacks may change mode: every query uses the current field.
        const unsigned currentMode = mode;
        const unsigned char available = sweep22::AnyKeyCheck_58a9f0(
            1, handle, currentMode);
        AppendRewardCar(handle, available);
    }
}

void GarageScreen::AppendOptionalRewardCar() {
    const unsigned currentMode = mode;
    if (sweep22::AnyKeyCheck_58a9f0(1, kOptionalCar, currentMode) != 0) {
        AppendRewardCar(kOptionalCar, 1);
    }
}

void GarageScreen::AppendBonusRewardCars() {
    if (init::BuildIdentity::BlackEditionFlag() == 0) {
        return;
    }
    for (const unsigned handle : kBonusCars) {
        AppendRewardCar(handle, 1);
    }
}

void GarageScreen::BuildRewardRows() {
    // Native 7B4F60 owns population only; its caller drains the ring first.
    AppendUnlockableRewardCars();
    AppendOptionalRewardCar();
    AppendBonusRewardCars();
    (void)mode;  // Native reads the final ignored refresh argument at 7B5613.
    RefreshCarSelection();
}
}  // namespace nfs::frontend
