#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/garage_selection_detail.h"

namespace nfs::frontend {
using namespace garage_selection_detail;
namespace {
enum Message : unsigned {
    AcceptPressed = 0x0c407210u,
    ShowGarage = 0x1265ece9u,
    AutomaticSelected = 0x1a2826e1u,
    BackPressed = 0x1fab5998u,
    DismissTransmission = 0x35f8620bu,
    AcceptCarMessage = 0x406415e3u,
    ManualSelected = 0x5f5e3886u,
    PreviousFilter = 0x72619778u,
    ResetFilter = 0x7e998e5eu,
    CarChanged = 0x8defa48bu,
    NextFilter = 0x911c0a4bu,
    CancelPressed = 0x911ab364u,
    PreviousCar = 0x9120409eu,
    MouseWheel = 0x9803f6e2u,
    GarageChanged = 0xa0fc39f9u,
    SellConfirmed = 0xa46253bau,
    BuyConfirmed = 0xb1ee867du,
    NextCar = 0xb5971bf1u,
    Customize = 0xc519bfbfu,
    FilterMenu = 0xc519bfc3u,
    SellRequested = 0xc519bfc4u,
    Tick = 0xc98356bau,
    BuyAndSelect = 0xd05fc3a3u,
    Leave = 0xe1fde1d1u,
    SelectionChanged = 0xe845bc1cu,
};
}
void GarageScreen::HandleMessage(const volatile unsigned* arguments) {
    // Native holds S+C then S+4 before touching the profile. Other formals
    // are borrowed only on the career sub-controller's forwarding path.
    const unsigned controller = arguments[2];
    const unsigned message = arguments[0];
    void* database = Database();
    if ((At<unsigned char>(database, 0x12c) & 1u) != 0 &&
        !Bit(At<unsigned>(database, 0x12c), 15)) {
        const unsigned fourth = arguments[3];
        const unsigned second = arguments[1];
        HandleMenuEvent_7ad490(&textures, message, second, controller, fourth);
        database = Database();
    }
    switch (message) {
    case AutomaticSelected:
        AnswerTransmission(0, controller);
        return;
    case ManualSelected:
        AnswerTransmission(1, controller);
        return;
    case ShowGarage:
        if ((At<unsigned char>(database, 0x12c) & 1u) != 0 &&
            Bit(At<unsigned>(database, 0x12c), 15)) {
            void* const garage = FieldOfNamed_591e90(
                reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8)));
            CodeAt<ShowFn>(0x007a94c0u)(garage, 0);
        }
        return;
    case BackPressed:
        if ((At<unsigned char>(database, 0x12c) & 1u) != 0) {
            const unsigned heldPlayer = static_cast<unsigned>(player);
            const char* const package = Package(this);
            ::nfs::frontend::ScreenPackageStack::SwitchAs<SwitchFn>(Engine(), package, heldPlayer, 0, 0);
        } else if (Bit(At<unsigned>(database, 0x12c), 2) &&
                   !CodeAt<CheckFn>(0x00469120u)(database)) {
            FEManager::Current()->allowControllerPromptsDuringSimulation = 0;
        }
        return;
    case DismissTransmission:
        if (CodeAt<CheckFn>(0x00469120u)(database)) {
            const char* const package = Package(this);
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(Engine()), 0x841d518au, package, 0);
        }
        return;
    case AcceptPressed:
    case AcceptCarMessage:
        AcceptCar(database, controller);
        return;
    case ResetFilter: {
        carFilter = 0xf0001u;
        RebuildCars();
        RefreshCarFields();
        const char* const package = Package(this);
        void* const engine = Engine();
        const unsigned key = str::HashUpperUnsigned(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B8034)));
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(engine), key, package, 0);
        return;
    }
    case PreviousFilter:
        StepCarFilter(-1);
        return;
    case NextFilter:
        StepCarFilter(1);
        return;
    case CarChanged:
    case GarageChanged:
    case SelectionChanged:
        RefreshCarFields();
        return;
    case CancelPressed:
        CancelCar(database);
        return;
    case PreviousCar:
        ChoosePreviousCar();
        return;
    case SellConfirmed:
        SellCar();
        return;
    case MouseWheel:
        (void)HandleMouseWheel();
        return;
    case BuyConfirmed:
        BuyCar(false);
        return;
    case BuyAndSelect:
        BuyCar(true);
        return;
    case NextCar:
        StepCar(1);
        return;
    case Customize:
        CustomizeCar(database);
        return;
    case FilterMenu:
        OpenCarFilter(database);
        return;
    case Tick:
        UpdateCarPreview();
        return;
    case SellRequested:
        AskSellCar(database);
        return;
    case Leave:
        LeaveGarage(database);
        return;
    default:
        return;
    }
}
} // namespace nfs::frontend
