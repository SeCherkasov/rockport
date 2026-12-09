#include "core/original_data/shared/shared_float_operands.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/garage/garage_selection_detail.h"

namespace nfs::frontend {
using namespace garage_selection_detail;
void GarageScreen::AcceptCar(void* database, unsigned param1) {
    // 0x007C1984: accept the highlighted car.
    void* const entry = selectedCar;
    if (entry == nullptr || At<unsigned char>(entry, 0xc) != 0) {
        return;
    }
    const long double elapsed =
        Elapsed(selectionTick);
    if (elapsed < Global<float>(NFS_AT(sharedFloatQuarter))) {
        return;
    }
    const unsigned flags = At<unsigned>(database, 0x12c);
    if (Bit(flags, 3) || Bit(flags, 6)) {
        // 0x007C1C1E.
        ::nfs::Named<PlainFn>(&::nfs::frontend::Publish_7a3ec0)(this);
        pendingAction = 0x406415e3u;
        AskTransmission();
        return;
    }
    if ((flags & 1u) == 0) {
        // 0x007C1B8C: quick race.
        if (!Bit(flags, 5)) {
            if (At<int>(database, 0x18) != 2 &&
                PlayerByte(database, player, 0x86) != 0) {
                AskTransmission();
                return;
            }
            const int port =
                ::nfs::Named<MapJoyFn>(&::nfs::frontend::IndexOfBit_572ff0)(param1);
            ::nfs::CodeAt<SetPortFn>(0x0056dba0u)(
                Database(), player, port);
            if (::nfs::CodeAt<CheckFn>(0x00469120u)(Database()) &&
                player == 0) {
                PressStart();
                return;
            }
        }
        // 0x007C1BF1.
        void* const screen = const_cast<char*>(Package(this));
        pendingAction = 0x406415e3u;
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(Engine()), 0x2e76edfbu,
            static_cast<const char*>(static_cast<const void*>(screen)), 0);
        return;
    }
    if (!Bit(flags, 0xf)) {
        // 0x007C1B44: career; a car already in the career is picked
        // straight away.
        unsigned char* const cars =
            At<unsigned char*>(database, 0x10) + 0x414;
        void* const record = FEPlayerCarDB::LookupRecord(
            reinterpret_cast<FEPlayerCarDB*>(cars), At<unsigned>(entry, 0x8));
        void* const career = ::nfs::CodeAt<RecordFn>(0x0056f120u)(
            cars, At<unsigned char>(record, 0x11));
        if (At<unsigned char>(career, 0x4) == 0) {
            void* const screen = const_cast<char*>(Package(this));
            pendingAction = 0x406415e3u;
            ScreenEventQueue::QueueWithDefaultCommand(
                reinterpret_cast<const ScreenPackageStack*>(Engine()), 0x2e76edfbu,
                static_cast<const char*>(static_cast<const void*>(screen)), 0);
            return;
        }
        ::nfs::Named<PlainFn>(&::nfs::frontend::PostSlotMessage_7a38a0)(&textures);
        return;
    }
    // 0x007C19FC: buying a car in the career.
    if (At<unsigned char>(Global<void*>(NFS_AT(bss_0091CB20)), 0x1d) != 0) {
        return;
    }
    void* const car = SelectedCarRecord();
    const unsigned cash = At<unsigned>(At<void*>(Database(), 0x10), 0xb4);
    if (::nfs::CodeAt<PriceFn>(0x00581730u)(car) > cash) {
        ShowNotice(0x40fa955du);
        return;
    }
    void* const stable = ::nfs::Named<StableFn>(&::nfs::frontend::cFrontendDatabase_GetPlayerCarStable)(
        Database(), player);
    if (static_cast<FEPlayerCarDB*>(stable)->CountCareerCars() >= 10) {
        ShowNotice(0x41030a1bu);
        return;
    }
    if (At<unsigned char>(At<void*>(Database(), 0x10), 0xb0) > 0xf) {
        ::nfs::CodeAt<TwoFn>(0x00598c00u)(
            const_cast<char*>(Package(this)), DialogStyle(), 1u, 0x70e01038u, 0x417b25e4u,
            0xd05fc3a3u, 0x34dc1bcfu, 0x34dc1bcfu, 1u, 0x74317cbcu);
        return;
    }
    ::nfs::CodeAt<ThreeFn>(0x00598fa0u)(
        const_cast<char*>(Package(this)), DialogStyle(), 1u, 0x5b9d89d0u, 0x889d822eu,
        0x1a294dadu, 0xd05fc3a3u, 0xb1ee867du, 0x34dc1bcfu, 0x34dc1bcfu,
        2u, 0x8c451ebau);
    return;
}

void GarageScreen::CancelCar(void* database) {
    // 0x007C1DB6.
    if ((At<unsigned char>(database, 0x12c) & 1u) != 0) {
        if (Bit(At<unsigned>(database, 0x12c), 0xf)) {
            if (At<unsigned char>(At<void*>(database, 0x10), 0xb0) >
                0xf) {
                return;
            }
        } else {
            unsigned char* const cars =
                At<unsigned char*>(database, 0x10) + 0x414;
            void* const record =
                FEPlayerCarDB::LookupRecord(
                    reinterpret_cast<FEPlayerCarDB*>(cars), previousCar);
            void* const career =
                ::nfs::CodeAt<RecordFn>(0x0056f120u)(
                    cars, At<unsigned char>(record, 0x11));
            if (At<unsigned char>(career, 0x4) != 0) {
                ::nfs::CodeAt<ShortFn>(0x00598700u)(
                    const_cast<char*>(Package(this)), DialogStyle(), 1u, 0x630931b6u);
                return;
            }
        }
    } else {
        const unsigned flags = At<unsigned>(database, 0x12c);
        if (Bit(flags, 3) || Bit(flags, 6)) {
            // 0x007C1E50.
            RestorePreviousCarPreview();
        }
    }
    // 0x007C1E8D.
    void* const screen = const_cast<char*>(Package(this));
    pendingAction = 0x911ab364u;
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), 0x93e8a57cu,
        static_cast<const char*>(static_cast<const void*>(screen)), 0);
    return;
}

void GarageScreen::ChoosePreviousCar() {
    // 0x007C1EBA: the next entry of the ring at +0x2C, the head
    // skipped.
    void* const entry = selectedCar;
    if (entry == nullptr) {
        return;
    }
    void* next = At<void*>(entry, 0x4);
    void* const head = Field(this, 0x2c);
    if (next == head) {
        next = At<void*>(head, 0x4);
    }
    if (next == entry) {
        return;
    }
    SelectCar(static_cast<GarageCarRow*>(next), static_cast<unsigned>(player));
    RefreshCarFields();
    return;
}

void GarageScreen::CustomizeCar(void* database) {
    // 0x007C204D.
    void* const entry = selectedCar;
    if (entry == nullptr || At<unsigned char>(entry, 0xc) != 0) {
        return;
    }
    const unsigned flags = At<unsigned>(database, 0x12c);
    if (Bit(flags, 3) || Bit(flags, 6)) {
        return;
    }
    if ((flags & 1u) != 0 && !Bit(flags, 0xf)) {
        unsigned char* const cars =
            At<unsigned char*>(database, 0x10) + 0x414;
        void* const car = SelectedCarRecord();
        void* const career = ::nfs::CodeAt<RecordFn>(0x0056f120u)(
            cars, At<unsigned char>(car, 0x11));
        if (career != nullptr && At<unsigned char>(career, 0x4) != 0) {
            return;
        }
    }
    void* const screen = const_cast<char*>(Package(this));
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), 0x89d0649cu,
        static_cast<const char*>(static_cast<const void*>(screen)), 0);
    flag1A5 = 1;
    return;
}

void GarageScreen::OpenCarFilter(void* database) {
    if ((At<unsigned char>(database, 0x12c) & 4u) != 0 &&
        At<unsigned char>(database, 0) == 2) {
        const unsigned kind = player == 1 ? 0x20411u : 0x411u;
        void* const screen = const_cast<char*>(Package(this));
        MainMenuTransition::RequestWords(reinterpret_cast<unsigned>(screen),
            reinterpret_cast<unsigned>(screen), kind, 0, 0,
                                   0x7e998e5eu, 0x8867412du);
        return;
    }
    if (CodeAt<ReadyFn>(0x007a3400u)(&textures)) {
        sweep51::Notify_7a3a10(&textures);
    }
}
} // namespace nfs::frontend
