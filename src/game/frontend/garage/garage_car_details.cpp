#include "game/frontend/language/package_text.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/garage/vehicle_heat_record.h"
#include "game/frontend/garage/garage_car_details_detail.h"

namespace nfs::frontend {
using namespace garage_car_details;
namespace {
using GarageScreenFn = void*(int);
}

void GarageScreen::PublishCategoryCaption() {
    unsigned title = 0;
    unsigned subtitle = 0;
    switch (carFilter & 0xffffu) {
    case 1u:
        title = 0xd9d6b954u;
        subtitle = 0x3a541f7fu;
        break;
    case 2u:
        title = 0xee053562u;
        subtitle = 0xf0bddecdu;
        break;
    case 4u:
        title = 0x2414de28u;
        subtitle = 0x9996ca1eu;
        break;
    case 8u:
        title = 0xd8a058f7u;
        subtitle = 0xbe5ad8a2u;
        break;
    case 16u:
        title = 0x0d8500c3u;
        subtitle = 0x03704f3du;
        break;
    case 32u:
        title = 0x3ec63978u;
        subtitle = 0x03704f3du;
        break;
    default:
        break;
    }

    // 0x007ADAE1. Bit 15 raises the two widgets on its own; with bit 15 clear
    // it takes bit 0 clear as well.
    {
        void* const world = Database();
        if (((At<unsigned>(world, 0x12c) >> 15) & 1u) != 0 ||
            (At<unsigned>(world, 0x12c) & 1u) == 0) {
            Raise(this, 0x39dc21f9u);
            Raise(this, 0xe998fe99u);
        }
    }

    Publish(this, 0xaa9834bcu, title);
    SetField24_515b90(
        SelectNodeOfKind1_5251a0(
            Package(this), reinterpret_cast<const void*>(0xe3b271b8u)),
        subtitle);
    SelectChildByKey_524920(
        Package(this), reinterpret_cast<const void*>(0xd0f7c7ccu),
        reinterpret_cast<const void*>(0x0016a259u), 1);
}

void GarageScreen::ShowEmptyCarPad() {
    Publish(this, 0x2d25b2c4u, 0x58bbed2au);
    Emit(this, 0xd9420cd5u);

    if ((carFilterLow & 0x4u) != 0) {
        Publish(this, 0x36c1e04du, 0x0da87b01u);
    } else {
        Publish(this, 0x36c1e04du, 0x58bbed2au);
    }

    Raise(this, 0x0e9ed0a2u);
    Raise(this, 0x18a4384fu);

    CodeAt<GarageScreenFn>(0x007a9e10u)(0);

    // The answer of 0x00591E90 is dereferenced without a guard; the guard
    // below is on its +0x34, which is what the original tests.
    void* const owner = At<void*>(
        FieldOfNamed_591e90(Text(NFS_AT(rdata_0089B2C8))), 0x34);
    if (owner != nullptr) {
        At<void*>(owner, 0x574) = nullptr;
    }

    Emit(this, 0x913fa282u);
    flag1A4 = 0;
    selectionTick = 0;
}

void GarageScreen::PublishSelectedCarPosition() {
    // 0x007ADCD4: where the shown car stands in the ring, and how long the
    // ring is. Both come out of the same call, the second with a null node.
    {
        void* const ring = &entries;
        void* const positionPackage = const_cast<char*>(Package(this));
        const unsigned position = stl::RingPositionOf(ring, selectedCar);
        FormatPackageText(positionPackage, 0x6f25a248u,
            Text(NFS_AT(rdata_0089D748, 0x1c)), position);
        void* const countPackage = const_cast<char*>(Package(this));
        const unsigned count = stl::RingPositionOf(ring, nullptr);
        FormatPackageText(countPackage, 0xb2037bdcu,
            Text(NFS_AT(rdata_0089D748, 0x1c)), count);
    }
}

void GarageScreen::PublishCarLogos(void* record) {
    Raise(this, 0xd6d32016u);
    Raise(this, 0x79d6e45cu);
    const unsigned maker = MakerLogo_591330(record);
    SetField24_515b90(widgets[0], maker);
    const unsigned secondary = SecondaryLogo_591240(record);
    SetField24_515b90(widgets[1], secondary);
}

void GarageScreen::PublishCareerBalance(void* record) {
    // 0x007ADEE7
    void* const database = Database();
    if (((At<unsigned>(database, 0x12c) >> 15) & 1u) != 0) {
        const unsigned balance = At<unsigned>(At<void*>(database, 0x10), 0xb4);
        FormatPackageText(const_cast<char*>(Package(this)), 0x1930b057u,
            Text(NFS_AT(rdata_0089C2BC, 0x14)), balance);
        void* const pricePackage = const_cast<char*>(Package(this));
        const int price = Attribute_581730(record);
        FormatPackageText(pricePackage, 0x20c83c31u,
            Text(NFS_AT(rdata_0089C2BC, 0x14)), price);
        Publish(this, 0xdc18c4d4u, 0xa9950b93u);
        Publish(this, 0xb94139f4u, 0x7010bbf2u);
    }
}

void GarageScreen::PublishMeasuredCarCount(void* item) {
    // 0x007ADFDD. The count decides between raising the widget again and
    // publishing the number; the second question is only asked when the first
    // came back empty.
    const bool measured =
        static_cast<int>(CountMatches_576f10(
            OpaqueAt<void>(::nfs::frontend::CareerMarkerRecordAddress()), 0x14u, 0u)) > 0 ||
        (Global<char>(NFS_AT(bss_009B9E79)) != 0 && At<char>(item, 0x4) == 0);

    if (!measured) {
        Raise(this, 0x39dc21f9u);
    } else {
        const unsigned count = CountMatches_576f10(
            OpaqueAt<void>(::nfs::frontend::CareerMarkerRecordAddress()), 0x14u, 0u);
        Lower(this, 0x39dc21f9u);
        FormatPackageText(
            const_cast<char*>(Package(this)), 0x5b875870u, Text(NFS_AT(rdata_008B79C0, 0x10)), count);
        FormatPackageText(
            const_cast<char*>(Package(this)), 0xea8aecd9u, Text(NFS_AT(rdata_008B79C0, 0x10)), count);
    }
}

void GarageScreen::RefreshCarHeat(void* item) {
    // The accepted meter is the inline panel prefix.
    void* const meter = &panel;
    static_cast<HeatLevelMeter*>(meter)->SetValue(
        ReadVehicleHeat(item));
    static_cast<HeatLevelMeter*>(meter)->SetTarget(
        ReadVehicleHeat(item));
    static_cast<HeatLevelMeter*>(meter)->Refresh();
}

void GarageScreen::PublishCarDetails() {
    attrib::RefreshTuningFields_7ad7d0(this);

    PublishCategoryCaption();

    // 0x007ADB67. The widget goes up when there is no car, and also when the
    // car's +0xC byte is set -- the `je` at 0x007ADB78 steps over the raise.
    {
        void* const car = selectedCar;
        if (car == nullptr || At<char>(car, 0xc) != 0) {
            Raise(this, 0x7379349bu);
        }
    }

    if (selectedCar == nullptr) {
        ShowEmptyCarPad();
        return;
    }

    // 0x007ADC60
    {
        const unsigned bits = At<unsigned>(Database(), 0x12c);
        if (((bits >> 3) & 1u) == 0 && ((bits >> 6) & 1u) == 0) {
            Lower(this, 0x0e9ed0a2u);
            Lower(this, 0x18a4384fu);
        }
    }
    Lower(this, 0x7379349bu);
    Emit(this, 0x7c4583dcu);

    PublishSelectedCarPosition();

    // 0x007ADD15. Nought until the slot at this+0x1A8 names one of the two
    // players, and then the table 0x414 past that player's own block.
    void* table = nullptr;
    {
        const int slot = player;
        if (slot >= 0 && slot < 2) {
            table = static_cast<unsigned char*>(
                        At<void*>(Database(),
                                  0x10 + static_cast<unsigned>(slot) * 4)) +
                    0x414;
        }
    }

    if (At<char>(selectedCar, 0xc) != 0) {
        PublishRivalLine(table);
    }

    // 0x007ADE87
    void* const record = FindCar(
        table, At<unsigned>(selectedCar, 0x8));

    PublishCarLogos(record);
    PublishCareerBalance(record);

    // 0x007ADF66. The global is read again here -- the original reloads it at
    // 0x007ADF5E -- and the two bits are asked one after the other.
    {
        void* const world = Database();
        if ((At<unsigned>(world, 0x12c) & 1u) != 0 &&
            ((At<unsigned>(world, 0x12c) >> 15) & 1u) == 0) {
            ClearSubtree(static_cast<volatile HeatLevelMeter&>(panel).indicatorObject);
        } else {
            MarkSubtree(static_cast<volatile HeatLevelMeter&>(panel).indicatorObject);
        }
    }

    if (At<unsigned char>(record, 0x11) == 0xff) {
        MarkSubtree(static_cast<volatile HeatLevelMeter&>(panel).indicatorObject);
        return;
    }

    // 0x007ADFA5
    Raise(this, 0x39dc21f9u);
    Raise(this, 0xe998fe99u);

    void* const item = RecordAt_56f120(
        table, At<unsigned char>(record, 0x11));

    PublishMeasuredCarCount(item);

    // 0x007AE071
    const unsigned char kind = At<unsigned char>(item, 0x4);
    if (kind == 4u) {
        PublishBountyLine(record);
    } else if (kind != 0u) {
        PublishMilestoneLine();
    } else {
        PublishIdleLine(table, record);
    }

    RefreshCarHeat(item);
}

} // namespace nfs::frontend
