#include "game/net/accounts/persona_record_cache.h"
#include "game/frontend/garage/car_viewer.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/garage_selection_detail.h"

namespace nfs::frontend {
using namespace garage_selection_detail;

int GarageScreen::FilterCategory() {
    switch (carFilter & 0xffffu) {
    case 2:
        return 1;
    case 4:
        return 2;
    case 8:
        return 3;
    case 16:
        return 4;
    case 32:
        return 5;
    default:
        return 0;
    }
}
void* GarageScreen::SelectedCarRecord() {
    const int heldPlayer = player;
    void* database = nullptr;
    if (heldPlayer >= 0 && heldPlayer < 2) {
        database = Field(At<void*>(Database(),
                                  0x10 + static_cast<unsigned>(heldPlayer) * 4u),
                         0x414);
    }
    const unsigned handle = At<unsigned>(selectedCar, 8);
    return FEPlayerCarDB::LookupRecord(
            reinterpret_cast<FEPlayerCarDB*>(database), handle);
}
void GarageScreen::AskTransmission() {
    const unsigned heldPlayer = static_cast<unsigned>(player);
    const unsigned flag = PlayerByte(Database(), heldPlayer, 0x91) == 0 ? 1u : 0u;
    CodeAt<TwoFn>(0x00598c00u)(const_cast<char*>(Package(this)), DialogStyle(),
        3, 0x317d3005u, 0x8cd532a0u, 0x5f5e3886u, 0x1a2826e1u,
        0x34dc1bcfu, flag, 0x6f5401d1u);
}
void GarageScreen::RefreshCarFields() {
    PublishCarDetails();
}
void GarageScreen::ShowNotice(unsigned text) {
    CodeAt<OneFn>(0x00598a60u)(const_cast<char*>(Package(this)), DialogStyle(),
        1, 0x417b2601u, 0x34dc1bcfu, text);
}
void GarageScreen::SwitchPackage(unsigned package) {
    ::nfs::frontend::ScreenPackageStack::SwitchAs<SwitchFn>(Engine(), reinterpret_cast<const void*>(package), 0, 0, 0);
}
void GarageScreen::PressStart() {
    ::nfs::frontend::ScreenPackageStack::SwitchAs<SwitchFn>(Engine(), reinterpret_cast<const void*>(NFS_AT(rdata_0089FC14)), 1, 0xff, 0);
}
namespace {
void PublishRide(void* ride, unsigned handle, int playerIndex) {
    void* const stable = cFrontendDatabase_GetPlayerCarStable(Database(), playerIndex);
    ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(stable), handle,
        static_cast<unsigned>(playerIndex), ride);
    ::nfs::frontend::CarViewer::SetRideInfo(ride, 1, 0);
}
} // namespace

void GarageScreen::RestorePreviousCarPreview() {
    alignas(4) unsigned char ride[0x310];
    Construct_50de20(ride);
    const int heldPlayer = player;
    const unsigned handle = previousCar;
    PublishRide(ride, handle, heldPlayer);
}

void GarageScreen::PublishSelectedCarPreview() {
    alignas(4) unsigned char ride[0x310];
    Construct_50de20(ride);
    const int heldPlayer = player;
    const unsigned handle = At<unsigned>(selectedCar, 8);
    PublishRide(ride, handle, heldPlayer);
}

void GarageScreen::PublishHeldCarPreview(unsigned handle) {
    alignas(4) unsigned char ride[0x310];
    Construct_50de20(ride);
    const int heldPlayer = player;
    PublishRide(ride, handle, heldPlayer);
}

void GarageScreen::AnswerTransmission(unsigned char manual, unsigned controller) {
    const int port = IndexOfBit_572ff0(controller);
    CodeAt<SetPortFn>(0x0056dba0u)(Database(), player, port);
    const int heldPlayer = player;
    At<unsigned char>(At<void*>(Database(), 0x10), static_cast<unsigned>(heldPlayer) * 20u + 0x91) = manual;
    void* const database = Database();
    const unsigned flags = At<unsigned>(database, 0x12c);
    if ((flags & 0x48u) != 0) {
        void* const online = sweep13::GetSingleton_796d30();
        ::nfs::net::PersonaRecordCache::PublishCarParameters(static_cast<::nfs::net::PersonaRecordCache::Storage*>(online));
        ::nfs::frontend::ScreenPackageStack::SwitchAs<SwitchFn>(Engine(), Global<const void*>(NFS_AT(data_008F3220)), 0, 0, 0);
        return;
    }
    if (CodeAt<CheckFn>(0x00469120u)(database) && player == 0) {
        PressStart();
        return;
    }
    StartRace(0);
}
} // namespace nfs::frontend
