#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/garage/car_viewer.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/garage/garage_car_selection_detail.h"
#include "game/frontend/garage/selection_timing.h"
#include "game/frontend/garage/player_car_database_snapshot.h"
#include "game/frontend/legacy/rideinfo.h"

namespace nfs::frontend {
using namespace garage_car_detail;
namespace {
enum Message : unsigned {
    BeginChanges = 0x35f8620b,
    Leave = 0x911ab364,
    SelectCar = 0xc519bfbf,
    AskToSell = 0xc519bfc4,
    PreviewTick = 0xc98356ba,
    SellCar = 0xd05fc3a3,
    OpenSelected = 0xe1fde1d1
};
void InitializeRide(RideInfo* ride) {
    CodeAt<void* NFS_THISCALL(void*)>(0x0050de20u)(ride);
}
void BuildRide(void* table, unsigned key, RideInfo* ride) {
    ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(table), key,
        0, ride);
}
void ShowRide(RideInfo* ride) {
    ::nfs::frontend::CarViewer::SetRideInfo(ride, 1, 0);
}
} // namespace

void GarageCarSelectionScreen::ShowDefaultRide() {
    RideInfo ride;
    InitializeRide(&ride);
    void* const profile = Profile();
    void* const table = static_cast<unsigned char*>(At<void*>(profile, 0x10)) + 0x414;
    void* const current = RecordAt_56dbe0(profile, 0xb);
    const unsigned key = At<unsigned>(current, 0x10);
    BuildRide(table, key, &ride);
    ShowRide(&ride);
}

void GarageCarSelectionScreen::LeaveGarage() {
    if (View(this)->previewRecord == nullptr)
        ShowDefaultRide();
    if (PlayerCarDatabaseSnapshot::ConsumeDifference(
            reinterpret_cast<PlayerCarDatabaseSnapshot*>(Profile())) &&
        Global<unsigned>(NFS_ADDR(::nfs::frontend::StorageGates().storageEnabled)) != 0) {
        MainMenuTransition::RequestWords(
            reinterpret_cast<unsigned>(Package(this)), NFS_AT(rdata_0089AE54),
            0x002000b3u, 0, 0, 0, 0);
    } else {
        ::nfs::frontend::ScreenPackageStack::SwitchAs<void NFS_THISCALL(void*, const char*, unsigned, unsigned, unsigned)>(
            Engine(), reinterpret_cast<const char*>(NFS_AT(rdata_0089AE54)), 0, 0, 0);
    }
}

void GarageCarSelectionScreen::ConfirmSale() {
    void* const profile = Profile();
    void* const selected = View(this)->cars.selected;
    void* const table = static_cast<unsigned char*>(At<void*>(profile, 0x10)) + 0x414;
    const unsigned key = At<unsigned>(selected, 0x18);
    void* const record = FEPlayerCarDB::LookupRecord(
            reinterpret_cast<FEPlayerCarDB*>(table), key);
    if (At<unsigned>(record, 0) == 0xffffffffu)
        return;
    CodeAt<void(void*, const char*, unsigned, unsigned, unsigned,
                unsigned, unsigned, unsigned, unsigned, unsigned)>(0x00598c00u)(
        Package(this), reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
        1, 0x70e01038u, 0x417b25e4u, 0xd05fc3a3u,
        0x34dc1bcfu, 0x34dc1bcfu, 1, 0x4f68196eu);
}

void GarageCarSelectionScreen::OpenSelectedCar() {
    if (View(this)->selectionRequested == 0)
        return;
    void* const engine = Engine();
    Global<unsigned>(NFS_AT(bss_009B9E80)) = 0;
    void* const package = Package(this);
    Global<void*>(NFS_AT(data_00905E34)) = package;
    const unsigned selected = reinterpret_cast<unsigned>(View(this)->previewRecord);
    ::nfs::frontend::ScreenPackageStack::SwitchAs<void NFS_THISCALL(void*, const char*, unsigned, unsigned, unsigned)>(
        engine, reinterpret_cast<const char*>(NFS_AT(rdata_0089EB50)), selected, 0, 0);
}

void GarageCarSelectionScreen::SellSelectedCar() {
    void* const selected = View(this)->cars.selected;
    void* const profile = Profile();
    void* const table = static_cast<unsigned char*>(At<void*>(profile, 0x10)) + 0x414;
    const unsigned key = At<unsigned>(selected, 0x18);
    CodeAt<void NFS_THISCALL(void*, unsigned)>(0x0058ff30u)(profile, key);
    Release_590d00(table, key);
    RebuildCars();
    const int count = std::bit_cast<int>(stl::RingPositionOf(&cars.data, nullptr));
    void* record = nullptr;
    if (count > 1) {
        const unsigned freshKey = Highlighted(this);
        record = FEPlayerCarDB::LookupRecord(
            reinterpret_cast<FEPlayerCarDB*>(table), freshKey);
    }
    using Refresh = void NFS_THISCALL(void*);
    void* const dispatch = At<void*>(&cars, 0);
    View(this)->previewRecord = record;
    At<Refresh*>(dispatch, 8)(&cars);
}

void GarageCarSelectionScreen::PreviewSelectedRide() {
    const int firstTick = View(this)->previewTick;
    if (firstTick == 0 || firstTick == 0x7fffffff)
        return;
    const unsigned now = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    const unsigned since = static_cast<unsigned>(View(this)->previewTick);
    const auto seconds = SelectionElapsed(now, since,
        Global<float>(NFS_AT(sharedQuarterMillisecond)));
    if (!(seconds >= Global<float>(NFS_AT(sharedFloatQuarter))))
        return;
    if (View(this)->previewRecord == nullptr)
        return;
    RideInfo ride;
    InitializeRide(&ride);
    void* const selected = View(this)->previewRecord;
    const unsigned key = At<unsigned>(selected, 0);
    void* const table = CarTable();
    BuildRide(table, key, &ride);
    ShowRide(&ride);
    View(this)->previewTick = 0;
}

void GarageCarSelectionScreen::HandleMessage(const volatile unsigned* arguments) {
    // The original captures third, first, message, second in this order,
    // then dispatches the held message after the base callback.
    const unsigned third = arguments[3];
    const unsigned first = arguments[1];
    const unsigned message = arguments[0];
    const unsigned second = arguments[2];
    ArrayScroller::DispatchFromOwner(this, message, first, second, third);
    switch (message) {
    case SelectCar:
        if (View(this)->previewRecord != nullptr) {
            void* const package = Package(this);
            Queue(Engine(), 0x587c018bu, package);
            View(this)->selectionRequested = 1;
        }
        break;
    case Leave:
        LeaveGarage();
        break;
    case BeginChanges:
        PlayerCarDatabaseSnapshot::BeginIfAbsent(
            reinterpret_cast<PlayerCarDatabaseSnapshot*>(Profile()));
        break;
    case AskToSell:
        ConfirmSale();
        break;
    case OpenSelected:
        OpenSelectedCar();
        break;
    case SellCar:
        SellSelectedCar();
        break;
    case PreviewTick:
        PreviewSelectedRide();
        break;
    default:
        break;
    }
}

} // namespace nfs::frontend
