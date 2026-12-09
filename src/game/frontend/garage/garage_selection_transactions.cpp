#include "game/frontend/language/language_services.h"
#include "game/frontend/garage/garage_selection_detail.h"

namespace nfs::frontend {
using namespace garage_selection_detail;
void GarageScreen::SellCar() {
    // 0x007C1F45: selling, half the price back.
    void* const car = SelectedCarRecord();
    unsigned char* const wallet =
        At<unsigned char*>(Database(), 0x10) + 0xa8;
    const unsigned price = ::nfs::CodeAt<PriceFn>(0x00581730u)(car);
    At<unsigned>(wallet, 0xc) += price >> 1;
    const unsigned handle = At<unsigned>(selectedCar, 0x8);
    void* const stable = ::nfs::Named<StableFn>(&::nfs::frontend::cFrontendDatabase_GetPlayerCarStable)(
        Database(), player);
    ::nfs::CodeAt<DeleteFn>(0x00590d20u)(stable, handle, 1);
    const unsigned sold = At<unsigned>(selectedCar, 0x8);
    RebuildCars();
    if (sold == previousCar) {
        RefreshCarSelection();
        previousCar =
            At<unsigned>(At<void*>(Database(), 0x10), 0xa8);
    }
    RefreshCarFields();
    return;
}

void GarageScreen::BuyCar(bool makeCurrent) {
    // 0x007C1FE3 / 0x007C23CA: buying; the second also makes the new
    // car the current one.
    void* const picked = SelectedCarRecord();
    unsigned char* const cars =
        At<unsigned char*>(Database(), 0x10) + 0x414;
    void* const car = FEPlayerCarDB::CreateCareerCar(
        reinterpret_cast<FEPlayerCarDB*>(cars), At<unsigned>(picked, 0x0));
    if (car != nullptr) {
        unsigned char* const wallet =
            At<unsigned char*>(Database(), 0x10) + 0xa8;
        const unsigned price =
            ::nfs::CodeAt<PriceFn>(0x00581730u)(car);
        ::nfs::Named<PayFn>(&::nfs::frontend::SubtractClamped_56d7a0)(wallet, price);
        if (makeCurrent) {
            At<unsigned>(At<void*>(Database(), 0x10), 0xa8) =
                At<unsigned>(car, 0x0);
        }
    }
    ::nfs::Named<RoamFn>(&::nfs::frontend::Dispatch_56c5b0)();
    return;
}

void GarageScreen::AskSellCar(void* database) {
    char number[0x10];
    char text[0x200];
    // 0x007C2262: asking to sell.
    if ((At<unsigned char>(database, 0x12c) & 1u) == 0 ||
        Bit(At<unsigned>(database, 0x12c), 0xf) ||
        At<unsigned char>(At<void*>(database, 0x10), 0xb0) > 0xf ||
        selectedCar == nullptr) {
        return;
    }
    void* const car = SelectedCarRecord();
    const unsigned slot = At<unsigned char>(car, 0x11);
    if (slot != 0xff) {
        void* const stable = ::nfs::Named<StableFn>(&::nfs::frontend::cFrontendDatabase_GetPlayerCarStable)(
            Database(), player);
        void* const career =
            ::nfs::CodeAt<RecordFn>(0x0056f120u)(stable, slot);
        if (At<unsigned char>(career, 0x4) != 0) {
            ShowNotice(0x80e4f27cu);
            return;
        }
    }
    void* const stable = ::nfs::Named<StableFn>(&::nfs::frontend::cFrontendDatabase_GetPlayerCarStable)(
        Database(), player);
    if (static_cast<FEPlayerCarDB*>(stable)->CountIdleCareerRows() <= 1) {
        ShowNotice(0x9a772bd6u);
        return;
    }
    const unsigned price = ::nfs::CodeAt<PriceFn>(0x00581730u)(car);
    ::nfs::Named<PrintFn>(&::nfs::memory::Format_4647e0)(
        number, 0x10, reinterpret_cast<const char*>(NFS_AT(rdata_0089C2BC, 0x14)),
        price >> 1);
    const char* const format =
        ::nfs::frontend::language::LookupText(0xb4a40135u);
    ::nfs::Named<PrintFn>(&::nfs::memory::Format_4647e0)(text, 0x200, format,
                                              number);
    ::nfs::CodeAt<TwoTextFn>(0x00598bb0u)(
        const_cast<char*>(Package(this)), DialogStyle(), 1u, 0x70e01038u, 0x417b25e4u,
        0xa46253bau, 0x34dc1bcfu, 0x34dc1bcfu, 1u, text);
    return;
}

} // namespace nfs::frontend
