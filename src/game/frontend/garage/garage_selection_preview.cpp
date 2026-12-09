#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/garage_selection_detail.h"

namespace nfs::frontend {
using namespace garage_selection_detail;
void GarageScreen::UpdateCarPreview() {
    // 0x007C2195: the periodic refresh of the shown car.
    void* const garage = ::nfs::Named<FindFn>(&::nfs::frontend::FieldOfNamed_591e90)(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8)));
    if (::nfs::CodeAt<ReadyFn>(0x007a1ff0u)(garage) &&
        flag1A4 != 0) {
        void* const screen = const_cast<char*>(Package(this));
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(Engine()), 0x913fa282u,
            static_cast<const char*>(static_cast<const void*>(screen)), 0);
        flag1A4 = 0;
    }
    void* const timer = const_cast<unsigned*>(&selectionTick);
    if (HasValue_466bf0(timer) == 0) {
        return;
    }
    const long double elapsed =
        Elapsed(At<unsigned>(timer, 0));
    if (!(elapsed >= Global<float>(NFS_AT(sharedFloatQuarter)))) {
        return;
    }
    PublishSelectedCarPreview();
    At<int>(timer, 0x0) = 0;
    return;
}

void GarageScreen::LeaveGarage(void* database) {
    // 0x007C2457: leaving the screen.
    if (flag1A5 != 0) {
        void* const car = ::nfs::Named<CarFn>(&::nfs::frontend::CarRecord_7a1990)(
            database, player,
            At<unsigned>(selectedCar, 0x8));
        Global<unsigned>(NFS_AT(data_00905E2C)) =
            At<unsigned>(selectedCar, 0x8);
        Global<int>(NFS_AT(bss_009B9E80)) = player;
        Global<void*>(NFS_AT(data_00905E34)) = const_cast<char*>(Package(this));
        ::nfs::frontend::ScreenPackageStack::SwitchAs<SwitchFn>(
            Engine(), reinterpret_cast<const void*>(NFS_AT(rdata_0089EB50)),
            reinterpret_cast<unsigned>(car), 0u, 0u);
        return;
    }
    Global<int>(NFS_AT(data_00905E2C)) = -1;
    const unsigned last = pendingAction;
    if (last == 0x406415e3u) {
        const unsigned flags = At<unsigned>(database, 0x12c);
        if (Bit(flags, 3) || Bit(flags, 6)) {
            SwitchPackage(NFS_AT(rdata_0089B044));
            return;
        }
        if ((flags & 1u) == 0) {
            if (Bit(flags, 5)) {
                // 0x007C255E: the custom car of the quick race.
                void* car = ::nfs::Named<CarFn>(&::nfs::frontend::CarRecord_7a1990)(
                    database, player,
                    At<unsigned>(selectedCar, 0x8));
                if (At<unsigned char>(car, 0x10) == 0xff) {
                    const unsigned key = At<unsigned>(car, 0x0);
                    void* const stable =
                        ::nfs::Named<StableFn>(&::nfs::frontend::cFrontendDatabase_GetPlayerCarStable)(
                            Database(), player);
                    car = FEPlayerCarDB::CreateCustomCar(
                        static_cast<FEPlayerCarDB*>(stable), key);
                }
                const int player = this->player;
                const unsigned handle = At<unsigned>(car, 0x0);
                unsigned char* const slots =
                    ::nfs::CodeAt<EntryFn>(0x0056dbe0u)(Database(),
                                                             0xb);
                At<unsigned>(slots,
                             static_cast<unsigned>(player) * 4u + 0x10) =
                    handle;
                SwitchPackage(NFS_AT(rdata_0089EDEC));
                return;
            }
        } else if (!Bit(flags, 0xf)) {
            SwitchPackage(NFS_AT(rdata_0089D1F0));
            return;
        }
        // 0x007C2508.
        if (At<int>(database, 0x18) != 2 &&
            PlayerByte(database, player, 0x86) != 0) {
            AskTransmission();
            return;
        }
        if (::nfs::CodeAt<CheckFn>(0x00469120u)(database) &&
            player != 1) {
            return;
        }
        StartRace(1);
        return;
    }
    if (last != 0x911ab364u) {
        return;
    }
    // 0x007C25DC.
    const unsigned flags = At<unsigned>(database, 0x12c);
    if ((flags & 1u) != 0) {
        if (Bit(flags, 0xf)) {
            ::nfs::Named<RoamFn>(&::nfs::frontend::Dispatch_56c5b0)();
            return;
        }
        if (!::nfs::CodeAt<OwnedFn>(0x007a3aa0u)(
                this, previousCar)) {
            At<unsigned>(At<void*>(Database(), 0x10), 0xa8) =
                previousCar;
        }
        SwitchPackage(NFS_AT(rdata_0089D1F0));
        return;
    }
    if (Bit(flags, 3) || Bit(flags, 6)) {
        // 0x007C273E.
        const int player = this->player;
        const unsigned handle = previousCar;
        unsigned char* const slots =
            ::nfs::CodeAt<EntryFn>(0x0056dbe0u)(database, 0xb);
        At<unsigned>(slots, static_cast<unsigned>(player) * 4u + 0x10) =
            handle;
        SwitchPackage(NFS_AT(rdata_0089B044));
        return;
    }
    if (Bit(flags, 5)) {
        SwitchPackage(NFS_AT(rdata_0089EDEC));
        return;
    }
    if (::nfs::CodeAt<CheckFn>(0x00469120u)(database)) {
        if (player == 1) {
            ::nfs::CodeAt<SetPortFn>(0x0056dba0u)(database, 1, -1);
            PressStart();
            return;
        }
        // 0x007C26A6.
        ::nfs::frontend::FEManager::Current()->allowControllerPromptsDuringSimulation = 0;
        ::nfs::frontend::ScreenPackageStack::SwitchAs<SwitchFn>(
            Engine(), reinterpret_cast<const void*>(NFS_AT(rdata_0089FC14)), 0u,
            0xffu, 0u);
        return;
    }
    // 0x007C26BA.
    {
        const int player = this->player;
        const unsigned handle = previousCar;
        unsigned char* const slots =
            ::nfs::CodeAt<EntryFn>(0x0056dbe0u)(database, 0xb);
        At<unsigned>(slots, static_cast<unsigned>(player) * 4u + 0x10) =
            handle;
    }
    const unsigned handle = previousCar;
    ::nfs::frontend::FEManager::Current()->allowControllerPromptsDuringSimulation = 0;
    SwitchPackage(NFS_AT(rdata_0089FC24));
    if (handle == 0xffffffffu) {
        return;
    }
    PublishHeldCarPreview(handle);
    return;
}

} // namespace nfs::frontend
