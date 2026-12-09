#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/garage/hud_colour_selection_detail.h"

namespace nfs::frontend {
using namespace hud_colour_detail;
namespace {
void PublishColour(void* package, unsigned widgetKey, unsigned colour) {
    void* const widget = FEPackage::FindCurrentObjectByHash(static_cast<const char*>(package), widgetKey);
    ::nfs::frontend::FEObject::PublishPackedColor(
        reinterpret_cast<::nfs::frontend::FEObject*>(widget),
        colour);
}
}

void HudColourSelectionScreen::PublishCarColours() {
    void* const entry = sweep13::FindOrInsert_7aec00(Menu(), 0x84);
    void* const resolved = ResolveCar(0x84);
    void* const anchor = CurrentHud();
    unsigned colour[3] = {0xffffc373u, 0xffffae40u, 0xffffffffu};
    if (entry != nullptr && At<void*>(anchor, 0xc) ==
        At<void*>(At<void*>(entry, 0xc), 0xc)) {
        for (unsigned slot = 0; slot != 3; ++slot) {
            void* const found = sweep13::FindOrInsert_7aec00(Menu(), slot + 0x85);
            if (found != nullptr) {
                void* const record = At<void*>(At<void*>(found, 0xc), 0xc);
                colour[slot] = PackColour(record);
            }
        }
    } else if (At<void*>(anchor, 0xc) == resolved) {
        for (unsigned slot = 0; slot != 3; ++slot) {
            void* const record = ResolveCar(slot + 0x85);
            if (record != nullptr)
                colour[slot] = PackColour(record);
        }
    }
    PublishColour(Package(this), 0x05d19f25u, colour[0]);
    PublishColour(Package(this), 0xd312f0cbu, colour[1]);
    PublishColour(Package(this), 0x8fe2a217u, colour[1]);
    PublishColour(Package(this), 0xc0721eb9u, colour[2]);
    PublishColour(Package(this), 0xc62ad685u, colour[2]);
    PublishColour(Package(this), 0xb8f1f802u, colour[2]);
}

void HudColourSelectionScreen::RefreshHeader() {
    parts.Rebuild();
    HudColourRow* const row = View(this)->selectedColour;
    const unsigned category = At<unsigned>(At<void*>(row, 0x4c), 0x10);
    const auto publish = [this](unsigned key) {
        const unsigned colour = At<unsigned>(View(this)->selectedColour, 0x50);
        void* const package = Package(this);
        PublishColour(package, key, colour);
    };
    switch (category) {
    case 0x85:
        publish(0x05d19f25u);
        return;
    case 0x86:
        publish(0xd312f0cbu);
        publish(0x8fe2a217u);
        return;
    case 0x87:
        publish(0xc0721eb9u);
        publish(0xc62ad685u);
        publish(0xb8f1f802u);
        return;
    default:
        return;
    }
}

} // namespace nfs::frontend
