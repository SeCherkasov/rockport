#include "game/time/published_clock_ticks.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/garage/garage_car_selection_detail.h"

namespace nfs::frontend {
using namespace garage_car_detail;

void GarageCarSelectionScreen::PublishSelection() {
    void* const selected = View(this)->cars.selected;
    if (selected == nullptr)
        return;
    void* const table = CarTable();
    const unsigned key = At<unsigned>(selected, 0x18);
    void* const recorded = View(this)->previewRecord;
    if (recorded != nullptr) {
        if (At<unsigned>(recorded, 0) == key)
            return;
    } else if (key == 0xffffffffu) {
        return;
    }
    ResetGaragePreview();
    void* const engine = Engine();
    if (key == 0xffffffffu) {
        Queue(engine, 0x913fa282u, nullptr);
        View(this)->previewRecord = nullptr;
        CodeAt<void(int)>(0x007a9e10u)(0);
    } else {
        Queue(engine, 0xa05a328eu, nullptr);
        View(this)->previewRecord = FEPlayerCarDB::LookupRecord(
            reinterpret_cast<FEPlayerCarDB*>(table), key);
    }
    View(this)->previewTick = Global<int>(NFS_AT(publishedWallClockTicks));
}

void GarageCarSelectionScreen::PublishCounts() {
    void* const selected = View(this)->cars.selected;
    const void* const node = selected != nullptr
        ? static_cast<unsigned char*>(selected) + 4 : nullptr;
    void* const ring = &cars.data;
    void* const positionPackage = Package(this);
    const unsigned position = stl::RingPositionOf(ring, node);
    FormatPackageText(positionPackage, 0x6f25a248u,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), position);
    void* const countPackage = Package(this);
    const unsigned count = stl::RingPositionOf(ring, nullptr);
    FormatPackageText(countPackage, 0xb2037bdcu,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)), count);
}

void GarageCarSelectionScreen::RefreshBoard() {
    cars.Refresh();
    void* const selected = View(this)->cars.selected;
    if (selected == nullptr)
        return;
    const unsigned key = At<unsigned>(selected, 0x18);
    void* const table = CarTable();
    auto find = [table, key] {
        return FEPlayerCarDB::LookupRecord(
            reinterpret_cast<FEPlayerCarDB*>(table), key);
    };
    if (At<unsigned>(find(), 0) != 0xffffffffu) {
        void* const package = Package(this);
        void* const record = find();
        const unsigned image = SecondaryLogo_591240(record);
        void* const widget = FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(package), 0xb05dd708u, FEObjectKind::Image);
        SetField24_515b90(widget, image);
    }
    if (Highlighted(this) == 0xffffffffu) {
        ::nfs::frontend::language::SetObjectTextKey(Package(this), 0xbfa25765u, 0xc2598bd8u);
        void* const package = Package(this);
        Queue(Engine(), 0x42ea22ddu, package);
    } else {
        ::nfs::frontend::language::SetObjectTextKey(Package(this), 0xbfa25765u, 0xc9847935u);
        void* const package = Package(this);
        Queue(Engine(), 0x06d41cccu, package);
        for (int index = 0; index < 11; ++index) {
            void* const selectedNow = View(this)->cars.selected;
            void* const profile = Profile();
            const unsigned carried = At<unsigned>(selectedNow, 0x18);
            void* const record = RecordAt_56dbe0(profile, index);
            At<unsigned>(record, 0x10) = carried;
        }
    }
    PublishCounts();
    PublishPerformance(this);
    PublishSelection();
}

int GarageCarSelectionScreen::FilterAction(unsigned key, int value) {
    sweep08::HashGatedFetch_573c00(this, key, reinterpret_cast<void*>(value));
    return key == 0x480c9a58u ? 5 : value;
}

} // namespace nfs::frontend
